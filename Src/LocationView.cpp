/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /////////////////////////////////////////////////////////////////////////////
//    WinMerge: An interactive diff/merge utility
//    Copyright (C) 1997 Dean P. Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////

/** 
 * @file  LocationView.cpp
 *
 * @brief Implementation file for CLocationView
 *
 */


#include "StdAfx.h"
#include "LocationView.h"
#include <vector>
#include "OptionsMgr.h"
#include "MergeEditView.h"
#include "MergeDoc.h"
#include "MergeEditFrm.h"
#include "BCMenu.h"
#include "OptionsDef.h"
#include "Bitmap.h"
#include "memdc.h"
#include "SyntaxColors.h"
#include "MergeLineFlags.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using std::vector;

/** @brief Size of empty frame above and below bars (in pixels at 100% scaling). */
static const int Y_OFFSET = 10;
/** @brief Minimum height of the visible area indicator (in pixels at 100% scaling) */
static const int INDICATOR_MIN_HEIGHT = 16;

/** 
 * @brief Bars in location pane
 */
enum LOCBAR_TYPE
{
	BAR_NONE = -1,	/**< No bar in given coords */
	BAR_0,			/**< first bar in given coords */
	BAR_1,			/**< second bar in given coords */
	BAR_2,			/**< third side bar in given coords */
	BAR_YAREA,		/**< Y-Coord in bar area */
};

/////////////////////////////////////////////////////////////////////////////
// CLocationView

IMPLEMENT_DYNCREATE(CLocationView, CView)


CLocationView::CLocationView()
	: m_visibleTop(-1)
	, m_visibleBottom(-1)
//	MOVEDLINE_LIST m_movedLines; //*< List of moved block connecting lines */
	, m_hwndFrame(nullptr)
	, m_pSavedBackgroundBitmap(nullptr)
	, m_bDrawn(false)
	, m_bRecalculateBlocks(true) // calculate for the first time
{
	// NB: set m_bIgnoreTrivials to false to see trivial diffs in the LocationView
	// There is no GUI to do this

	SetConnectMovedBlocks(GetOptionsMgr()->GetBool(OPT_CMP_MOVED_BLOCKS));
	SetMoveCursorOnClick(GetOptionsMgr()->GetBool(OPT_LOCBAR_MOVECURSOR_ONCLICK));

	std::fill_n(m_nSubLineCount, std::size(m_nSubLineCount), 0);
}

CLocationView::~CLocationView()
{
}

BEGIN_MESSAGE_MAP(CLocationView, CView)
	//{{AFX_MSG_MAP(CLocationView)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEACTIVATE()
	ON_WM_MOUSEWHEEL()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_CONTEXTMENU()
	ON_WM_CLOSE()
	ON_WM_SIZE()
	ON_WM_VSCROLL()
	ON_WM_ERASEBKGND()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


void CLocationView::SetConnectMovedBlocks(bool displayMovedBlocks) 
{
	if (m_displayMovedBlocks == displayMovedBlocks)
		return;

	m_displayMovedBlocks = displayMovedBlocks;
	if (this->GetSafeHwnd() != nullptr)
		if (IsWindowVisible())
			Invalidate();
}

/////////////////////////////////////////////////////////////////////////////
// CLocationView diagnostics
#ifdef _DEBUG
CMergeDoc* CLocationView::GetDocument() // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CMergeDoc)));
	return (CMergeDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CLocationView message handlers

/**
 * @brief Force recalculation and update of location pane.
 * This method forces location pane to first recalculate its data and
 * then repaint itself. This method bypasses location pane's caching
 * of the diff data.
 */
void CLocationView::ForceRecalculate()
{
	m_bRecalculateBlocks = true;
	Invalidate();
}

/** 
 * @brief Update view.
 */
void CLocationView::OnUpdate( CView* pSender, LPARAM lHint, CObject* pHint )
{
	UNREFERENCED_PARAMETER(pSender);
	UNREFERENCED_PARAMETER(lHint);

	m_bRecalculateBlocks = true;
	Invalidate();
}

/** 
 * @brief Override for CMemDC to work.
 */
BOOL CLocationView::OnEraseBkgnd(CDC* pDC)
{
	return FALSE;
}

COLORREF CLocationView::GetBackgroundColor()
{
	return GetSysColor(COLOR_3DFACE);
}

/**
 * @brief Draw custom (non-white) background.
 * @param [in] pDC Pointer to draw context.
 */
void CLocationView::DrawBackground(CDC* pDC)
{
	// Set brush to desired background color
	CBrush backBrush(GetBackgroundColor());
	
	// Save old brush
	CBrush* pOldBrush = pDC->SelectObject(&backBrush);
	
	CRect rect;
	pDC->GetClipBox(&rect);     // Erase the area needed
	
	pDC->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);

	pDC->SelectObject(pOldBrush);
}

/**
 * @brief Calculate bar coordinates and scaling factors.
 */
