/**
 * @file  LineDetailsBar.cpp
 *
 * @brief Pane at the bottom that shows the current line of every side under each other.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "LineDetailsBar.h"
#include "Clipboard.h"
#include "EazyIcons.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "MergeLineFlags.h"
#include "OptionsMgr.h"
#include "SyntaxColors.h"
#include "Merge.h"
#include "cecolor.h"
#include "utils/hqbitmap.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CLineDetailsBar, CControlBar)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_HSCROLL()
	ON_WM_LBUTTONDOWN()
	ON_WM_CONTEXTMENU()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()

/** @brief Characters that are read and drawn, to stay fast with very long lines. */
static constexpr int MAX_CHARS = 20000;
/** @brief Characters that are measured and drawn at once. Windows cannot draw more than 8192. */
static constexpr int MAX_RUN = 1000;

BOOL CLineDetailsBar::Create(CWnd* pParentWnd, UINT nID)
{
	m_dwStyle = CBRS_ALIGN_BOTTOM;
	const CString className = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW));
	if (!CWnd::Create(className, _T(""), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, CRect(0, 0, 0, 0), pParentWnd, nID))
		return FALSE;
	RefreshOptions();
	return TRUE;
}

void CLineDetailsBar::RefreshOptions()
{
	Options::DiffColors::Load(GetOptionsMgr(), m_colors);
	LOGFONT lf{};
	if (m_pDoc != nullptr && m_pDoc->GetView(0, 0) != nullptr)
		m_pDoc->GetView(0, 0)->GetFont(lf);
	if (lf.lfHeight == 0)
		lf = theApp.m_lfDiff;
	m_lf = lf;
	m_font.DeleteObject();
	m_font.CreateFontIndirect(&lf);
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	TEXTMETRIC tm;
	dc.GetTextMetrics(&tm);
	m_nCharWidth = dc.GetTextExtent(_T("0"), 1).cx;
	dc.SelectObject(pOldFont);
	m_nRowHeight = (std::max)(static_cast<int>(tm.tmHeight), GetSystemMetrics(SM_CYSMICON)) + 1;
	m_rows.clear();
	if (CFrameWnd* pFrame = GetParentFrame())
		pFrame->RecalcLayout();
	UpdateLine();
}

CSize CLineDetailsBar::CalcFixedLayout(BOOL, BOOL)
{
	// Always with room for the scroll bar, so that the height stays the same
	const int nRows = m_pDoc != nullptr ? m_pDoc->m_nBuffers : 2;
	return CSize(SHRT_MAX, nRows * (m_nRowHeight + 1) + 1 + GetSystemMetrics(SM_CYHSCROLL));
}

