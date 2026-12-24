/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /**
 * @file  LineDetailsBar.h
 *
 * @brief Pane at the bottom that shows the current line of every side under each other.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "OptionsDiffColors.h"
#include "UnicodeString.h"
#include <vector>

class CMergeDoc;

class CLineDetailsBar : public CControlBar
{
public:
	BOOL Create(CWnd* pParentWnd, UINT nID);
	void SetMergeDoc(CMergeDoc* pDoc) { m_pDoc = pDoc; }
	/** @brief Read the current line again and redraw when it changed. */
	void UpdateLine();
	/** @brief Read fonts and colors again. */
	void RefreshOptions();

	virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz) override;
	virtual void OnUpdateCmdUI(CFrameWnd*, BOOL) override {}

protected:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	DECLARE_MESSAGE_MAP()

private:
	/** @brief The text of one side. */
	struct Row
	{
		String text;
		std::vector<std::pair<int, int>> diffs; /**< Different parts, begin and end */
		bool bMissing = false;  /**< This side does not have the line */
		bool bDiff = false;
		bool bTrivial = false;
		bool bEol = false;
		bool operator==(const Row& other) const
		{
			return text == other.text && diffs == other.diffs && bMissing == other.bMissing &&
				bDiff == other.bDiff && bTrivial == other.bTrivial && bEol == other.bEol;
		}
	};
	/** @brief Neighboring characters that are drawn in the same way. */
	struct Run
	{
		int begin, end;
		int x, width;
		bool bDiff;
		tchar_t kind; /**< space, tab or 0 for text */
	};
	std::vector<Run> MakeRuns(CDC& dc, const Row& row) const;
	int CharToX(CDC& dc, const Row& row, int nChar) const;
	int XToChar(CDC& dc, const Row& row, int x) const;
	int GetTextLeft() const;
	int GetRowAt(CPoint point) const;
	void UpdateScrollBar();
	void ScrollTo(int nPos);
	void CopyLine(int pane);
	bool CanCopyLine(int pane) const;
	void DrawCopyArrow(CDC& dc, const CRect& rc, bool bLeft, bool bEnabled) const;

	CMergeDoc* m_pDoc = nullptr;
	std::vector<Row> m_rows;
	int m_nLine = -1;
	uint64_t m_nState = 0; /**< Changes with the text of the files */
	int m_nActivePane = 0;
	int m_nCursorChar = 0;
	int m_nTabSize = 4;
	int m_nCharWidth = 8;
	int m_nRowHeight = 17;
	int m_nScroll = 0;
	int m_nTextWidth = 0;
	CFont m_font;
	LOGFONT m_lf{};
	CImageList m_icons;
	COLORSETTINGS m_colors{};
};