void CLocationView::CalculateBars()
{
	CMergeDoc *pDoc = GetDocument();
	CRect rc;
	GetClientRect(rc);
	// One narrow page, divided between the sides
	const int dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	const int left = MulDiv(11, dpi, 96);
	const int width = MulDiv(26, dpi, 96);
	m_nTopOffset = MulDiv(Y_OFFSET, dpi, 96);
	int pane;
	for (pane = 0; pane < pDoc->m_nBuffers; pane++)
	{
		m_bar[pane].left = left + width * pane / pDoc->m_nBuffers;
		m_bar[pane].right = left + width * (pane + 1) / pDoc->m_nBuffers;
	}
	const double hTotal = (std::max)(static_cast<int>(rc.Height()) - 2 * m_nTopOffset, 1); // Height of draw area
	int nbLines = 0;
	pDoc->ForEachActiveGroupView([&](auto& pView) {
		nbLines = max(nbLines, pView->GetSubLineCount());
	});
	nbLines = (std::max)(nbLines, 1);

	// Whole pixels, so that all lines have the same height
	const double maxLinePix = (std::max)(dpi / 96, 1);
	m_lineInPix = hTotal / nbLines;
	m_pixInLines = nbLines / hTotal;
	if (m_lineInPix > maxLinePix)
	{
		m_lineInPix = maxLinePix;
		m_pixInLines = 1 / maxLinePix;
	}

	for (pane = 0; pane < pDoc->m_nBuffers; pane++)
	{
		m_bar[pane].top = m_nTopOffset;
		m_bar[pane].bottom = (LONG)(m_lineInPix * nbLines + 0.5) + m_nTopOffset;
	}
}

/**
 * @brief Calculate difference lines and coordinates.
 * This function calculates begin- and end-lines of differences when word-wrap
 * is enabled. Otherwise the value from original difflist is used. Line
 * numbers are also converted to coordinates in the window. All calculated
 * (and not ignored) differences are added to the new list.
 */
void CLocationView::CalculateBlocks()
{
	// lineposition in pixels.
	int nBeginY;
	int nEndY;

	m_diffBlocks.clear();

	CMergeDoc *pDoc = GetDocument();
	const int nDiffs = pDoc->m_diffList.GetSize();
	if (nDiffs > 0)
		m_diffBlocks.reserve(nDiffs * 3 / 2); // Roughly pre-allocate space for the list.

	int nGroup = pDoc->GetActiveMergeView()->m_nThisGroup;
	int nLineCount = pDoc->GetView(nGroup, 0)->GetLineCount();
	int nDiff = pDoc->m_diffList.FirstSignificantDiff();
	while (nDiff != -1)
	{
		DIFFRANGE diff;
		VERIFY(pDoc->m_diffList.GetDiff(nDiff, diff));

		CMergeEditView *pView = pDoc->GetView(nGroup, 0);

		DiffBlock block;
		int i, nBlocks = 0;
		int bs[4] = {0};
		int minY = INT_MAX, maxY = -1;

		bs[nBlocks++] = diff.dbegin;
		for (i = 0; i < pDoc->m_nBuffers; i++)
		{
			if (diff.blank[i] >= 0)
			{
				if (minY > diff.blank[i])
					minY = diff.blank[i];
				if (maxY < diff.blank[i])
					maxY = diff.blank[i];
			}
		}
		if (minY == maxY)
		{
			bs[nBlocks++] = minY;
		}
		else if (maxY != -1)
		{
			bs[nBlocks++] = minY;
			bs[nBlocks++] = maxY;
		}
		bs[nBlocks] = diff.dend + 1;

		for (i = 0; i < nBlocks; i++)
		{
			CalculateBlocksPixel(
				pView->GetSubLineIndex(bs[i]),
				bs[i + 1] < nLineCount ? pView->GetSubLineIndex(bs[i + 1]) : pView->GetSubLineCount(),
				nBeginY, nEndY);

			block.top_line = bs[i];
			block.bottom_line = bs[i + 1] - 1;
			block.top_coord = nBeginY;
			block.bottom_coord = nEndY;
			block.diff_index = nDiff;
			block.op = diff.op;
			m_diffBlocks.push_back(block);
		}

		nDiff = pDoc->m_diffList.NextSignificantDiff(nDiff);
	}
	m_bRecalculateBlocks = false;
}

/**
 * @brief Calculate Blocksize to pixel.
 * @param [in] nBlockStart line where block starts
 * @param [in] nBlockEnd   line where block ends 
 * @param [in] nBlockLength length of the block
 * @param [in,out] nBeginY pixel in y  where block starts
 * @param [in,out] nEndY   pixel in y  where block ends

 */
void CLocationView::CalculateBlocksPixel(int nBlockStart, int nBlockEnd,
		int &nBeginY, int &nEndY)
{
	// Count how many line does the diff block have.
	const int nBlockHeight = nBlockEnd - nBlockStart;

	// Convert diff block size from lines to pixels.
	nBeginY = (int)(nBlockStart * m_lineInPix + m_nTopOffset);
	nEndY = (int)((nBlockStart + nBlockHeight) * m_lineInPix + m_nTopOffset);
}

/** 
 * @brief Draw maps of files.
 *
 * Draws maps of differences in files. Difference list is walked and
 * every difference is drawn with same colors as in editview.
 * @note We MUST use doubles when calculating coords to avoid rounding
 * to integers. Rounding causes miscalculation of coords.
 * @sa CLocationView::DrawRect()
 */