void CLineDetailsBar::UpdateLine()
{
	if (m_hWnd == nullptr || m_pDoc == nullptr || !IsWindowVisible())
		return;
	const int nBuffers = m_pDoc->m_nBuffers;
	std::vector<Row> rows(nBuffers);
	const int nPane = m_pDoc->GetLastActivePane();
	CMergeEditView* pActive = m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, nPane);
	if (pActive == nullptr || !pActive->IsInitialized())
		return;
	LOGFONT lf{};
	m_pDoc->GetView(0, 0)->GetFont(lf);
	if (lf.lfHeight != 0 && (memcmp(&lf, &m_lf, offsetof(LOGFONT, lfFaceName)) != 0 || _tcscmp(lf.lfFaceName, m_lf.lfFaceName) != 0))
	{
		// The font or zoom of the text was changed
		RefreshOptions();
		return;
	}
	const CEPoint ptCursor = pActive->GetCursorPos();
	const int nLine = ptCursor.y;
	m_nTabSize = (std::max)(pActive->GetTabSize(), 1);
	for (int pane = 0; pane < nBuffers; ++pane)
	{
		CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[pane].get();
		Row& row = rows[pane];
		if (nLine < 0 || nLine >= pBuf->GetLineCount())
		{
			row.bMissing = true;
			continue;
		}
		const lineflags_t dwFlags = pBuf->GetLineFlags(nLine);
		row.bMissing = (dwFlags & LF_GHOST) != 0;
		row.bTrivial = (dwFlags & LF_TRIVIAL) != 0;
		row.bDiff = (dwFlags & (LF_DIFF | LF_TRIVIAL)) != 0;
		if (!row.bMissing)
		{
			const int nLength = (std::min)(pBuf->GetLineLength(nLine), MAX_CHARS);
			if (nLength > 0)
				row.text.assign(pBuf->GetLineChars(nLine), nLength);
			row.bEol = pBuf->GetFullLineLength(nLine) > pBuf->GetLineLength(nLine);
		}
	}
	uint64_t nState = m_pDoc->IsEditedAfterRescan() ? 1 : 0;
	for (int pane = 0; pane < nBuffers; ++pane)
		nState = nState * 1000003 + m_pDoc->m_ptBuf[pane]->m_dwCurrentRevisionNumber * 31 + m_pDoc->m_ptBuf[pane]->GetLineCount();
	const bool bSameText = nState == m_nState && nLine == m_nLine && std::equal(rows.begin(), rows.end(), m_rows.begin(), m_rows.end(),
		[](const Row& a, const Row& b) { return a.text == b.text && a.bMissing == b.bMissing && a.bDiff == b.bDiff && a.bTrivial == b.bTrivial; });
	m_nState = nState;
	const bool bAnyMissing = std::any_of(rows.begin(), rows.end(), [](const Row& row) { return row.bMissing; });
	const bool bAnyDiff = std::any_of(rows.begin(), rows.end(), [](const Row& row) { return row.bDiff || row.bMissing; });
	if (bAnyDiff && !m_pDoc->IsEditedAfterRescan())
	{
		if (bAnyMissing)
		{
			for (auto& row : rows)
			{
				row.bDiff = !row.bMissing;
				if (nBuffers == 2 && !row.text.empty())
					row.diffs.emplace_back(0, static_cast<int>(row.text.length()));
			}
		}
		else if (bSameText)
		{
			// Finding the different words again is slow with long lines
			for (int pane = 0; pane < nBuffers; ++pane)
				rows[pane].diffs = m_rows[pane].diffs;
		}
		else
		{
			for (const WordDiff& diff : m_pDoc->GetWordDiffArray(nLine))
			{
				for (int pane = 0; pane < nBuffers; ++pane)
				{
					if (diff.beginline[pane] > nLine || diff.endline[pane] < nLine)
						continue;
					const int nLength = static_cast<int>(rows[pane].text.length());
					const int begin = diff.beginline[pane] < nLine ? 0 : (std::min)(diff.begin[pane], nLength);
					const int end = diff.endline[pane] > nLine ? nLength : (std::min)(diff.end[pane], nLength);
					if (begin < end)
						rows[pane].diffs.emplace_back(begin, end);
				}
			}
		}
	}
	const bool bLineChanged = nLine != m_nLine || !(rows == m_rows);
	if (!bLineChanged && nPane == m_nActivePane && ptCursor.x == m_nCursorChar)
		return;
	const bool bNewLine = nLine != m_nLine;
	m_rows = std::move(rows);
	m_nLine = nLine;
	m_nActivePane = nPane;
	m_nCursorChar = ptCursor.x;
	UpdateScrollBar();

	// Show the first difference of a new line, or keep the cursor in view
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	CRect rc;
	GetClientRect(&rc);
	const int nView = (std::max)(static_cast<int>(rc.Width()) - GetTextLeft(), m_nCharWidth);
	int x = CharToX(dc, m_rows[m_nActivePane], m_nCursorChar);
	if (bNewLine)
	{
		int xDiff = INT_MAX;
		for (const auto& row : m_rows)
			if (!row.diffs.empty())
				xDiff = (std::min)(xDiff, CharToX(dc, row, row.diffs[0].first));
		x = xDiff == INT_MAX ? 0 : xDiff;
	}
	dc.SelectObject(pOldFont);
	int nPos = bNewLine ? 0 : m_nScroll;
	if (x < nPos || x > nPos + nView - 4 * m_nCharWidth)
		nPos = x - nView / 3;
	ScrollTo(nPos);
	Invalidate(FALSE);
}

