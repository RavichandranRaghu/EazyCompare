/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /**
 * @file ToolbarButtons.h
 * @brief Header file for toolbar button management.
 */
#pragma once

#include "FrameType.h"
#include "UnicodeString.h"
#include <vector>

namespace ToolbarButtons
{
	std::vector<UINT> GetToolbarButtons(FRAMETYPE frameType, int nFiles, bool hasDirDoc, bool hasMergeResultPane);
	int GetToolbarImageIndex(UINT nID);
	int GetToolbarImageCount();
	String GetToolbarLabel(UINT nID);
}