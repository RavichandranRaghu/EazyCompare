/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /**
 * @file  ShortcutKeys.h
 *
 * @brief Shortcut sets and their names in menus.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"

namespace ShortcutKeys
{
	/** @brief Load the shortcut set chosen in the options. */
	HACCEL LoadCurrent();
	/** @brief Shortcut of a command such as "Ctrl+R", empty if it has none. */
	String GetText(UINT nID);
	/**
	 * @brief Write the current shortcuts into a menu and its submenus.
	 * @param [in] bFolders Menu of the folder compare, where F5 always refreshes everything.
	 */
	void UpdateMenu(HMENU hMenu, bool bFolders = false);
	/** @brief Forget the texts after another set was chosen. */
	void Reset();
	/** @brief Write a list of all menu commands with a shortcut as a web page. */
	bool WriteList(HMENU hMenu, const String& path);
}
