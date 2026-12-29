/**
 * @file  OverviewStrip.h
 *
 * @brief Where the lines on the screen are in the strip at the left of a comparison.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <algorithm>

namespace OverviewStrip
{
	/** @brief Rows of pixels, without the last one. */
	struct Rows
	{
		int top;
		int bottom;
	};

	/** @brief Row where the mark of a line starts. */
	inline int GetRow(int nLine, double lineInPix, int nTopOffset)
	{
		return static_cast<int>(nLine * lineInPix + nTopOffset);
	}

	/**
	 * @brief Rows of the marks of the lines on the screen, and no others. In a long file this can be one row.
	 * A larger area would have differences that are not on the screen.
	 * @param [in] nBottomLine The line after the last one on the screen. It can be after the end of the file.
	 * @param [in] nMarkHeight The smallest height of a mark.
	 */
	inline Rows GetVisibleRows(int nTopLine, int nBottomLine, int nLineCount, double lineInPix, int nTopOffset, int nMarkHeight)
	{
		nTopLine = std::clamp(nTopLine, 0, (std::max)(nLineCount - 1, 0));
		nBottomLine = std::clamp(nBottomLine, nTopLine + 1, (std::max)(nLineCount, nTopLine + 1));
		const int nLastRow = GetRow(nBottomLine - 1, lineInPix, nTopOffset);
		return { GetRow(nTopLine, lineInPix, nTopOffset), (std::max)(GetRow(nBottomLine, lineInPix, nTopOffset), nLastRow + nMarkHeight) };
	}
}
