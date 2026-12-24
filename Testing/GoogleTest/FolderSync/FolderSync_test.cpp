/**
 * @file  FolderSync_test.cpp
 *
 * @brief Tests of the rules and file operations of Folder Sync.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include "FolderSync.h"

using namespace FolderSync;
namespace fs = std::filesystem;

namespace
{
	constexpr long long Second = 10000000;

	Entry MakeEntry(long long leftTime, long long rightTime)
	{
		Entry entry;
		entry.left.bExists = leftTime != 0;
		entry.left.time = leftTime;
		entry.right.bExists = rightTime != 0;
		entry.right.time = rightTime;
		return entry;
	}

	Action GetAction(Entry entry, Mode mode)
	{
		Decide(entry, mode);
		return entry.action;
	}

	TEST(FolderSyncRules, OnlyOnOneSide)
	{
		const Entry left = MakeEntry(100 * Second, 0), right = MakeEntry(0, 100 * Second);
		EXPECT_EQ(Action::CopyRight, GetAction(left, Mode::UpdateRight));
		EXPECT_EQ(Action::None, GetAction(right, Mode::UpdateRight));
		EXPECT_EQ(Action::None, GetAction(left, Mode::UpdateLeft));
		EXPECT_EQ(Action::CopyLeft, GetAction(right, Mode::UpdateLeft));
		EXPECT_EQ(Action::CopyRight, GetAction(left, Mode::UpdateBoth));
		EXPECT_EQ(Action::CopyLeft, GetAction(right, Mode::UpdateBoth));
		EXPECT_EQ(Action::CopyRight, GetAction(left, Mode::MirrorRight));
		EXPECT_EQ(Action::DeleteRight, GetAction(right, Mode::MirrorRight));
		EXPECT_EQ(Action::DeleteLeft, GetAction(left, Mode::MirrorLeft));
		EXPECT_EQ(Action::CopyLeft, GetAction(right, Mode::MirrorLeft));
	}

	TEST(FolderSyncRules, DifferentFiles)
	{
		const Entry leftNewer = MakeEntry(200 * Second, 100 * Second), rightNewer = MakeEntry(100 * Second, 200 * Second);
		EXPECT_EQ(Action::CopyRight, GetAction(leftNewer, Mode::UpdateRight));
		EXPECT_EQ(Action::None, GetAction(rightNewer, Mode::UpdateRight));
		EXPECT_EQ(Action::None, GetAction(leftNewer, Mode::UpdateLeft));
		EXPECT_EQ(Action::CopyRight, GetAction(leftNewer, Mode::UpdateBoth));
		EXPECT_EQ(Action::CopyLeft, GetAction(rightNewer, Mode::UpdateBoth));
		// A mirror copies in one direction, even over a newer file
		EXPECT_EQ(Action::CopyRight, GetAction(rightNewer, Mode::MirrorRight));
		EXPECT_EQ(Action::CopyLeft, GetAction(leftNewer, Mode::MirrorLeft));
	}

	TEST(FolderSyncRules, NothingIsGuessed)
	{
		// Different contents with the same time
		Entry entry = MakeEntry(100 * Second, 101 * Second);
		for (const Mode mode : { Mode::UpdateRight, Mode::UpdateLeft, Mode::UpdateBoth })
			EXPECT_EQ(Action::None, GetAction(entry, mode));
		Decide(entry, Mode::UpdateBoth);
		EXPECT_EQ(Reason::SameTime, entry.reason);
		entry = MakeEntry(200 * Second, 100 * Second);
		entry.bSame = true;
		EXPECT_EQ(Action::None, GetAction(entry, Mode::MirrorRight));
		// Blocked items and a file against a folder
		entry.bSame = false;
		entry.bBlocked = true;
		EXPECT_EQ(Action::None, GetAction(entry, Mode::MirrorRight));
		EXPECT_FALSE(IsPossible(entry, Action::CopyRight));
		entry.bBlocked = false;
		entry.left.bFolder = true;
		EXPECT_EQ(Action::None, GetAction(entry, Mode::MirrorRight));
		EXPECT_FALSE(IsPossible(entry, Action::CopyRight));
	}

	class FolderSyncFiles : public testing::Test
	{
	protected:
		void SetUp() override
		{
			CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
			m_root = fs::temp_directory_path() / (std::string("EazySync_") + testing::UnitTest::GetInstance()->current_test_info()->name());
			fs::remove_all(m_root);
			fs::create_directories(m_root / "L");
			fs::create_directories(m_root / "R");
		}
		void TearDown() override
		{
			fs::remove_all(m_root);
			CoUninitialize();
		}
		void Write(const char* path, const char* text, int hoursAgo = 0)
		{
			const fs::path file = m_root / path;
			fs::create_directories(file.parent_path());
			std::ofstream(file, std::ios::binary) << text;
			fs::last_write_time(file, fs::file_time_type::clock::now() - std::chrono::hours(hoursAgo));
		}
		std::string Read(const char* path)
		{
			std::ostringstream text;
			std::ifstream file(m_root / path, std::ios::binary);
			if (!file)
				return "(missing)";
			text << file.rdbuf();
			return text.str();
		}
		void Add(const wchar_t* path, bool bSame = false)
		{
			Entry entry;
			entry.path = path;
			entry.left = ReadItem((m_root / "L" / path).wstring());
			entry.right = ReadItem((m_root / "R" / path).wstring());
			entry.bSame = bSame;
			m_entries.push_back(entry);
		}
		bool Sync(Mode mode, bool bRecycleBin = false)
		{
			for (Entry& entry : m_entries)
				Decide(entry, mode);
			Options options;
			options.bRecycleBin = bRecycleBin;
			return FolderSync::Run((m_root / "L").wstring(), (m_root / "R").wstring(), m_entries, options, m_bCancel, [&](size_t) { ++m_nCalls; });
		}
		fs::path m_root;
		std::vector<Entry> m_entries;
		std::atomic<bool> m_bCancel{ false };
		int m_nCalls = 0;
	};

	TEST_F(FolderSyncFiles, MirrorMakesBothSidesEqual)
	{
		Write("L/new/deep/a.txt", "a");
		Write("L/changed.txt", "left");
		Write("R/changed.txt", "right is longer", 5);
		Write("R/old/deep/b.txt", "b");
		for (const wchar_t* path : { L"new", L"new\\deep", L"new\\deep\\a.txt", L"changed.txt", L"old", L"old\\deep", L"old\\deep\\b.txt" })
			Add(path);
		EXPECT_TRUE(Sync(Mode::MirrorRight));
		EXPECT_EQ("a", Read("R/new/deep/a.txt"));
		EXPECT_EQ("left", Read("R/changed.txt"));
		EXPECT_FALSE(fs::exists(m_root / "R/old"));
		EXPECT_EQ("left", Read("L/changed.txt"));
		EXPECT_EQ(fs::last_write_time(m_root / "L/changed.txt"), fs::last_write_time(m_root / "R/changed.txt"));
		EXPECT_EQ(7, m_nCalls);
	}

	TEST_F(FolderSyncFiles, FilesThatWereNotListedAreKept)
	{
		Write("R/old/listed.txt", "x");
		Write("R/old/secret.tmp", "keep me");
		Add(L"old");
		Add(L"old\\listed.txt");
		EXPECT_TRUE(Sync(Mode::MirrorRight));
		EXPECT_FALSE(fs::exists(m_root / "R/old/listed.txt"));
		EXPECT_EQ("keep me", Read("R/old/secret.tmp"));
		EXPECT_EQ(Result::Kept, m_entries[0].result);
	}

	TEST_F(FolderSyncFiles, ChangedAfterThePreview)
	{
		Write("L/a.txt", "new", 1);
		Write("R/a.txt", "old", 5);
		Write("R/b.txt", "b");
		Add(L"a.txt");
		Add(L"b.txt");
		Write("R/a.txt", "work of somebody else");
		EXPECT_FALSE(Sync(Mode::MirrorRight));
		EXPECT_EQ("work of somebody else", Read("R/a.txt"));
		EXPECT_EQ(Result::Failed, m_entries[0].result);
		// Nothing is deleted after a failed copy
		EXPECT_EQ("b", Read("R/b.txt"));
		EXPECT_FALSE(fs::exists(m_root / "R/a.txt.eazysync"));
	}

	TEST_F(FolderSyncFiles, NothingIsDeletedWithoutTheOtherSide)
	{
		Write("R/b.txt", "b");
		Add(L"b.txt");
		fs::rename(m_root / "L", m_root / "Gone");
		EXPECT_FALSE(Sync(Mode::MirrorRight));
		EXPECT_EQ("b", Read("R/b.txt"));
	}

	TEST_F(FolderSyncFiles, NothingIsDeletedWhenTheOtherSideWasChanged)
	{
		Write("R/b.txt", "b");
		Write("R/c.txt", "c");
		Add(L"b.txt");
		Add(L"c.txt");
		Write("L/b.txt", "new on the left");
		m_entries[1].left.bUnknown = true;
		EXPECT_FALSE(Sync(Mode::MirrorRight));
		EXPECT_EQ("b", Read("R/b.txt"));
		EXPECT_EQ("c", Read("R/c.txt"));
	}

	TEST_F(FolderSyncFiles, UnreadableIsNotMissing)
	{
		EXPECT_FALSE(ReadItem((m_root / "L" / "missing.txt").wstring()).bUnknown);
		EXPECT_FALSE(ReadItem((m_root / "L" / "missing" / "a.txt").wstring()).bUnknown);
		Write("L/file", "x");
		EXPECT_TRUE(ReadItem((m_root / "L" / "file" / "a.txt").wstring()).bUnknown);
	}

	TEST_F(FolderSyncFiles, CancelledBetweenDeletes)
	{
		Write("R/a.txt", "a");
		Write("R/b.txt", "b");
		fs::create_directories(m_root / "R/c");
		for (const wchar_t* path : { L"a.txt", L"b.txt", L"c" })
			Add(path);
		Write("R/b.txt", "changed");
		for (Entry& entry : m_entries)
			Decide(entry, Mode::MirrorRight);
		// The message about b.txt comes while a.txt still waits for the Recycle Bin
		EXPECT_FALSE(FolderSync::Run((m_root / "L").wstring(), (m_root / "R").wstring(), m_entries, Options{}, m_bCancel, [&](size_t) { m_bCancel = true; }));
		EXPECT_EQ("a", Read("R/a.txt"));
		EXPECT_TRUE(fs::exists(m_root / "R/c"));
	}

	TEST_F(FolderSyncFiles, LeftoverCopyIsKept)
	{
		Write("L/a.txt", "new");
		Write("R/a.txt.eazysync", "only copy");
		Add(L"a.txt");
		const HANDLE h = CreateFileW((m_root / "L/a.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
		ASSERT_NE(INVALID_HANDLE_VALUE, h);
		EXPECT_FALSE(Sync(Mode::UpdateRight));
		CloseHandle(h);
		EXPECT_EQ("only copy", Read("R/a.txt.eazysync"));
		EXPECT_NE(String::npos, m_entries[0].error.find(L"a.txt.eazysync"));
	}

	TEST_F(FolderSyncFiles, NameThatEndsWithADot)
	{
		Write("R/a", "a");
		const std::wstring dotted = L"\\\\?\\" + (m_root / "R").wstring() + L"\\a.";
		ASSERT_TRUE(CopyFileW((m_root / "R/a").c_str(), dotted.c_str(), TRUE));
		Add(L"a.");
		EXPECT_FALSE(Sync(Mode::MirrorRight, true));
		EXPECT_EQ("a", Read("R/a"));
		EXPECT_TRUE(Sync(Mode::MirrorRight));
		EXPECT_EQ("a", Read("R/a"));
		EXPECT_EQ(INVALID_FILE_ATTRIBUTES, GetFileAttributesW(dotted.c_str()));
	}

	TEST_F(FolderSyncFiles, FolderOfAWebPageIsKept)
	{
		Write("R/page.htm", "page");
		Write("R/page_files/not_listed.txt", "keep me");
		Add(L"page.htm");
		EXPECT_TRUE(Sync(Mode::MirrorRight, true));
		EXPECT_EQ("(missing)", Read("R/page.htm"));
		EXPECT_EQ("keep me", Read("R/page_files/not_listed.txt"));
	}

	TEST_F(FolderSyncFiles, ReadOnlyFileIsNotReplaced)
	{
		Write("L/a.txt", "new", 1);
		Write("R/a.txt", "old", 5);
		SetFileAttributesW((m_root / "R/a.txt").c_str(), FILE_ATTRIBUTE_READONLY);
		Add(L"a.txt");
		EXPECT_FALSE(Sync(Mode::UpdateRight));
		EXPECT_EQ("old", Read("R/a.txt"));
		SetFileAttributesW((m_root / "R/a.txt").c_str(), FILE_ATTRIBUTE_NORMAL);
	}

	TEST_F(FolderSyncFiles, Cancelled)
	{
		Write("L/a.txt", "a");
		Write("R/b.txt", "b");
		Add(L"a.txt");
		Add(L"b.txt");
		m_bCancel = true;
		EXPECT_FALSE(Sync(Mode::MirrorRight));
		EXPECT_FALSE(fs::exists(m_root / "R/a.txt"));
		EXPECT_EQ("b", Read("R/b.txt"));
	}

	TEST_F(FolderSyncFiles, UpdateBothUsesTheNewerFile)
	{
		Write("L/a.txt", "newer left", 1);
		Write("R/a.txt", "old", 5);
		Write("L/b.txt", "old", 5);
		Write("R/b.txt", "newer right", 1);
		Add(L"a.txt");
		Add(L"b.txt");
		EXPECT_TRUE(Sync(Mode::UpdateBoth));
		EXPECT_EQ("newer left", Read("R/a.txt"));
		EXPECT_EQ("newer right", Read("L/b.txt"));
	}

	TEST_F(FolderSyncFiles, RecycleBin)
	{
		for (const char* name : { "a.txt", "b.txt", "c.txt" })
		{
			Write((std::string("L/") + name).c_str(), "new", 1);
			Write((std::string("R/") + name).c_str(), "old", 5);
		}
		Write("R/d.txt", "deleted");
		for (const wchar_t* path : { L"a.txt", L"b.txt", L"c.txt", L"d.txt" })
			Add(path);
		// The window runs this in another thread
		bool bOk = false;
		std::thread worker([&]() {
			CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
			bOk = Sync(Mode::MirrorRight, true);
			CoUninitialize();
		});
		worker.join();
		EXPECT_TRUE(bOk);
		for (const auto& entry : m_entries)
			EXPECT_EQ(L"", entry.error);
		EXPECT_EQ("new", Read("R/a.txt"));
		EXPECT_EQ("new", Read("R/c.txt"));
		EXPECT_FALSE(fs::exists(m_root / "R/d.txt"));
	}

	TEST_F(FolderSyncFiles, LongPaths)
	{
		std::string folder = "L";
		std::wstring relative;
		for (int i = 0; i < 6; ++i)
			relative += (i > 0 ? L"\\" : L"") + std::wstring(50, static_cast<wchar_t>('a' + i));
		const std::wstring full = L"\\\\?\\" + (m_root / "L" / relative).wstring();
		fs::create_directories(full);
		{
			const HANDLE h = CreateFileW((full + L"\\f.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
			ASSERT_NE(INVALID_HANDLE_VALUE, h);
			CloseHandle(h);
		}
		Add((relative + L"\\f.txt").c_str());
		EXPECT_TRUE(m_entries[0].left.bExists);
		EXPECT_TRUE(Sync(Mode::UpdateRight));
		EXPECT_TRUE(ReadItem((m_root / "R" / relative / "f.txt").wstring()).bExists);
		fs::remove_all(L"\\\\?\\" + (m_root / "L").wstring());
		fs::remove_all(L"\\\\?\\" + (m_root / "R").wstring());
	}

	TEST(FolderSyncRules, OverlappingFolders)
	{
		const fs::path root = fs::temp_directory_path() / "EazySync_Overlap";
		fs::create_directories(root / "a" / "b");
		fs::create_directories(root / "ab");
		EXPECT_TRUE(Overlap((root / "a").wstring(), (root / "A").wstring() + L"\\"));
		EXPECT_TRUE(Overlap((root / "a").wstring(), (root / "a" / "b").wstring()));
		EXPECT_FALSE(Overlap((root / "a").wstring(), (root / "ab").wstring()));
		EXPECT_TRUE(IsInside((root / "a" / "b").wstring(), (root / "a").wstring()));
		EXPECT_FALSE(IsInside((root / "a").wstring(), (root / "a" / "b").wstring()));
		fs::remove_all(root);
	}
}
