/**
 * @file  OldNames_test.cpp
 *
 * @brief Settings and project files made with the old names must still work.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include "OptionsMgr.h"
#include "IniOptionsMgr.h"
#include "ProjectFile.h"

namespace
{
	class OldNames : public testing::Test
	{
	protected:
		void SetUp() override
		{
			const auto* info = testing::UnitTest::GetInstance()->current_test_info();
			m_path = std::filesystem::temp_directory_path() / (std::string("EazyOldNames_") + info->name() + ".ini");
			std::filesystem::remove(m_path);
		}
		void TearDown() override { std::filesystem::remove(m_path); }
		void Write(const char* text) const { std::ofstream(m_path, std::ios::binary) << text; }
		std::string Read() const
		{
			std::ostringstream text;
			text << std::ifstream(m_path, std::ios::binary).rdbuf();
			return text.str();
		}
		std::filesystem::path m_path;
	};

	TEST_F(OldNames, SettingsFileIsCopiedToTheNewSection)
	{
		Write("[WinMerge]\r\nA/Text=old\r\nA/Number=7\r\n");
		{
			CIniOptionsMgr options(m_path.wstring());
			options.InitOption(_T("A/Text"), _T("default"));
			options.InitOption(_T("A/Number"), 1);
			EXPECT_EQ(String(_T("old")), options.GetString(_T("A/Text")));
			EXPECT_EQ(7, options.GetInt(_T("A/Number")));
			options.SaveOption(_T("A/Text"), String(_T("new")));
			options.FlushOptions();
		}
		// The value that was not changed is still there after another start
		CIniOptionsMgr options(m_path.wstring());
		options.InitOption(_T("A/Text"), _T("default"));
		options.InitOption(_T("A/Number"), 1);
		EXPECT_EQ(String(_T("new")), options.GetString(_T("A/Text")));
		EXPECT_EQ(7, options.GetInt(_T("A/Number")));
		EXPECT_NE(std::string::npos, Read().find("[EazyCompare]"));
	}

	TEST_F(OldNames, NewSectionWins)
	{
		Write("[WinMerge]\r\nA/Number=7\r\n[EazyCompare]\r\nA/Number=9\r\n");
		CIniOptionsMgr options(m_path.wstring());
		options.InitOption(_T("A/Number"), 1);
		EXPECT_EQ(9, options.GetInt(_T("A/Number")));
	}

	TEST_F(OldNames, ProjectFileTypes)
	{
		for (const tchar_t* ext : { _T(".eazy"), _T("eazy"), _T(".EAZY"), _T(".WinMerge"), _T("winmerge") })
			EXPECT_TRUE(ProjectFile::IsProjectExtension(ext));
		for (const tchar_t* ext : { _T(""), _T("."), _T(".txt"), _T(".eazy2") })
			EXPECT_FALSE(ProjectFile::IsProjectExtension(ext));
	}
}