int CLineDetailsBar::GetTextLeft() const
{
	return GetSystemMetrics(SM_CXSMICON) + m_nCharWidth / 2;
}

std::vector<CLineDetailsBar::Run> CLineDetailsBar::MakeRuns(CDC& dc, const Row& row) const
{
	std::vector<Run> runs;
	const int nLength = static_cast<int>(row.text.length());
	size_t nDiff = 0;
	int x = 0;
	for (int i = 0; i < nLength; )
	{
		while (nDiff < row.diffs.size() && row.diffs[nDiff].second <= i)
			++nDiff;
		const bool bDiff = nDiff < row.diffs.size() && row.diffs[nDiff].first <= i;
		const int nLimit = nDiff >= row.diffs.size() ? nLength : bDiff ? row.diffs[nDiff].second : row.diffs[nDiff].first;
		const tchar_t ch = row.text[i];
		const tchar_t kind = ch == ' ' || ch == '\t' ? ch : 0;
		int end = i + 1;
		if (kind != '\t')
		{
			while (end < nLimit && end < nLength && (end - i < MAX_RUN || IS_LOW_SURROGATE(row.text[end])) && (kind != 0 ? row.text[end] == kind : row.text[end] != ' ' && row.text[end] != '\t'))
				++end;
		}
		int width = 0;
		if (kind == ' ')
			width = (end - i) * m_nCharWidth;
		else if (kind == '\t')
			width = (m_nTabSize - (x / m_nCharWidth) % m_nTabSize) * m_nCharWidth;
		else
			width = dc.GetTextExtent(row.text.c_str() + i, end - i).cx;
		runs.push_back({ i, end, x, width, bDiff, kind });
		x += width;
		i = end;
	}
	return runs;
}

int CLineDetailsBar::CharToX(CDC& dc, const Row& row, int nChar) const
{
	int x = 0;
	for (const Run& run : MakeRuns(dc, row))
	{
		if (nChar < run.end)
		{
			if (nChar <= run.begin)
				return run.x;
			return run.x + (run.kind == ' ' ? (nChar - run.begin) * m_nCharWidth :
				static_cast<int>(dc.GetTextExtent(row.text.c_str() + run.begin, nChar - run.begin).cx));
		}
		x = run.x + run.width;
	}
	return x;
}

int CLineDetailsBar::XToChar(CDC& dc, const Row& row, int x) const
{
	for (const Run& run : MakeRuns(dc, row))
	{
		if (x >= run.x + run.width)
			continue;
		if (run.kind == '\t')
			return x < run.x + run.width / 2 ? run.begin : run.end;
		int nBest = run.begin;
		for (int i = run.begin; i <= run.end; ++i)
		{
			const int nLeft = run.x + (run.kind == ' ' ? (i - run.begin) * m_nCharWidth :
				static_cast<int>(dc.GetTextExtent(row.text.c_str() + run.begin, i - run.begin).cx));
			if (nLeft > x + m_nCharWidth / 2)
				break;
			nBest = i;
		}
		return nBest;
	}
	return static_cast<int>(row.text.length());
}

int CLineDetailsBar::GetRowAt(CPoint point) const
{
	const int nRow = (point.y - 1) / (m_nRowHeight + 1);
	return point.y >= 1 && nRow < static_cast<int>(m_rows.size()) ? nRow : -1;
}

BOOL CLineDetailsBar::OnEraseBkgnd(CDC*)
{
	return TRUE;
}