void CLocationView::OnDraw(CDC* pDC)
{
	CMergeDoc *pDoc = GetDocument();
	int nGroup = pDoc->GetActiveMergeView()->m_nThisGroup;
	if (pDoc->GetView(nGroup, 0) == nullptr)
		return;

	if (!pDoc->GetView(nGroup, 0)->IsInitialized()) return;

	bool bEditedAfterRescan = false;
	int nPaneNotModified = -1;
	for (int pane = 0; pane < pDoc->m_nBuffers; pane++)
	{
		if (!pDoc->IsEditedAfterRescan(pane))
			nPaneNotModified = pane;
		else
			bEditedAfterRescan = true;
	}

	CRect rc;
	GetClientRect(&rc);

	CMyMemDC dc(pDC, &rc);

	m_movedLines.RemoveAll();

	CalculateBars();
	DrawBackground(&dc);

	// One plain sheet for all sides
	const CRect rcPage(m_bar[0].left, m_bar[0].top, m_bar[pDoc->m_nBuffers - 1].right, m_bar[0].bottom);
	dc.FillSolidRect(&rcPage, pDoc->GetView(nGroup, 0)->GetColor(COLORINDEX_WHITESPACE));
	// Only a thin edge at the left and top
	const COLORREF clrEdge = WindowBorder::GetLineColor();
	dc.FillSolidRect(rcPage.left - 1, rcPage.top - 1, rcPage.Width() + 1, 1, clrEdge);
	dc.FillSolidRect(rcPage.left - 1, rcPage.top - 1, 1, rcPage.Height() + 1, clrEdge);

	// The theme decides the color of the marks, unless it uses plain text there
	COLORREF clrMark = static_cast<COLORREF>(GetOptionsMgr()->GetInt(OPT_CLR_WORDDIFF_TEXT));
	if (clrMark == CLR_NONE || clrMark == RGB(0, 0, 0) || clrMark == static_cast<COLORREF>(GetOptionsMgr()->GetInt(OPT_CLR_DIFF_TEXT)))
		clrMark = RGB(224, 64, 64);

	// Iterate the differences list and draw differences as colored blocks.

	// Don't recalculate blocks if we earlier determined it is not needed
	// This may save lots of processing
	if (m_bRecalculateBlocks)
		CalculateBlocks();

	unsigned nPrevEndY[3] = { UINT_MAX, UINT_MAX, UINT_MAX };
	const unsigned nCurDiff = pDoc->GetCurrentDiff();
	DIFFRANGE diCur;
	if (nCurDiff != -1)
		pDoc->m_diffList.GetDiff(nCurDiff, diCur);

	vector<DiffBlock>::const_iterator iter = m_diffBlocks.begin();
	for (; iter != m_diffBlocks.end(); ++iter)
	{
		if (nPaneNotModified == -1)
			continue;
		CMergeEditView *pView = pDoc->GetView(nGroup, nPaneNotModified);
		const bool bInsideDiff = (nCurDiff == (*iter).diff_index);

		for (int pane = 0; pane < pDoc->m_nBuffers; pane++)
		{
			if (pDoc->IsEditedAfterRescan(pane) || (*iter).top_line >= static_cast<unsigned>(pDoc->m_ptBuf[pane]->GetLineCount()))
				continue;
			const lineflags_t dwFlags = pDoc->m_ptBuf[pane]->GetLineFlags((*iter).top_line);
			if ((dwFlags & LF_GHOST) != 0 || nPrevEndY[pane] == (*iter).bottom_coord)
				continue;
			// Draw block
			CRect r(m_bar[pane].left, (*iter).top_coord, m_bar[pane].right, (*iter).bottom_coord);
			DrawRect(&dc, r, (dwFlags & LF_MOVED) ? RGB(138, 95, 192) : clrMark);
			nPrevEndY[pane] = (*iter).bottom_coord;
		}

		if (bEditedAfterRescan)
			continue;

		for (int pane = 0; pane < pDoc->m_nBuffers; pane++)
		{
			if (m_displayMovedBlocks && pane < 2)
			{
				int apparent0 = (*iter).top_line;
				int apparent1 = pDoc->RightLineInMovedBlock(pane, apparent0);
				const int nBlockHeight = (*iter).bottom_coord - (*iter).top_coord;
				if (apparent1 != -1)
				{
					MovedLine line;

					line.currentDiff = bInsideDiff || (nCurDiff != -1 && diCur.dbegin <= apparent1 && apparent1 <= diCur.dend);

					apparent0 = pView->GetSubLineIndex(apparent0);
					apparent1 = pView->GetSubLineIndex(apparent1);

					int leftUpper = (int) (apparent0 * m_lineInPix + m_nTopOffset);
					int leftLower = leftUpper + nBlockHeight - 1;
					int rightUpper = (int) (apparent1 * m_lineInPix + m_nTopOffset);
					int rightLower = rightUpper + nBlockHeight - 1;
					line.ptLeftUpper.x = line.ptLeftLower.x = m_bar[pane].right - 1;
					line.ptLeftUpper.y = leftUpper;
					line.ptLeftLower.y = leftLower;
					line.ptRightUpper.x = line.ptRightLower.x = m_bar[pane + 1].left;
					line.ptRightUpper.y = rightUpper;
					line.ptRightLower.y = rightLower;
					line.apparent0 = apparent0;
					line.apparent1 = apparent1;
					line.blockHeight = nBlockHeight;
					if (!m_movedLines.IsEmpty())
					{
						MovedLine& movedLineTail = m_movedLines.GetTail();
						if (line.apparent0 - movedLineTail.blockHeight - 1 == movedLineTail.apparent0 &&
						    line.apparent1 - movedLineTail.blockHeight - 1 == movedLineTail.apparent1)
						{
							line.ptLeftUpper = movedLineTail.ptLeftUpper;
							line.ptRightUpper = movedLineTail.ptRightUpper;
							line.apparent0 = movedLineTail.apparent0;
							line.apparent1 = movedLineTail.apparent1;
							line.blockHeight += movedLineTail.blockHeight;
							m_movedLines.RemoveTail();
						}
					}
					m_movedLines.AddTail(line);
				}
			}
		}
	}

	// Search results
	if (auto* pFrame = dynamic_cast<CMergeEditFrame*>(pDoc->GetParentFrame()))
	{
		int nLastY[3] = { -1, -1, -1 };
		const int nLineCount = pDoc->GetView(nGroup, 0)->GetLineCount();
		for (const auto& match : pFrame->GetSearchBar().GetMatches())
		{
			// The file can be shorter until the text is searched again
			if (match.line >= nLineCount)
				continue;
			const int y = static_cast<int>(pDoc->GetView(nGroup, 0)->GetSubLineIndex(match.line) * m_lineInPix + m_nTopOffset);
			if (y == nLastY[match.pane])
				continue;
			nLastY[match.pane] = y;
			dc.FillSolidRect(m_bar[match.pane].left, y, m_bar[match.pane].Width(), 2, RGB(242, 163, 58));
		}
	}

	if (m_displayMovedBlocks)
		DrawConnectLines(&dc);

	m_pSavedBackgroundBitmap.reset(CopyRectToBitmap(&dc, rc));

	// Since we have invalidated locationbar there is no previous
	// arearect to remove
	m_visibleTop = -1;
	m_visibleBottom = -1;
	DrawVisibleAreaRect(&dc);

	m_bDrawn = true;
}

