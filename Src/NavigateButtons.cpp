/**
 * @file  NavigateButtons.cpp
 *
 * @brief Small buttons below the vertical scroll bar: previous, what to go to, next.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "NavigateButtons.h"
#include "cecolor.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
struct TargetCommands { UINT previous, next; };
const TargetCommands Targets[] =
{
	{ ID_PREVDIFF, ID_NEXTDIFF },
	{ ID_EAZY_FIND_PREV, ID_EAZY_FIND_NEXT },
	{ ID_EDIT_GOTO_PREV_BOOKMARK, ID_EDIT_GOTO_NEXT_BOOKMARK },
	{ ID_EAZY_PREV_EDIT, ID_EAZY_NEXT_EDIT },
	{ ID_PREVCONFLICT, ID_NEXTCONFLICT },
};

/** @brief What the arrows go to, the same in all windows. */
int s_nTarget = 0;

int GetDpi()
{
	return CWindowDC(nullptr).GetDeviceCaps(LOGPIXELSX);
}
}

BEGIN_MESSAGE_MAP(CNavigateButtons, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_SIZE()
	ON_WM_MOUSEACTIVATE()
	ON_NOTIFY_EX(TTN_NEEDTEXT, 0, OnTipText)
END_MESSAGE_MAP()

BOOL CNavigateButtons::Create(CWnd* pParentWnd)
{
	const CString className = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(nullptr, IDC_ARROW));
	if (!CWnd::Create(className, _T(""), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, CRect(0, 0, 0, 0), pParentWnd, 0x7F01))
		return FALSE;
	if (m_tip.Create(this, TTS_ALWAYSTIP))
		for (int i = 0; i < ButtonCount; ++i)
			m_tip.AddTool(this, LPSTR_TEXTCALLBACK, CRect(0, 0, 0, 0), i + 1);
	return TRUE;
}

int CNavigateButtons::GetHeight() const
{
	return ButtonCount * MulDiv(18, GetDpi(), 96);
}

CRect CNavigateButtons::GetButtonRect(int nButton) const
{
	CRect rc;
	GetClientRect(&rc);
	// The buttons are at the bottom when the window is higher
	const int nHeight = (std::min)(static_cast<int>(rc.Height()), GetHeight());
	const int nTop = rc.Height() - nHeight;
	return CRect(0, nTop + nHeight * nButton / ButtonCount, rc.Width(), nTop + nHeight * (nButton + 1) / ButtonCount);
}

int CNavigateButtons::HitTest(CPoint point) const
{
	for (int i = 0; i < ButtonCount; ++i)
		if (GetButtonRect(i).PtInRect(point))
			return i;
	return -1;
}

void CNavigateButtons::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);
	if (m_tip.m_hWnd != nullptr)
		for (int i = 0; i < ButtonCount; ++i)
			m_tip.SetToolRect(this, i + 1, GetButtonRect(i));
}

void CNavigateButtons::OnPaint()
{
	CPaintDC dc(this);
	const COLORREF clrFace = GetSysColor(COLOR_3DFACE), clrText = GetSysColor(COLOR_BTNTEXT);
	const float unit = GetDpi() / 96.0f;
	CRect rcAbove;
	GetClientRect(&rcAbove);
	rcAbove.bottom = GetButtonRect(0).top;
	dc.FillSolidRect(&rcAbove, clrFace);
	auto toColor = [](COLORREF clr) { return Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)); };
	for (int i = 0; i < ButtonCount; ++i)
	{
		const CRect rc = GetButtonRect(i);
		dc.FillSolidRect(&rc, i == m_nHot ? CEColor::GetIntermediateColor(GetSysColor(COLOR_HIGHLIGHT), clrFace, 0.25f) : clrFace);
		Gdiplus::Graphics graphics(dc.m_hDC);
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		const float x = (rc.left + rc.right) / 2.0f, y = (rc.top + rc.bottom) / 2.0f;
		if (i == Target)
		{
			Gdiplus::Pen pen(toColor(clrText), 1.4f * unit);
			graphics.DrawEllipse(&pen, x - 3.0f * unit, y - 3.0f * unit, 6.0f * unit, 6.0f * unit);
			continue;
		}
		// Two small triangles that point up or down
		Gdiplus::SolidBrush brush(toColor(clrText));
		const float dir = i == Previous ? -1.0f : 1.0f;
		for (const float offset : { -4.0f, 0.5f })
		{
			const float base = y + dir * offset * unit;
			const Gdiplus::PointF points[] = { { x - 3.5f * unit, base }, { x + 3.5f * unit, base }, { x, base + dir * 3.5f * unit } };
			graphics.FillPolygon(&brush, points, 3);
		}
	}
}