void CLineDetailsBar::OnPaint()
{
	CPaintDC dcPaint(this);
	CRect rc;
	GetClientRect(&rc);
	if (rc.IsRectEmpty())
		return;
	CDC dc;
	CBitmap bitmap;
	dc.CreateCompatibleDC(&dcPaint);
	bitmap.CreateCompatibleBitmap(&dcPaint, rc.Width(), rc.Height());
	CBitmap* pOldBitmap = dc.SelectObject(&bitmap);
	CFont* pOldFont = dc.SelectObject(&m_font);
	const COLORREF clrFace = GetSysColor(COLOR_3DFACE);
	const COLORREF clrShadow = WindowBorder::GetLineColor();
	const CEColor clrText = theApp.GetMainSyntaxColors()->GetColor(COLORINDEX_NORMALTEXT);
	dc.FillSolidRect(&rc, clrFace);
	dc.FillSolidRect(0, 0, rc.right, 1, clrShadow);
	dc.SetBkMode(TRANSPARENT);
	const int nIcon = GetSystemMetrics(SM_CXSMICON);
	const int nTextLeft = GetTextLeft();
	const int nRows = static_cast<int>(m_rows.size());
	int xCursor = -1;
	if (m_nActivePane < nRows && !m_rows[m_nActivePane].bMissing)
		xCursor = nTextLeft - m_nScroll + CharToX(dc, m_rows[m_nActivePane], m_nCursorChar);
	for (int i = 0; i < nRows; ++i)
	{
		const Row& row = m_rows[i];
		const int top = 1 + i * (m_nRowHeight + 1);
		dc.FillSolidRect(0, top + m_nRowHeight, rc.right, 1, clrShadow);
		const bool bActive = i == m_nActivePane;
		auto tint = [&](CEColor clr) {
			return bActive ? clr : CEColor::GetIntermediateColor(m_colors.clrInactiveTint, clr, m_colors.nInactiveTintPercent / 100.0f);
		};
		if (!row.bMissing)
			DrawCopyArrow(dc, CRect(1, top, 1 + nIcon, top + m_nRowHeight), i == nRows - 1, CanCopyLine(i));
		if (row.bMissing)
			continue;
		const int nSaved = dc.SaveDC();
		dc.IntersectClipRect(nTextLeft, top, rc.right, top + m_nRowHeight);
		const int nLeft = nTextLeft - m_nScroll;
		const auto runs = MakeRuns(dc, row);
		const int nWidth = (runs.empty() ? 0 : runs.back().x + runs.back().width) + (row.bEol ? m_nCharWidth : 0);
		const CEColor clrBack = !row.bDiff ? theApp.GetMainSyntaxColors()->GetColor(COLORINDEX_BKGND) :
			row.bTrivial ? m_colors.clrTrivial : m_colors.clrDiff;
		dc.FillSolidRect(nLeft, top, nWidth, m_nRowHeight, tint(clrBack));
		const CEColor clrMark = CEColor::GetIntermediateColor(clrText, clrBack, 0.4f);
		const CEColor clrDiffText = m_colors.clrWordDiffText == static_cast<uint32_t>(CLR_NONE) ? clrText : m_colors.clrWordDiffText;
		const bool bDiffBack = m_colors.clrWordDiff != m_colors.clrDiff;
		for (const Run& run : runs)
		{
			if (nLeft + run.x > rc.right)
				break;
			if (nLeft + run.x + run.width < nTextLeft)
				continue;
			if (run.bDiff && bDiffBack)
				dc.FillSolidRect(nLeft + run.x, top, run.width, m_nRowHeight, tint(m_colors.clrWordDiff));
			CRect rcRun(nLeft + run.x, top, nLeft + run.x + run.width, top + m_nRowHeight);
			dc.SetTextColor(tint(run.bDiff ? clrDiffText : run.kind != 0 ? clrMark : clrText));
			if (run.kind == ' ')
			{
				const String dots(run.end - run.begin, static_cast<tchar_t>(0xB7));
				const std::vector<int> widths(dots.length(), m_nCharWidth);
				dc.ExtTextOut(rcRun.left, top, 0, nullptr, dots.c_str(), static_cast<UINT>(dots.length()), const_cast<int*>(widths.data()));
			}
			else if (run.kind == '\t')
			{
				dc.ExtTextOut(rcRun.left, top, 0, nullptr, _T("\xBB"), 1, nullptr);
			}
			else
			{
				dc.ExtTextOut(rcRun.left, top, 0, nullptr, row.text.c_str() + run.begin, run.end - run.begin, nullptr);
			}
		}
		if (row.bEol)
		{
			dc.SetTextColor(tint(clrMark));
			dc.ExtTextOut(nLeft + nWidth - m_nCharWidth, top, 0, nullptr, _T("\xA4"), 1, nullptr);
		}
		if (xCursor >= nTextLeft)
			dc.FillSolidRect(xCursor, top, 1, m_nRowHeight, CEColor::GetIntermediateColor(clrText, clrFace, 0.3f));
		dc.RestoreDC(nSaved);
	}
	dcPaint.BitBlt(0, 0, rc.Width(), rc.Height(), &dc, 0, 0, SRCCOPY);
	dc.SelectObject(pOldFont);
	dc.SelectObject(pOldBitmap);
}