/** 
 * @brief Draw one block of map.
 * @param [in] pDC Draw context.
 * @param [in] r Rectangle to draw.
 * @param [in] cr Color for rectangle.
 */
void CLocationView::DrawRect(CDC* pDC, const CRect& r, COLORREF cr)
{
	// Draw only colored blocks
	if (cr != CLR_NONE)
	{
		CRect drawRect(r);

		// With long files and small difference areas rect may become 0-height.
		// Make sure all diffs are drawn at least one pixel height.
		const int nMinHeight = (std::max)(pDC->GetDeviceCaps(LOGPIXELSY) / 96, 1);
		if (drawRect.Height() < nMinHeight)
			drawRect.bottom = drawRect.top + nMinHeight;
		pDC->FillSolidRect(drawRect, cr);
	}
}

/**
 * @brief Capture the mouse target.
 */
void CLocationView::OnLButtonDown(UINT nFlags, CPoint point) 
{
	SetCapture();
	if (m_bMoveCursorOnClick)
	{
		bool bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
		if (!GotoLocation(point, false, !bShift))
			CView::OnLButtonDown(nFlags, point);
	}
	OnMouseMove(nFlags, point);
}

/**
 * @brief Release the mouse target.
 */
void CLocationView::OnLButtonUp(UINT nFlags, CPoint point) 
{
	ReleaseCapture();

	CView::OnLButtonUp(nFlags, point);
}

/**
 * @brief Process drag action on a captured mouse.
 *
 * Reposition on every dragged movement.
 * The Screen update stress will be similar to a mouse wheeling.:-)
 */
void CLocationView::OnMouseMove(UINT nFlags, CPoint point) 
{
	if (GetCapture() == this)
	{
		CMergeDoc *pDoc = GetDocument();
		int nGroup = pDoc->GetActiveMergeView()->m_nThisGroup;

		// Don't go above bars.
		point.y = (std::max)(static_cast<int>(point.y), m_nTopOffset);

		// Vertical scroll handlers are range safe, so there is no need to
		// make sure value is valid and in range.
		int nSubLine = (int) (m_pixInLines * (point.y - m_nTopOffset));
		nSubLine -= pDoc->GetView(nGroup, 0)->GetScreenLines() / 2;
		if (nSubLine < 0)
			nSubLine = 0;

		// Just a random choose as both view share the same scroll bar.
		CWnd *pView = pDoc->GetView(nGroup, 0);

		SCROLLINFO si = { sizeof SCROLLINFO };
		si.fMask = SIF_POS;
		si.nPos = nSubLine;
		pView->SetScrollInfo(SB_VERT, &si);

		// The views are child windows of a splitter windows. Splitter window
		// doesn't accept scroll bar updates not send from scroll bar control.
		// So we need to update both views.
		int pane;
		int nBuffers = pDoc->m_nBuffers;
		for (pane = 0; pane < nBuffers; pane++)
			pDoc->GetView(nGroup, pane)->SendMessage(WM_VSCROLL, MAKEWPARAM(SB_THUMBPOSITION, 0), NULL);
	}

	CView::OnMouseMove(nFlags, point);
}

