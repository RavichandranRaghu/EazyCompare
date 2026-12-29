/**
 * @file  SessionStore.h
 *
 * @brief Saved sessions and workspaces.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include <vector>

class CWnd;

/** @brief Sessions and workspaces are project files in the user data folder. */
namespace SessionStore
{
	enum class Kind { Session, Workspace };

	struct Entry
	{
		Kind kind;
		String name;     /**< Name, with "\\" between folder and session */
		String path;     /**< Project file */
		String location; /**< Compared paths, or number of comparisons */
		bool bFolder = false;
		bool bLocked = false;
		bool bPinned = false;
		FILETIME time{};
	};

	String GetFolder(Kind kind);
	/** @brief Path of a session with this name. */
	String GetPath(Kind kind, const String& name);
	/** @brief Name of a stored session, empty for other project files. */
	String GetName(Kind kind, const String& path);
	bool IsStored(const String& path);
	/** @brief All sessions of a kind, sorted by name. */
	std::vector<Entry> List(Kind kind);
	/** @brief Check a name typed by the user. @return error text, empty if the name can be used. */
	String CheckName(const String& name);
	bool Rename(const Entry& entry, const String& newName, String& error);
	/** @brief Move the session to the recycle bin. */
	bool Delete(HWND hWnd, const Entry& entry);
	bool IsLocked(const String& path);
	bool SetLocked(const String& path, bool bLocked);
	void SetPinned(const String& path, bool bPinned);
	/** @brief File that keeps the tabs of the last run. */
	String GetLastTabsPath();
	/** @brief Folder with the unsaved text of the last tabs. */
	String GetUnsavedFolder();
	/** @brief Only one window of the program keeps the tabs. @return true for that window. */
	bool OwnLastTabs(bool bTry = false);
	/** @brief Is there unsaved text from the last run? */
	bool HasUnsavedText();
	/** @brief Remove copies of unsaved text that the file of the last tabs does not need. */
	void RemoveUnusedText();
	/** @brief The last tabs cannot be read. Move them and their unsaved text away, so that nothing overwrites them. @return new folder of the unsaved text, empty if there was none. */
	String PutLastTabsAside();
	/** @brief Forget the last tabs. */
	void RemoveLastTabs();
	/** @brief Ask the user for a name. @return false if cancelled. */
	bool AskName(CWnd* pParent, const String& title, const String& prompt, String& name, bool bCheck = true);
}
