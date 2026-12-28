/**
 * @file  ProjectFile_test_LastTabs.cpp
 *
 * @brief Position and unsaved text of the last tabs.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#include "UnicodeString.h"
#include "ProjectFile.h"

namespace
{

const tchar_t LastTabsFile[] = _T("LastTabsTest.eazy");

TEST(LastTabs, SaveAndRead)
{
	ProjectFile project;
	ProjectFileItem item;
	item.SetPosition({ 1, 300, 15, 295, 2 });
	item.SetActive(true);
	UnsavedTexts unsaved;
	unsaved.paneCount = 3;
	unsaved.texts.push_back({ 0, true, 3, 65001, true, 1798434268794304LL, 9088, "1-2-3.txt" });
	unsaved.texts.push_back({ 2, false, 0, 1252, false, LLONG_MIN, -1, "1-2-4.txt" });
	item.SetUnsaved(unsaved);
	project.Items().push_back(item);
	project.Items().push_back(ProjectFileItem());
	ASSERT_TRUE(project.Save(LastTabsFile));

	ProjectFile read;
	ASSERT_TRUE(read.Read(LastTabsFile));
	_wremove(LastTabsFile);
	ASSERT_EQ(2u, read.Items().size());
	const ProjectFileItem& first = read.Items().front();
	EXPECT_TRUE(first.GetActive());
	const auto position = first.GetPosition();
	ASSERT_TRUE(position.has_value());
	EXPECT_EQ(1, position->pane);
	EXPECT_EQ(300, position->line);
	EXPECT_EQ(15, position->character);
	EXPECT_EQ(295, position->topLine);
	EXPECT_EQ(2, position->topFiller);
	const auto texts = first.GetUnsaved();
	EXPECT_EQ(3, texts.paneCount);
	ASSERT_EQ(2u, texts.texts.size());
	EXPECT_EQ(0, texts.texts[0].pane);
	EXPECT_TRUE(texts.texts[0].bModified);
	EXPECT_TRUE(texts.texts[0].bBom);
	EXPECT_EQ(65001, texts.texts[0].codepage);
	EXPECT_EQ(1798434268794304LL, texts.texts[0].time);
	EXPECT_EQ("1-2-3.txt", texts.texts[0].copy);
	EXPECT_EQ(2, texts.texts[1].pane);
	EXPECT_FALSE(texts.texts[1].bModified);
	EXPECT_EQ(LLONG_MIN, texts.texts[1].time);
	EXPECT_EQ("1-2-4.txt", texts.texts[1].copy);
	const ProjectFileItem& second = read.Items().back();
	EXPECT_FALSE(second.GetActive());
	EXPECT_FALSE(second.GetPosition().has_value());
	EXPECT_TRUE(second.GetUnsaved().texts.empty());
}

TEST(LastTabs, IgnoresBadCopies)
{
	ProjectFileItem item;
	UnsavedTexts unsaved;
	unsaved.paneCount = 2;
	unsaved.texts.push_back({ 0, true, 0, 0, false, 0, 0, "..\\other.txt" });
	unsaved.texts.push_back({ 1, true, 0, 0, false, 0, 0, "C:/other.txt" });
	unsaved.texts.push_back({ 5, true, 0, 0, false, 0, 0, "a.txt" });
	item.SetUnsaved(unsaved);
	EXPECT_TRUE(item.GetUnsaved().texts.empty());
	unsaved.paneCount = 9;
	unsaved.texts = { { 0, true, 0, 0, false, 0, 0, "a.txt" } };
	item.SetUnsaved(unsaved);
	EXPECT_TRUE(item.GetUnsaved().texts.empty());
}

}
