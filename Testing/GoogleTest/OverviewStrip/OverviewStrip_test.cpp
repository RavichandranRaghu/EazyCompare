// Tests for the strip at the left of a comparison
// SPDX-License-Identifier: GPL-2.0-or-later
#include "pch.h"
#include <gtest/gtest.h>
#include "../../../Src/OverviewStrip.h"

using namespace OverviewStrip;

// The mark of each line on the screen is in the box, and no mark of a line further away, for short and very long files
TEST(OverviewStrip, BoxShowsOnlyTheLinesOnTheScreen)
{
	const int offset = 12, height = 675, screen = 30;
	for (const int lines : { 1, 20, 300, 675, 1000, 4400, 100000 })
	{
		const double lineInPix = (std::min)(1.0, static_cast<double>(height) / lines);
		// Lines that share one row of pixels cannot be told apart
		const int shared = static_cast<int>(1 / lineInPix) + 1;
		for (int top = 0; top < lines; top += (std::max)(lines / 200, 1))
		{
			const Rows rows = GetVisibleRows(top, top + screen, lines, lineInPix, offset, 1);
			ASSERT_LT(rows.top, rows.bottom);
			for (int line = top; line < (std::min)(top + screen, lines); ++line)
			{
				const int row = GetRow(line, lineInPix, offset);
				ASSERT_TRUE(rows.top <= row && row < rows.bottom) << lines << " lines, line " << line;
			}
			if (top + screen + shared < lines)
			{
				ASSERT_GE(GetRow(top + screen + shared, lineInPix, offset), rows.bottom) << lines << " lines, top " << top;
			}
			if (top >= shared)
			{
				ASSERT_LT(GetRow(top - shared, lineInPix, offset), rows.top) << lines << " lines, top " << top;
			}
		}
	}
}

TEST(OverviewStrip, EndOfTheFile)
{
	const Rows rows = GetVisibleRows(0, 50, 10, 1.0, 10, 1);
	EXPECT_EQ(10, rows.top);
	EXPECT_EQ(20, rows.bottom);
	const Rows empty = GetVisibleRows(0, 50, 0, 1.0, 10, 1);
	EXPECT_EQ(11, empty.bottom);
}