int  CLocationView::OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message)
{
	return MA_NOACTIVATE;
}

BOOL CLocationView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	CMergeEditView* pView = GetDocument()->GetActiveMergeView();
	if (pView)
		return static_cast<BOOL>(pView->SendMessage(WM_MOUSEWHEEL,
			MAKEWPARAM(nFlags, zDelta), MAKELPARAM(pt.x, pt.y)));
	return CView::OnMouseWheel(nFlags, zDelta, pt);
}

/**
 * User left double-clicked mouse
 * @todo We can give alternative action to a double clicking. 
 */
void CLocationView::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	bool bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
	if (!GotoLocation(point, false, !bShift))
		CView::OnLButtonDblClk(nFlags, point);
}

/**
 * @brief Scroll both views to point given.
 *
 * Scroll views to given line. There is two ways to scroll, based on
 * view lines (ghost lines counted in) or on real lines (no ghost lines).
 * In most cases view lines should be used as it avoids real line number
 * calculation and is able to scroll to all lines - real line numbers
 * cannot be used to scroll to ghost lines.
 *
 * @param [in] point Point to move to
 * @param [in] bRealLine `true` if we want to scroll using real line num,
 *                       `false` if view linenumbers are OK.
 * @param [in] bMoveAnchor if true the anchor is moved to the point
 * @return `true` if succeeds, `false` if point not inside bars.
 */
bool CLocationView::GotoLocation(const CPoint& point, bool bRealLine /*= true*/, bool bMoveAnchor)
{
	CRect rc;
	GetClientRect(rc);
	CMergeDoc* pDoc = GetDocument();

	if (!pDoc->GetActiveMergeView())
		return false;

	int line = -1;
	int bar = IsInsideBar(rc, point);
	if (bar == BAR_0 || bar == BAR_1 || bar == BAR_2)
	{
		line = GetLineFromYPos(point.y, bar, bRealLine);
	}
	else if (bar == BAR_YAREA)
	{
		// Outside bars, use left bar
		bar = BAR_0;
		line = GetLineFromYPos(point.y, bar, false);
	}
	else
		return false;

	pDoc->GetActiveMergeGroupView(0)->GotoLine(line, bRealLine, bar, bMoveAnchor);
	if (bar == BAR_0 || bar == BAR_1 || bar == BAR_2)
		pDoc->GetActiveMergeGroupView(bar)->SetFocus();

	return true;
}

/**
 * @brief Handle scroll events sent directly.
 *
 */
void CLocationView::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	if (pScrollBar == nullptr)
	{
		// Scroll did not come from a scroll bar
		// Send it to the right view instead
 	  CMergeDoc *pDoc = GetDocument();
		pDoc->GetActiveMergeGroupView(pDoc->m_nBuffers - 1)->SendMessage(WM_VSCROLL,
			MAKELONG(nSBCode, nPos), (LPARAM)NULL);
		return;
	}
	CView::OnVScroll (nSBCode, nPos, pScrollBar);
}

/**
 * Show context menu and handle user selection.
 */
void CLocationView::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	if (point.x == -1 && point.y == -1)
	{
		//keystroke invocation
		CRect rect;
		GetClientRect(rect);
		ClientToScreen(rect);

		point = rect.TopLeft();
		point.Offset(5, 5);
	}

	CRect rc;
	CPoint pt = point;
	GetClientRect(rc);
	ScreenToClient(&pt);
	BCMenu menu;
	VERIFY(menu.LoadMenu(IDR_POPUP_LOCATIONBAR));
	I18n::TranslateMenu(menu.m_hMenu);

	BCMenu* pPopup = static_cast<BCMenu *>(menu.GetSubMenu(0));
	ASSERT(pPopup != nullptr);

	CCmdUI cmdUI;
	cmdUI.m_pMenu = pPopup;
	cmdUI.m_nIndexMax = cmdUI.m_pMenu->GetMenuItemCount();
	for (cmdUI.m_nIndex = 0 ; cmdUI.m_nIndex < cmdUI.m_nIndexMax ; ++cmdUI.m_nIndex)
	{
		cmdUI.m_nID = cmdUI.m_pMenu->GetMenuItemID(cmdUI.m_nIndex);
		switch (cmdUI.m_nID)
		{
		case ID_DISPLAY_MOVED_NONE:
			cmdUI.SetRadio(!m_displayMovedBlocks);
			break;
		case ID_DISPLAY_MOVED_ALL:
			cmdUI.SetRadio(m_displayMovedBlocks);
			break;
		case ID_LOCBAR_MOVECURSOR_ONCLICK:
			cmdUI.SetCheck(m_bMoveCursorOnClick);
			break;
		}
	}

	String strItem;
	String strNum;
	int nLine = -1;
	int bar = IsInsideBar(rc, pt);

	// If cursor over bar, format string with linenumber, else disable item
	if (bar != BAR_NONE)
	{
		// If outside bar area use left bar
		if (bar == BAR_YAREA)
			bar = BAR_0;
		nLine = GetLineFromYPos(pt.y, bar);
		strNum = strutils::to_str(nLine + 1); // Show linenumber not lineindex
	}
	else
		pPopup->EnableMenuItem(ID_LOCBAR_GOTODIFF, MF_GRAYED);
	strItem = strutils::format_string1(_("G&o to Line %1"), strNum);
	pPopup->SetMenuText(ID_LOCBAR_GOTODIFF, strItem.c_str(), MF_BYCOMMAND);

	// invoke context menu
	// we don't want to use the main application handlers, so we use flags TPM_NONOTIFY | TPM_RETURNCMD
	// and handle the command after TrackPopupMenu
	int command = pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY  | TPM_RETURNCMD, point.x, point.y, AfxGetMainWnd());

	CMergeDoc* pDoc = GetDocument();
	switch (command)
	{
	case ID_LOCBAR_GOTODIFF:
		pDoc->GetActiveMergeGroupView(0)->GotoLine(nLine, true, bar);
		if (bar == BAR_0 || bar == BAR_1 || bar == BAR_2)
			pDoc->GetActiveMergeGroupView(bar)->SetFocus();
		break;
	case ID_EDIT_WMGOTO:
		pDoc->GetActiveMergeGroupView(0)->WMGoto();
		break;
	case ID_DISPLAY_MOVED_NONE:
		SetConnectMovedBlocks(false);
		pDoc->SetDetectMovedBlocks(false);
		break;
	case ID_DISPLAY_MOVED_ALL:
		SetConnectMovedBlocks(true);
		pDoc->SetDetectMovedBlocks(true);
		break;
	case ID_LOCBAR_MOVECURSOR_ONCLICK:
		SetMoveCursorOnClick(!m_bMoveCursorOnClick);
		GetOptionsMgr()->SaveOption(OPT_LOCBAR_MOVECURSOR_ONCLICK, m_bMoveCursorOnClick);
		break;
	}
}

