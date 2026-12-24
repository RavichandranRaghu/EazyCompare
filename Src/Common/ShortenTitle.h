/**
 * @file  ShortenTitle.h
 *
 * @brief Shortens the names of a comparison for tabs and lists.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <algorithm>
#include <vector>

/**
 * @brief Shorten each name in the middle, because the start and the end tell more than the end that is cut off.
 */
inline CString ShortenTitle(const CString& title, int maxLength)
{
	if (title.GetLength() <= maxLength)
		return title;
	const CString separator = _T(" - ");
	std::vector<CString> names;
	int start = 0;
	for (int pos; (pos = title.Find(separator, start)) >= 0; start = pos + separator.GetLength())
		names.push_back(title.Mid(start, pos - start));
	names.push_back(title.Mid(start));
	const int nameLength = (std::max)(7, (maxLength - static_cast<int>(names.size() - 1) * separator.GetLength()) / static_cast<int>(names.size()));
	CString result;
	for (const auto& name : names)
	{
		if (!result.IsEmpty())
			result += separator;
		if (name.GetLength() <= nameLength)
			result += name;
		else
			result += name.Left((nameLength - 1) / 2) + _T("\x2026") + name.Right(nameLength - 1 - (nameLength - 1) / 2);
	}
	return result;
}
