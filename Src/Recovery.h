/**
 * @file  Recovery.h
 *
 * @brief Keeps copies of unsaved text so that a crash does not lose it.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include <vector>

class CMergeDoc;
class CDiffTextBuffer;

namespace Recovery
{
	struct Entry
	{
		String original; /**< File that was edited */
		String copy;     /**< Copy with the unsaved text */
	};
	/** @brief Write the text of one side as UTF-8. An old file is replaced only after everything was written. */
	bool WriteText(CDiffTextBuffer& buffer, const String& path);
	bool ReadText(const String& path, String& text);
	/** @brief Write copies of all unsaved text and remove copies that are not needed. */
	void SaveCopies(const std::vector<CMergeDoc*>& docs);
	/** @brief Remove the copies of this program after a normal end. */
	void RemoveOwnCopies();
	/** @brief Copies left by a program that did not end normally. */
	std::vector<Entry> FindLost();
	void Remove(const std::vector<Entry>& entries);
}