/** 
 * @brief Calculates view/real line in file from given YCoord in bar.
 * @param [in] nYCoord ycoord in pane
 * @param [in] bar bar/file
 * @param [in] bRealLine `true` if real line is returned, `false` for view line
 * @return 0-based index of view/real line in file [0...lines-1]
 */
int CLocationView::GetLineFromYPos(int nYCoord, int bar, bool bRealLine /*= true*/)
{
	CMergeEditView *pView = GetDocument()->GetActiveMergeGroupView(bar);

	int nSubLineIndex = (int) (m_pixInLines * (nYCoord - m_nTopOffset));

	// Keep sub-line index in range.
	if (nSubLineIndex < 0)
	{
		nSubLineIndex = 0;
	}
	else if (nSubLineIndex >= pView->GetSubLineCount())
	{
		nSubLineIndex = pView->GetSubLineCount() - 1;
	}

	// Find the real (not wrapped) line number from sub-line index.
	int nLine = 0;
	int nSubLine = 0;
	pView->GetLineBySubLine(nSubLineIndex, nLine, nSubLine);

	// We've got a view line now
	if (!bRealLine)
		return nLine;

	// Get real line (exclude ghost lines)
	CMergeDoc* pDoc = GetDocument();
	const int nRealLine = pDoc->m_ptBuf[bar]->ComputeRealLine(nLine);
	return nRealLine;
}

/** 
 * @brief Determines if given coords are inside left/right bar.
 * @param rc [in] size of locationpane client area
 * @param pt [in] point we want to check, in client coordinates.
 * @return LOCBAR_TYPE area where point is.
 */
int CLocationView::IsInsideBar(const CRect& rc, const POINT& pt)
{
	CMergeDoc *pDoc = GetDocument();
	for (int pane = 0; pane < pDoc->m_nBuffers; pane++)
	{
		if (m_bar[pane].PtInRect(pt))
			return BAR_0 + pane;
	}
	if (pt.y >= m_bar[0].top && pt.y < m_bar[0].bottom)
		return BAR_YAREA;
	return BAR_NONE;
}

/** 
 * @brief Draws rect indicating visible area in file views.
 *
 * @param [in] nTopLine New topline for indicator
 * @param [in] nBottomLine New bottomline for indicator
 * @todo This function duplicates too much DrawRect() code.
 */