void CLineDetailsBar::UpdateScrollBar()
{
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	m_nTextWidth = 0;
	for (const auto& row : m_rows)
		m_nTextWidth = (std::max)(m_nTextWidth, CharToX(dc, row, static_cast<int>(row.text.length())) + 2 * m_nCharWidth);
	dc.SelectObject(pOldFont);
	CRect rc;
	GetClientRect(&rc);
	SCROLLINFO si{ sizeof si, SIF_PAGE | SIF_RANGE };
	si.nMax = m_nTextWidth;
	si.nPage = (std::max)(static_cast<int>(rc.Width()) - GetTextLeft(), 1);
	SetScrollInfo(SB_HORZ, &si);
}

void CLineDetailsBar::ScrollTo(int nPos)
{
	CRect rc;
	GetClientRect(&rc);
	const int nMax = (std::max)(m_nTextWidth - (static_cast<int>(rc.Width()) - GetTextLeft()), 0);
	nPos = std::clamp(nPos, 0, nMax);
	if (nPos != m_nScroll)
	{
		m_nScroll = nPos;
		Invalidate(FALSE);
	}
	SetScrollPos(SB_HORZ, m_nScroll);
}

void CLineDetailsBar::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);
	if (!m_rows.empty())
	{
		UpdateScrollBar();
		ScrollTo(m_nScroll);
	}
}

void CLineDetailsBar::OnHScroll(UINT nSBCode, UINT, CScrollBar*)
{
	SCROLLINFO si{ sizeof si, SIF_ALL };
	GetScrollInfo(SB_HORZ, &si);
	int nPos = m_nScroll;
	switch (nSBCode)
	{
	case SB_LINELEFT:  nPos -= 4 * m_nCharWidth; break;
	case SB_LINERIGHT: nPos += 4 * m_nCharWidth; break;
	case SB_PAGELEFT:  nPos -= si.nPage; break;
	case SB_PAGERIGHT: nPos += si.nPage; break;
	case SB_LEFT:      nPos = 0; break;
	case SB_RIGHT:     nPos = si.nMax; break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: nPos = si.nTrackPos; break;
	}
	ScrollTo(nPos);
}

bool CLineDetailsBar::CanCopyLine(int pane) const
{
	const int nRows = static_cast<int>(m_rows.size());
	const int nTarget = pane == nRows - 1 ? pane - 1 : pane + 1;
	return pane >= 0 && pane < nRows && nTarget >= 0 && m_rows[pane].bDiff && !m_rows[pane].bTrivial && !m_rows[pane].bMissing &&
		!m_pDoc->GetMergeResultBuildState() && !m_pDoc->m_ptBuf[nTarget]->GetReadOnly();
}