void CNavigateButtons::Run(int nButton)
{
	if (nButton == Target)
		ShowTargetMenu();
	else if (nButton != -1)
		GetParentFrame()->PostMessage(WM_COMMAND, nButton == Previous ? Targets[s_nTarget].previous : Targets[s_nTarget].next);
}

String CNavigateButtons::GetTargetName(int nTarget)
{
	switch (nTarget)
	{
	case 1:  return _("Search results");
	case 2:  return _("Bookmarks");
	case 3:  return _("Edits");
	case 4:  return _("Conflicts");
	default: return _("Difference sections");
	}
}

void CNavigateButtons::ShowTargetMenu()
{
	CMenu menu;
	menu.CreatePopupMenu();
	for (int i = 0; i < static_cast<int>(std::size(Targets)); ++i)
		menu.AppendMenu(MF_STRING | (i == s_nTarget ? MF_CHECKED : 0), i + 1, GetTargetName(i).c_str());
	CRect rc = GetButtonRect(Target);
	ClientToScreen(&rc);
	const int nChosen = menu.TrackPopupMenu(TPM_RIGHTALIGN | TPM_VCENTERALIGN | TPM_NONOTIFY | TPM_RETURNCMD, rc.left, (rc.top + rc.bottom) / 2, this);
	if (nChosen > 0)
		s_nTarget = nChosen - 1;
}

String CNavigateButtons::GetTipText(int nButton) const
{
	const String name = GetTargetName(s_nTarget);
	switch (nButton)
	{
	case Previous: return strutils::format_string1(_("Previous (%1)"), name);
	case Next:     return strutils::format_string1(_("Next (%1)"), name);
	default:       return _("Choose what the arrows go to");
	}
}

BOOL CNavigateButtons::OnTipText(UINT, NMHDR* pNMHDR, LRESULT* pResult)
{
	static String s_text;
	s_text = GetTipText(static_cast<int>(pNMHDR->idFrom) - 1);
	reinterpret_cast<NMTTDISPINFO*>(pNMHDR)->lpszText = const_cast<LPTSTR>(s_text.c_str());
	*pResult = 0;
	return TRUE;
}

BOOL CNavigateButtons::PreTranslateMessage(MSG* pMsg)
{
	if (m_tip.m_hWnd != nullptr)
		m_tip.RelayEvent(pMsg);
	return CWnd::PreTranslateMessage(pMsg);
}

void CNavigateButtons::OnLButtonDown(UINT, CPoint point)
{
	Run(HitTest(point));
}

void CNavigateButtons::OnLButtonDblClk(UINT, CPoint point)
{
	Run(HitTest(point));
}

void CNavigateButtons::OnMouseMove(UINT nFlags, CPoint point)
{
	CWnd::OnMouseMove(nFlags, point);
	const int nHot = HitTest(point);
	if (nHot == m_nHot)
		return;
	if (m_nHot == -1)
	{
		TRACKMOUSEEVENT tme{ sizeof tme, TME_LEAVE, m_hWnd };
		TrackMouseEvent(&tme);
	}
	m_nHot = nHot;
	Invalidate(FALSE);
}

void CNavigateButtons::OnMouseLeave()
{
	m_nHot = -1;
	Invalidate(FALSE);
}