void CLocationView::DrawVisibleAreaRect(CDC *pClientDC, int nTopLine, int nBottomLine)
{
	CMergeDoc* pDoc = GetDocument();
	int nGroup = pDoc->GetActiveMergeView()->m_nThisGroup;
	
	if (nTopLine == -1)
		nTopLine = pDoc->GetView(nGroup, 0)->GetTopSubLine();
	
	if (nBottomLine == -1)
	{
		const int nScreenLines = pDoc->GetView(nGroup, 1)->GetScreenLines();
		nBottomLine = nTopLine + nScreenLines;
	}

	const int lpx = pClientDC->GetDeviceCaps(LOGPIXELSX);
	auto pointToPixel = [lpx](int point) { return MulDiv(point, lpx, 72); };

	CRect rc;
	GetClientRect(rc);
	int nbLines = INT_MAX;
	pDoc->ForEachActiveGroupView([&](auto& pView) {
		nbLines = min(nbLines, pView->GetSubLineCount());
	});

	int nTopCoord = static_cast<int>(m_nTopOffset +
			(static_cast<double>(nTopLine * m_lineInPix)));
	int nBottomCoord = static_cast<int>(m_nTopOffset +
			(static_cast<double>(nBottomLine * m_lineInPix)));
	
	double xbarBottom = min(nbLines / m_pixInLines + m_nTopOffset, rc.Height() - m_nTopOffset);
	int barBottom = (int)xbarBottom;
	// Make sure bottom coord is in bar range
	nBottomCoord = min(nBottomCoord, barBottom);

	// Ensure visible area is at least minimum height
	const int nMinHeight = MulDiv(INDICATOR_MIN_HEIGHT, lpx, 96);
	if (nBottomCoord - nTopCoord < nMinHeight)
	{
		// If we have a high number of lines, it may be better
		// to keep the topline, otherwise the cursor can 
		// jump up and down unexpected
		nBottomCoord = nTopCoord + nMinHeight;
		if (nBottomCoord > rc.Height())
		{
			nBottomCoord = rc.Height();
			nTopCoord = (std::max)(nBottomCoord - nMinHeight, 0);
		}
	}

	// Store current values for later use (to check if area changes)
	m_visibleTop = nTopCoord;
	m_visibleBottom = nBottomCoord;

	CRect rcVisibleArea(m_bar[0].left - pointToPixel(3), m_visibleTop, m_bar[pDoc->m_nBuffers - 1].right + pointToPixel(3), m_visibleBottom);
	const COLORREF clrFrame = CEColor::GetIntermediateColor(GetSysColor(COLOR_BTNTEXT), GetSysColor(COLOR_3DFACE), 0.35f);
	pClientDC->Draw3dRect(&rcVisibleArea, clrFrame, clrFrame);
	DrawCursorMarker(pClientDC);
}

/** @brief Move the marker when the cursor is on another line. */
void CLocationView::UpdateCursorPos()
{
	CMergeEditView* pView = GetDocument()->GetActiveMergeView();
	if (!m_bDrawn || m_pSavedBackgroundBitmap == nullptr || pView == nullptr || pView->GetCursorPos().y == m_nCursorLine)
		return;
	CClientDC dc(this);
	CMyMemDC dcMem(&dc);
	DrawBitmap(&dcMem, 0, 0, m_pSavedBackgroundBitmap.get());
	DrawVisibleAreaRect(&dcMem);
}

/**
 * @brief Public function for updating visible area indicator.
 *
 * @param [in] nTopLine New topline for indicator
 * @param [in] nBottomLine New bottomline for indicator
 */
void CLocationView::UpdateVisiblePos(int nTopLine, int nBottomLine)
{
	if (m_bDrawn)
	{
		CMergeDoc *pDoc = GetDocument();
		int nGroup = pDoc->GetActiveMergeView()->m_nThisGroup;
		int pane = 0;
		if (std::all_of(m_nSubLineCount, m_nSubLineCount + pDoc->m_nBuffers,
			[&](int nSubLineCount) { return nSubLineCount == pDoc->GetView(nGroup, pane++)->GetSubLineCount(); }))
		{
			int nTopCoord = static_cast<int>(m_nTopOffset +
					(static_cast<double>(nTopLine * m_lineInPix)));
			int nBottomCoord = static_cast<int>(m_nTopOffset +
					(static_cast<double>(nBottomLine * m_lineInPix)));
			if (m_visibleTop != nTopCoord || m_visibleBottom != nBottomCoord)
			{
				// Visible area was changed
				if (m_pSavedBackgroundBitmap != nullptr)
				{
					CClientDC dc(this);
					CMyMemDC dcMem(&dc);
					// Clear previous visible rect
					DrawBitmap(&dcMem, 0, 0, m_pSavedBackgroundBitmap.get());

					DrawVisibleAreaRect(&dcMem, nTopLine, nBottomLine);
				}
			}
		}
		else
		{
			InvalidateRect(nullptr);
			for (pane = 0; pane < pDoc->m_nBuffers; pane++)
				m_nSubLineCount[pane] = pDoc->GetView(nGroup, pane)->GetSubLineCount();
		}
	}
}

/**
 * @brief Unset pointers to MergeEditView when location pane is closed.
 */
void CLocationView::OnClose()
{
	CView::OnClose();
}

/** 
 * @brief Draw lines connecting moved blocks.
 */
