/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file  MergeEditStatus.h
 *
 * @brief Interface for merge edit view to display status bar info
 *
 */
#pragma once

/**
 * @brief Interface for merge edit view to display status bar info
 */
#include "UnicodeString.h"

class IMergeEditStatus
{
public:
	virtual void SetTextKind(const String& sKind) {}
	virtual bool HasLineInfo() const = 0;
	virtual void SetLineInfo(const tchar_t* szLine, int nChar, int nChars, int nColumn,
		int nColumns, int nSelectedLines, int nSelectedChars, const tchar_t* szEol, int nCodepage, bool bHasBom) = 0;
};
