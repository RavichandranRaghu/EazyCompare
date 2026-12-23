/**
 * @file  GitFile.h
 *
 * @brief Read an older version of a file from Git.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"

namespace GitFile
{
	/** @brief Check a revision typed by the user, such as HEAD~1, main or a commit number. */
	bool IsValidRevision(const String& revision);
	/** @brief Write the version of a file to another file. @return error text, empty on success. */
	String Export(const String& path, const String& revision, const String& target);
}
