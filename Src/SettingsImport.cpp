/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /**
 * @file  SettingsImport.cpp
 *
 * @brief One-time import of WinMerge settings into Eazy Compare.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include "SettingsImport.h"
#include <Windows.h>
#include "Constants.h"
#include "Environment.h"
#include "UnicodeString.h"
#include "paths.h"
#include <filesystem>
#include <vector>

namespace
{

bool KeyExists(const tchar_t* path)
{
	HKEY hKey = nullptr;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, path, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
		return false;
	RegCloseKey(hKey);
	return true;
}

/** @brief Remove color values so that the Eazy Compare theme applies. */
void DeleteColorValues(HKEY hKeyRoot)
{
	HKEY hKey = nullptr;
	if (RegOpenKeyEx(hKeyRoot, _T("Settings"), 0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS)
		return;
	std::vector<String> names;
	tchar_t name[256];
	for (DWORD i = 0; ; ++i)
	{
		DWORD len = static_cast<DWORD>(std::size(name));
		const LONG ret = RegEnumValue(hKey, i, name, &len, nullptr, nullptr, nullptr, nullptr);
		if (ret == ERROR_MORE_DATA)
			continue;
		if (ret != ERROR_SUCCESS)
			break;
		// Colors, and the margin that now holds the copy arrows
		if (strutils::makelower(name).find(_T("color")) != String::npos || strutils::compare_nocase(name, _T("ViewFileMargin")) == 0)
			names.push_back(name);
	}
	for (const auto& valueName : names)
		RegDeleteValue(hKey, valueName.c_str());
	RegCloseKey(hKey);
}

void CopyUserFolder(const String& parent)
{
	std::error_code ec;
	const std::filesystem::path from = paths::ConcatPath(parent, WinMergeOriginalUserDataFolder);
	const std::filesystem::path to = paths::ConcatPath(parent, EazyCompareUserDataFolder);
	if (parent.empty() || !std::filesystem::is_directory(from, ec) || std::filesystem::exists(to, ec))
		return;
	std::filesystem::copy(from, to, std::filesystem::copy_options::recursive |
		std::filesystem::copy_options::skip_existing, ec);
}

}

namespace SettingsImport
{

bool ImportWinMergeSettingsOnce()
{
	// The Explorer menu can create the main key before the program runs for the first time
	if (KeyExists((String(RegDir) + _T("\\Settings")).c_str()))
		return false;

	CopyUserFolder(env::GetAppDataPath());
	CopyUserFolder(env::GetMyDocuments());

	HKEY hKeyFrom = nullptr;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, WinMergeRegDir, 0, KEY_READ, &hKeyFrom) != ERROR_SUCCESS)
		return false;
	HKEY hKeyTo = nullptr;
	LONG ret = RegCreateKeyEx(HKEY_CURRENT_USER, RegDir, 0, nullptr,
		REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, nullptr, &hKeyTo, nullptr);
	if (ret == ERROR_SUCCESS)
	{
		ret = RegCopyTree(hKeyFrom, nullptr, hKeyTo);
		for (const tchar_t* subkey : { _T("DefaultSyntaxColors"), _T("Custom Colors"), _T("Font"), _T("FontDirCompare"), _T("UnitTesting"),
			_T("Settings-Summary"), _T("Settings-SCBar-32819"), _T("Settings-SCBar-32820") })
			RegDeleteTree(hKeyTo, subkey);
		DeleteColorValues(hKeyTo);
		// These point to the WinMerge program file
		RegDeleteValue(hKeyTo, _T("Executable"));
		RegDeleteValue(hKeyTo, _T("PriExecutable"));
		// The left side that was chosen in the Explorer menu of WinMerge
		RegDeleteValue(hKeyTo, _T("FirstSelection"));
		RegDeleteValue(hKeyTo, _T("SecondSelection"));
		// The menu of WinMerge can be off or have fewer entries
		RegDeleteValue(hKeyTo, _T("ContextMenuEnabled"));
		RegCloseKey(hKeyTo);
	}
	RegCloseKey(hKeyFrom);
	return ret == ERROR_SUCCESS;
}

}