void CLocationView::DrawConnectLines(CDC* pClientDC)
{
	Gdiplus::Graphics graphics(pClientDC->GetSafeHdc());
	COLORREF clrMovedBlock = GetOptionsMgr()->GetInt(OPT_CLR_MOVEDBLOCK);
	COLORREF clrSelectedMovedBlock = GetOptionsMgr()->GetInt(OPT_CLR_SELECTED_MOVEDBLOCK);
	Gdiplus::SolidBrush brushMovedBlock(Gdiplus::Color(255, GetRValue(clrMovedBlock), GetGValue(clrMovedBlock), GetBValue(clrMovedBlock)));
	Gdiplus::SolidBrush brushSelectedMovedBlock(Gdiplus::Color(255, GetRValue(clrSelectedMovedBlock), GetGValue(clrSelectedMovedBlock), GetBValue(clrSelectedMovedBlock)));
	Gdiplus::Pen penMovedBlock(Gdiplus::Color(255, GetRValue(clrMovedBlock), GetGValue(clrMovedBlock), GetBValue(clrMovedBlock)));
	Gdiplus::Pen penSelectedMovedBlock(Gdiplus::Color(255, GetRValue(clrSelectedMovedBlock), GetGValue(clrSelectedMovedBlock), GetBValue(clrSelectedMovedBlock)));

	POSITION pos = m_movedLines.GetHeadPosition();
	graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

	while (pos != nullptr)
	{
		MovedLine line = m_movedLines.GetNext(pos);
		Gdiplus::Pen* pCurrentPen = line.currentDiff ? &penSelectedMovedBlock : &penMovedBlock;

		if (line.ptLeftLower.y - line.ptLeftUpper.y <= 1)
		{
			Gdiplus::Point points[4] = {
				Gdiplus::Point(line.ptLeftUpper.x, line.ptLeftUpper.y),
				Gdiplus::Point((line.ptLeftUpper.x + line.ptRightUpper.x) / 2, line.ptLeftUpper.y),
				Gdiplus::Point((line.ptLeftUpper.x + line.ptRightUpper.x) / 2, line.ptRightLower.y),
				Gdiplus::Point(line.ptRightUpper.x, line.ptRightUpper.y)
			};
			graphics.DrawBezier(pCurrentPen, points[0], points[1], points[2], points[3]);
		}
		else
		{
			Gdiplus::Point points[9] = {
				Gdiplus::Point(line.ptLeftUpper.x, line.ptLeftUpper.y),
				Gdiplus::Point((line.ptLeftUpper.x + line.ptRightUpper.x) / 2, line.ptLeftUpper.y),
				Gdiplus::Point((line.ptLeftUpper.x + line.ptRightUpper.x) / 2, line.ptRightUpper.y),
				Gdiplus::Point(line.ptRightUpper.x, line.ptRightUpper.y),
				Gdiplus::Point(line.ptRightLower.x, line.ptRightLower.y),
				Gdiplus::Point((line.ptLeftLower.x + line.ptRightLower.x) / 2, line.ptRightLower.y),
				Gdiplus::Point((line.ptLeftLower.x + line.ptRightLower.x) / 2, line.ptLeftLower.y),
				Gdiplus::Point(line.ptLeftLower.x, line.ptLeftLower.y),
				Gdiplus::Point(line.ptLeftUpper.x, line.ptLeftUpper.y)
			};
			Gdiplus::GraphicsPath path;
			path.StartFigure();
			path.AddBezier(points[0], points[1], points[2], points[3]);
			path.AddLine(points[3], points[4]);
			path.AddBezier(points[4], points[5], points[6], points[7]);
			path.CloseFigure();

			Gdiplus::SolidBrush* pCurrentBrush = line.currentDiff ? &brushSelectedMovedBlock : &brushMovedBlock;
			graphics.FillPath(pCurrentBrush, &path);
			graphics.DrawPath(pCurrentPen, &path);
		}
	}
}

/** 
 * @brief Request frame window to store sizes.
 *
 * When locationview size changes we want to save new size
 * for new windows. But we must do it through frame window.
 * @param [in] nType Type of resizing, SIZE_MAXIMIZED etc.
 * @param [in] cx New panel width.
 * @param [in] cy New panel height.
 */
void CLocationView::OnSize(UINT nType, int cx, int cy) 
{
	CView::OnSize(nType, cx, cy);

	// Height change needs block recalculation
	// TODO: Perhaps this should be determined from need to change bar size?
	// And we could change bar sizes more lazily, not from every one pixel change in size?
	if (cy != m_currentSize.cy)
		m_bRecalculateBlocks = true;

	if (cx != m_currentSize.cx)
	{
		if (m_hwndFrame != nullptr)
			::PostMessage(m_hwndFrame, MSG_STORE_PANESIZES, 0, 0);
	}

	m_currentSize.cx = cx;
	m_currentSize.cy = cy;
}

/** @brief Draw a small triangle at the left edge, at the line with the cursor. */
void CLocationView::DrawCursorMarker(CDC* pDC)
{
	CMergeEditView* pView = GetDocument()->GetActiveMergeView();
	if (pView == nullptr)
		return;
	m_nCursorLine = pView->GetCursorPos().y;
	if (m_nCursorLine < 0 || m_nCursorLine >= pView->GetLineCount())
		return;
	const float unit = pDC->GetDeviceCaps(LOGPIXELSX) / 96.0f;
	const float y = static_cast<float>(m_nTopOffset + (pView->GetSubLineIndex(m_nCursorLine) + 0.5) * m_lineInPix);
	const COLORREF clr = GetSysColor(COLOR_HIGHLIGHT);
	Gdiplus::Graphics graphics(pDC->GetSafeHdc());
	graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	Gdiplus::SolidBrush brush(Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)));
	const Gdiplus::PointF points[] = { { 0.0f, y - 5.0f * unit }, { 5.0f * unit, y }, { 0.0f, y + 5.0f * unit } };
	graphics.FillPolygon(&brush, points, 3);
}