/** @brief Draw the arrow that copies a line. It is pale if both sides are the same. */
void CLineDetailsBar::DrawCopyArrow(CDC& dc, const CRect& rc, bool bLeft, bool bEnabled) const
{
	const float unit = rc.Width() / 16.0f, y = (rc.top + rc.bottom) / 2.0f;
	auto at = [&](float dx, float dy) { return Gdiplus::PointF(bLeft ? rc.right - 1 - dx * unit : rc.left + dx * unit, y + dy * unit); };
	const Gdiplus::PointF points[] = { at(1.5f, -2.5f), at(8.0f, -2.5f), at(8.0f, -5.5f), at(14.0f, 0.0f), at(8.0f, 5.5f), at(8.0f, 2.5f), at(1.5f, 2.5f) };
	const BYTE alpha = bEnabled ? 255 : 110;
	const Gdiplus::Color clrFill = EazyIcons::g_bDark ? Gdiplus::Color(alpha, 27, 94, 104) : Gdiplus::Color(alpha, 217, 240, 241);
	const Gdiplus::Color clrLine = EazyIcons::g_bDark ? Gdiplus::Color(alpha, 190, 204, 212) : Gdiplus::Color(alpha, 60, 74, 87);
	Gdiplus::Graphics graphics(dc.m_hDC);
	graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	Gdiplus::SolidBrush brush(clrFill);
	Gdiplus::Pen pen(clrLine, unit);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	graphics.FillPolygon(&brush, points, static_cast<int>(std::size(points)));
	graphics.DrawPolygon(&pen, points, static_cast<int>(std::size(points)));
}

/** @brief Copy the line of one side to the next side. */
void CLineDetailsBar::CopyLine(int pane)
{
	CMergeEditView* pView = m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, pane);
	if (m_nLine < 0 || m_nLine >= pView->GetLineCount())
		return;
	pView->SetFocus();
	pView->GoToChar(m_nLine, 0);
	// Another difference can still be selected
	m_pDoc->SetCurrentDiff(m_pDoc->m_diffList.LineToDiff(m_nLine));
	pView->SendMessage(WM_COMMAND, pane == m_pDoc->m_nBuffers - 1 ? ID_LINES_R2L : ID_LINES_L2R);
	UpdateLine();
}

void CLineDetailsBar::OnLButtonDown(UINT nFlags, CPoint point)
{
	const int nRow = GetRowAt(point);
	if (nRow < 0 || m_pDoc == nullptr)
	{
		__super::OnLButtonDown(nFlags, point);
		return;
	}
	if (point.x < GetSystemMetrics(SM_CXSMICON) + 2)
	{
		if (CanCopyLine(nRow))
			CopyLine(nRow);
		return;
	}
	int nChar = 0;
	{
		CClientDC dc(this);
		CFont* pOldFont = dc.SelectObject(&m_font);
		nChar = XToChar(dc, m_rows[nRow], point.x - GetTextLeft() + m_nScroll);
		dc.SelectObject(pOldFont);
	}
	CMergeEditView* pView = m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, nRow);
	pView->SetFocus();
	pView->GoToChar(m_nLine, nChar);
	UpdateLine();
}

BOOL CLineDetailsBar::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	CPoint pt;
	GetCursorPos(&pt);
	ScreenToClient(&pt);
	if (nHitTest == HTCLIENT && GetRowAt(pt) >= 0)
	{
		SetCursor(::LoadCursor(nullptr, pt.x >= GetSystemMetrics(SM_CXSMICON) + 2 ? IDC_IBEAM : CanCopyLine(GetRowAt(pt)) ? IDC_HAND : IDC_ARROW));
		return TRUE;
	}
	return __super::OnSetCursor(pWnd, nHitTest, message);
}

void CLineDetailsBar::OnContextMenu(CWnd*, CPoint point)
{
	CPoint pt = point;
	ScreenToClient(&pt);
	const int nRow = GetRowAt(pt);
	if (nRow < 0 || m_pDoc == nullptr)
		return;
	enum { CopyText = 1, CopyToOther, Hide };
	const Row row = m_rows[nRow];
	const bool bCanCopy = CanCopyLine(nRow);
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING | (row.bMissing ? MF_GRAYED : 0), CopyText, _("&Copy Line Text").c_str());
	menu.AppendMenu(MF_STRING | (bCanCopy ? 0 : MF_GRAYED), CopyToOther, _("Copy Line to &Other Side").c_str());
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING, Hide, _("&Hide Line Details").c_str());
	switch (menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, point.x, point.y, this))
	{
	case CopyText:
		ClipboardUtils::Put(row.text, m_hWnd);
		break;
	case CopyToOther:
		CopyLine(nRow);
		break;
	case Hide:
		GetParentFrame()->SendMessage(WM_COMMAND, ID_EAZY_LINE_DETAILS);
		break;
	}
}
