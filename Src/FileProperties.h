/**
 * @file  FileProperties.h
 *
 * @brief Properties of a file as text, such as version, length and size.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"

namespace FileProperties
{
	/** @brief Properties that Windows knows about a file, one in each line. */
	String GetText(const String& path);
}
