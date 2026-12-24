/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    Copyright (C) 1997-2000  Thingamahoochie Software
//    Author: Dean Grimm
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/** 
 * @file  EditorFilepathBar.cpp
 *
 * @brief Implementation file for CEditorFilepathBar class
 */

#include "stdafx.h"
#include "EditorFilepathBar.h"
#include "ClipboardHistoryMenu.h"
#include "cecolor.h"
#include "DarkModeLib.h"
#include "TempFile.h"
#include "paths.h"
#include "I18n.h"
#include "EazyIcons.h"
#include "locality.h"
#include "utils/hqbitmap.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

constexpr unsigned MAX_HISTORY_ITEMS = 15;

BEGIN_MESSAGE_MAP(CEditorFilePathBar, CDialogBar)
	ON_NOTIFY_EX (TTN_NEEDTEXT, 0, OnToolTipNotify)
	ON_CONTROL_RANGE (EN_SETFOCUS, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnSetFocusEdit)
	ON_CONTROL_RANGE (EN_KILLFOCUS, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnKillFocusEdit)
	ON_CONTROL_RANGE (EN_USER_CAPTION_CHANGED, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnChangeEdit)
	ON_CONTROL_RANGE (EN_USER_FILE_SELECTED, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnSelectEdit)
	ON_NOTIFY_RANGE (EN_USER_CUSTOMIZE_CONTEXT_MENU, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnCustomizeContextMenu)
	ON_NOTIFY_RANGE (EN_USER_MENU_ITEM_SELECTED, IDC_STATIC_TITLE_PANE0, IDC_STATIC_TITLE_PANE2, OnMenuItemSelected)
	ON_WM_LBUTTONDOWN()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()


/**
 * @brief Constructor.
 */
CEditorFilePathBar::CEditorFilePathBar()
: m_nPanes(2)
{
}

/**
 * @brief Destructor.
 */
CEditorFilePathBar::~CEditorFilePathBar()
{
}

/**
 * @brief Create the window.
 * This function subclasses the edit controls.
 * @param [in] pParentWnd Parent window for edit controls.
 * @return TRUE if succeeded, FALSE otherwise.
 */
BOOL CEditorFilePathBar::Create(CWnd* pParentWnd)
{
	if (! __super::Create(pParentWnd, CEditorFilePathBar::IDD, 
			CBRS_ALIGN_TOP | CBRS_TOOLTIPS | CBRS_FLYBY, AFX_IDW_CONTROLBAR_FIRST+29))
		return FALSE;

	NONCLIENTMETRICS ncm = { sizeof NONCLIENTMETRICS };
	if (SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof NONCLIENTMETRICS, &ncm, 0))
	{
		m_font.CreateFontIndirect(&ncm.lfMessageFont);
	}
	m_dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	LoadIcons();

	// subclass the two custom edit boxes
	for (int pane = 0; pane < static_cast<int>(std::size(m_Edit)); pane++)
	{
		m_Edit[pane].SubClassEdit(IDC_STATIC_TITLE_PANE0 + pane, this);
		m_Edit[pane].SetFont(&m_font);
		m_Edit[pane].SetMargins(Scale(3), Scale(3));
	}
	return TRUE;
};

void CEditorFilePathBar::LoadIcons()
{
	const int iconSize = Scale(16);
	m_bDarkIcons = EazyIcons::g_bDark;
	m_icons.DeleteImageList();
	m_iconsDisabled.DeleteImageList();
	LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(iconSize), EazyIcons::Count,
		iconSize, iconSize, m_icons, &m_iconsDisabled, m_bDarkIcons);
}

CSize CEditorFilePathBar::CalcFixedLayout(BOOL bStretch, BOOL bHorz)
{
	return CSize(SHRT_MAX, GetPathRowHeight() + (m_bInfoRow ? Scale(22) : 0));
}

/** 
 * @brief Resize both controls to an equal size.
 */
void CEditorFilePathBar::Resize()
{
	if (m_hWnd == nullptr)
		return;

	WINDOWPLACEMENT infoBar = {};
	GetWindowPlacement(&infoBar);

	int widths[3] = {};
	for (int pane = 0; pane < m_nPanes; pane++)
		widths[pane] = (infoBar.rcNormalPosition.right / m_nPanes) - ((pane == 0) ? 7 : 5);
	Resize(widths);
}

/** 
 * @brief Set widths.
 * This function resizes both controls to given size. The width is usually
 * same as the splitter view width.
 * @param [in] leftWidth Left-side control width.
 * @param [in] rightWidth Right-side control width.
 */
void CEditorFilePathBar::Resize(int widths[])
{
	if (m_hWnd == nullptr)
		return;

	int x = 0;
	CRect rcClient;
	GetClientRect(&rcClient);
	for (int pane = 0; pane < m_nPanes; pane++)
	{
		const int right = x + widths[pane] + (pane == 0 ? 5 : 7);
		LayoutPane(pane, CRect(x, 0, pane == m_nPanes - 1 ? (std::max)(right, x) : right, rcClient.Height()));
		x = right;
	}
	InvalidateRect(nullptr, false);
}

/**
 * @brief Place the path box, buttons and info row of one side.
 */
void CEditorFilePathBar::LayoutPane(int pane, const CRect& rc)
{
	PaneLayout& layout = m_layout[pane];
	for (auto& rcHit : layout.rcHit)
		rcHit.SetRectEmpty();
	const bool bCanSelect = m_Edit[pane].IsFileSelectionEnabled() || m_Edit[pane].IsFolderSelectionEnabled();
	const int top = Scale(1), bottom = GetPathRowHeight() - Scale(1);
	const int button = Scale(20), arrow = Scale(12);
	int right = rc.right - Scale(4);
	layout.right = right;
	if (m_saveFileCallbackfunc)
	{
		layout.rcHit[HitSave].SetRect(right - button, top, right, bottom);
		right -= button + Scale(2);
	}
	if (bCanSelect)
	{
		layout.rcHit[HitMore].SetRect(right - arrow, top, right, bottom);
		right -= arrow;
		layout.rcHit[HitOpen].SetRect(right - button, top, right, bottom);
		right -= button + Scale(3);
	}
	layout.rcPath.SetRect(rc.left + Scale(1), top, (std::max)(right, static_cast<int>(rc.left) + Scale(24)), bottom);
	CRect rcEdit = layout.rcPath;
	rcEdit.DeflateRect(1, 1);
	if (bCanSelect)
	{
		layout.rcHit[HitHistory].SetRect(rcEdit.right - Scale(18), rcEdit.top, rcEdit.right, rcEdit.bottom);
		rcEdit.right -= Scale(18);
	}
	CRect rcOld;
	m_Edit[pane].GetWindowRect(&rcOld);
	ScreenToClient(&rcOld);
	// Center the text in the box
	TEXTMETRIC tm;
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	dc.GetTextMetrics(&tm);
	dc.SelectObject(pOldFont);
	const int border = GetSystemMetrics(SM_CYEDGE);
	const int height = (std::min)(static_cast<int>(tm.tmHeight) + 2 * border, rcEdit.Height());
	rcEdit.top += (rcEdit.Height() - height) / 2;
	rcEdit.bottom = rcEdit.top + height;
	if (rcOld != rcEdit)
	{
		m_Edit[pane].MoveWindow(&rcEdit);
		m_Edit[pane].RefreshDisplayText();
	}
}

BOOL CEditorFilePathBar::OnEraseBkgnd(CDC* pDC)
{
	return TRUE; // everything is drawn in DoPaint
}

void CEditorFilePathBar::DoPaint(CDC* pDC)
{
	if (m_bDarkIcons != EazyIcons::g_bDark)
		LoadIcons();
	CRect rcBar;
	GetClientRect(&rcBar);
	CDC dcMem;
	CBitmap bitmap;
	dcMem.CreateCompatibleDC(pDC);
	bitmap.CreateCompatibleBitmap(pDC, rcBar.Width(), rcBar.Height());
	CBitmap* pOldBitmap = dcMem.SelectObject(&bitmap);
	CFont* pOldFont = dcMem.SelectObject(&m_font);
	dcMem.FillSolidRect(&rcBar, GetSysColor(COLOR_3DFACE));
	dcMem.SetBkMode(TRANSPARENT);
	for (int pane = 0; pane < m_nPanes; pane++)
		DrawPane(dcMem, pane);
	dcMem.SelectObject(pOldFont);
	const int nSaved = pDC->SaveDC();
	for (int pane = 0; pane < m_nPanes; pane++)
	{
		CRect rcEdit;
		m_Edit[pane].GetWindowRect(&rcEdit);
		ScreenToClient(&rcEdit);
		pDC->ExcludeClipRect(&rcEdit);
	}
	pDC->BitBlt(0, 0, rcBar.Width(), rcBar.Height(), &dcMem, 0, 0, SRCCOPY);
	pDC->RestoreDC(nSaved);
	dcMem.SelectObject(pOldBitmap);
}

/** @brief Draw a small down arrow in the middle of a rectangle. */
static void DrawDownArrow(CDC& dc, const CRect& rc, int size, COLORREF clr)
{
	const CPoint c = rc.CenterPoint();
	for (int i = 0; i < size; ++i)
		dc.FillSolidRect(c.x - (size - 1 - i), c.y - size / 2 + i, 2 * (size - 1 - i) + 1, 1, clr);
}

void CEditorFilePathBar::DrawPane(CDC& dc, int pane)
{
	PaneLayout& layout = m_layout[pane];
	if (layout.rcPath.IsRectEmpty())
		return;
	const COLORREF clrText = GetSysColor(COLOR_BTNTEXT);
	const COLORREF clrFace = GetSysColor(COLOR_3DFACE);
	const COLORREF clrHot = CEColor::GetIntermediateColor(GetSysColor(COLOR_HIGHLIGHT), clrFace, 0.2f);

	dc.FillSolidRect(&layout.rcPath, WindowBorder::GetLineColor());
	CRect rcInner = layout.rcPath;
	rcInner.DeflateRect(1, 1);
	dc.FillSolidRect(&rcInner, m_Edit[pane].GetBackColor());

	for (int hit = 0; hit < HitCount; ++hit)
	{
		if (!layout.rcHit[hit].IsRectEmpty() && m_hot == std::make_pair(pane, hit) && IsHitEnabled(pane, hit))
			dc.FillSolidRect(&layout.rcHit[hit], clrHot);
	}

	const int iconSize = Scale(16);
	auto drawIcon = [&](int hit, int icon) {
		const CRect& rc = layout.rcHit[hit];
		if (rc.IsRectEmpty())
			return;
		CImageList& list = IsHitEnabled(pane, hit) ? m_icons : m_iconsDisabled;
		if (list.GetSafeHandle())
			list.Draw(&dc, icon, CPoint(rc.left + (rc.Width() - iconSize) / 2, rc.top + (rc.Height() - iconSize) / 2), ILD_TRANSPARENT);
	};
	drawIcon(HitOpen, EazyIcons::Open);
	drawIcon(HitSave, EazyIcons::Save);
	for (int hit : { HitHistory, HitMore })
	{
		if (!layout.rcHit[hit].IsRectEmpty())
			DrawDownArrow(dc, layout.rcHit[hit], Scale(4), clrText);
	}

	for (int hit : { HitFormat, HitEncoding, HitEol })
		layout.rcHit[hit].SetRectEmpty();
	if (!m_bInfoRow)
		return;

	auto differs = [&](String HeaderFileInfo::* member) {
		for (int i = 0; i < m_nPanes; ++i)
			if (m_layout[i].info.*member != layout.info.*member && !(m_layout[i].info.*member).empty())
				return true;
		return false;
	};
	const int top = GetPathRowHeight(), bottom = top + Scale(20);
	int x = layout.rcPath.left + Scale(6);
	auto drawText = [&](const String& text, int hit, COLORREF clr) {
		if (text.empty())
			return;
		const int width = dc.GetTextExtent(text.c_str(), static_cast<int>(text.length())).cx;
		const bool bArrow = hit != HitNone;
		CRect rc(x - Scale(3), top, x + width + Scale(bArrow ? 15 : 3), bottom);
		if (rc.right > layout.right)
		{
			// No room for this and the following details
			x = layout.right;
			return;
		}
		if (hit != HitNone)
		{
			layout.rcHit[hit] = rc;
			if (m_hot == std::make_pair(pane, hit) && IsHitEnabled(pane, hit))
				dc.FillSolidRect(&rc, clrHot);
		}
		CRect rcText(x, top, x + width, bottom);
		dc.SetTextColor(clr);
		dc.DrawText(text.c_str(), static_cast<int>(text.length()), &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		if (bArrow)
			DrawDownArrow(dc, CRect(rc.right - Scale(12), top, rc.right, bottom), Scale(4), clrText);
		x = rc.right + Scale(12);
	};
	// Encoding and line ending are marked when the sides differ
	const COLORREF clrMark = GetRValue(clrText) > 128 ? RGB(255, 120, 120) : RGB(208, 0, 0);
	drawText(layout.date, HitNone, clrText);
	drawText(layout.size, HitNone, clrText);
	drawText(layout.info.format, HitFormat, clrText);
	drawText(layout.info.encoding, HitEncoding, differs(&HeaderFileInfo::encoding) ? clrMark : clrText);
	drawText(layout.info.eol, HitEol, differs(&HeaderFileInfo::eol) ? clrMark : clrText);
}

bool CEditorFilePathBar::IsModified(int pane) const
{
	CString text;
	m_Edit[pane].GetWindowText(text);
	return !text.IsEmpty() && text[0] == '*';
}

bool CEditorFilePathBar::IsHitEnabled(int pane, int hit) const
{
	return hit != HitSave || IsModified(pane);
}

std::pair<int, int> CEditorFilePathBar::HitTest(CPoint point) const
{
	for (int pane = 0; pane < m_nPanes; pane++)
		for (int hit = 0; hit < HitCount; ++hit)
			if (m_layout[pane].rcHit[hit].PtInRect(point))
				return { pane, hit };
	return { -1, HitNone };
}

void CEditorFilePathBar::OnMouseMove(UINT nFlags, CPoint point)
{
	const auto hot = HitTest(point);
	if (hot != m_hot)
	{
		m_hot = hot;
		InvalidateRect(nullptr, false);
		TRACKMOUSEEVENT tme{ sizeof tme, TME_LEAVE, m_hWnd, 0 };
		TrackMouseEvent(&tme);
	}
	__super::OnMouseMove(nFlags, point);
}

void CEditorFilePathBar::OnMouseLeave()
{
	m_hot = { -1, HitNone };
	InvalidateRect(nullptr, false);
	__super::OnMouseLeave();
}

void CEditorFilePathBar::OnLButtonDown(UINT nFlags, CPoint point)
{
	const auto [pane, hit] = HitTest(point);
	if (pane < 0 || !IsHitEnabled(pane, hit))
	{
		__super::OnLButtonDown(nFlags, point);
		return;
	}
	if (m_setFocusCallbackfunc)
		m_setFocusCallbackfunc(pane);
	const CRect rc = m_layout[pane].rcHit[hit];
	CPoint pt(rc.left, rc.bottom);
	ClientToScreen(&pt);
	switch (hit)
	{
	case HitHistory:
		ShowHistory(pane);
		break;
	case HitOpen:
		m_Edit[pane].PostMessage(WM_COMMAND, ID_EDITOR_SELECT_FILE);
		break;
	case HitMore:
		m_Edit[pane].SendMessage(WM_CONTEXTMENU, reinterpret_cast<WPARAM>(m_Edit[pane].m_hWnd), MAKELPARAM(pt.x, pt.y));
		break;
	case HitSave:
		if (m_saveFileCallbackfunc)
			m_saveFileCallbackfunc(pane);
		break;
	default:
		if (m_infoClickCallbackfunc)
			m_infoClickCallbackfunc(pane, hit == HitFormat ? HeaderInfoItem::Format : hit == HitEncoding ? HeaderInfoItem::Encoding : HeaderInfoItem::Eol, pt);
		break;
	}
	OnMouseLeave();
}

/** @brief List the recent paths under the path box. */
void CEditorFilePathBar::ShowHistory(int pane)
{
	const bool bFolders = m_Edit[pane].IsFolderSelectionEnabled() && !m_Edit[pane].IsFileSelectionEnabled();
	const auto recentPaths = GetRecentItems(pane, MAX_HISTORY_ITEMS,
		bFolders ? MruHelper::RecentItemType::FoldersOnly : MruHelper::RecentItemType::FilesOnly);
	CMenu menu;
	menu.CreatePopupMenu();
	UINT id = 1;
	for (const auto& path : recentPaths)
	{
		String text = path;
		strutils::replace(text, _T("&"), _T("&&"));
		menu.AppendMenu(MF_STRING, id++, text.c_str());
	}
	if (recentPaths.empty())
		menu.AppendMenu(MF_STRING | MF_GRAYED, id, _("< Empty >").c_str());
	CPoint pt(m_layout[pane].rcPath.left, m_layout[pane].rcPath.bottom);
	ClientToScreen(&pt);
	const int cmd = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, pt.x, pt.y, this);
	if (cmd > 0 && cmd <= static_cast<int>(recentPaths.size()))
		OnRecentItemSelected(pane, recentPaths[cmd - 1]);
}

void CEditorFilePathBar::EnableInfoRow(const std::function<HeaderFileInfo(int pane)> getInfo, const std::function<void(int pane, HeaderInfoItem item, CPoint ptScreen)> onClick)
{
	m_bInfoRow = true;
	m_getInfoCallbackfunc = getInfo;
	m_infoClickCallbackfunc = onClick;
	if (CFrameWnd* pFrame = GetParentFrame())
		pFrame->RecalcLayout();
}

/** @brief Read date and size of a file in the user's own format. */
bool CEditorFilePathBar::ReadFileDetails(PaneLayout& layout, const String& path)
{
	constexpr ULONGLONG interval = 2000;
	const ULONGLONG now = GetTickCount64();
	if (path == layout.statPath && now - layout.statTick < interval)
		return false;
	layout.statPath = path;
	layout.statTick = now;
	String date, size;
	WIN32_FILE_ATTRIBUTE_DATA data{};
	FILETIME ftLocal;
	SYSTEMTIME st, stLocal;
	if (!path.empty() && !paths::IsURLorCLSID(path) && GetFileAttributesEx(path.c_str(), GetFileExInfoStandard, &data) &&
		(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 && FileTimeToSystemTime(&data.ftLastWriteTime, &st) &&
		SystemTimeToTzSpecificLocalTime(nullptr, &st, &stLocal) && SystemTimeToFileTime(&stLocal, &ftLocal))
	{
		tchar_t szDate[80]{}, szTime[80]{};
		GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &stLocal, nullptr, szDate, static_cast<int>(std::size(szDate)));
		GetTimeFormat(LOCALE_USER_DEFAULT, 0, &stLocal, nullptr, szTime, static_cast<int>(std::size(szTime)));
		date = String(szDate) + _T(" ") + szTime;
		const ULONGLONG bytes = (static_cast<ULONGLONG>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
		size = strutils::format_string1(_("%1 bytes"), locality::NumToLocaleStr(static_cast<int64_t>(bytes)));
	}
	const bool bChanged = date != layout.date || size != layout.size;
	layout.date = date;
	layout.size = size;
	return bChanged;
}

void CEditorFilePathBar::UpdateInfoRow()
{
	if (!m_bInfoRow || m_hWnd == nullptr)
		return;
	bool bChanged = false;
	for (int pane = 0; pane < m_nPanes; ++pane)
	{
		PaneLayout& layout = m_layout[pane];
		bChanged |= ReadFileDetails(layout, m_Edit[pane].GetPath());
		if (m_getInfoCallbackfunc)
		{
			const HeaderFileInfo info = m_getInfoCallbackfunc(pane);
			if (info.format != layout.info.format || info.encoding != layout.info.encoding || info.eol != layout.info.eol)
			{
				layout.info = info;
				bChanged = true;
			}
		}
	}
	if (bChanged)
		InvalidateRect(nullptr, false);
}

INT_PTR CEditorFilePathBar::OnToolHitTest(CPoint point, TOOLINFO* pTI) const
{
	const auto [pane, hit] = HitTest(point);
	if (pane < 0)
		return __super::OnToolHitTest(point, pTI);
	const INT_PTR id = 1 + pane * HitCount + hit;
	if (pTI != nullptr)
	{
		const String texts[HitCount] = { _("Recent"), _("Open"), _("More commands"), _("Save"), _("File format used for colors"), _("Encoding"), _("Line ending") };
		pTI->hwnd = m_hWnd;
		pTI->uId = id;
		pTI->rect = m_layout[pane].rcHit[hit];
		pTI->lpszText = _tcsdup(texts[hit].c_str());
	}
	return id;
}

/**
 * @brief Called when tooltip is about to be shown.
 * In this function we set the tooltip text shown.
 */
BOOL CEditorFilePathBar::OnToolTipNotify(UINT id, NMHDR * pTTTStruct, LRESULT * pResult)
{
	if (m_hWnd == nullptr)
		return FALSE;

	TOOLTIPTEXT *pTTT = (TOOLTIPTEXT *)pTTTStruct;
	if (pTTT->uFlags & TTF_IDISHWND)
	{
		// idFrom is actually the HWND of the CEdit 
		int nID = ::GetDlgCtrlID((HWND)pTTTStruct->idFrom);
		if(nID == IDC_STATIC_TITLE_PANE0 || nID == IDC_STATIC_TITLE_PANE1 || nID == IDC_STATIC_TITLE_PANE2)
		{
			// compute max width : 97% of application width or 80% or full screen width
			CRect rect;
			GetWindowRect(rect);
			int maxWidth = (int)(rect.Width() * .97);
			CRect rectScreen; 
			SystemParametersInfo(SPI_GETWORKAREA, 0, rectScreen, 0);
			if (rectScreen.Width() * .8 > maxWidth)
				maxWidth = (int)(rectScreen.Width() * .8);

			// use the tooltip font
			HANDLE hFont = (HANDLE) ::SendMessage(pTTTStruct->hwndFrom, WM_GETFONT, 0, 0);
			CClientDC tempDC(this);
			HANDLE hOldFont = ::SelectObject(tempDC.GetSafeHdc(),hFont);

			// fill in the returned structure
			CFilepathEdit * pItem = static_cast<CFilepathEdit*>(GetDlgItem(nID));
			pTTT->lpszText = const_cast<tchar_t *>(pItem->GetUpdatedTipText(&tempDC, maxWidth).c_str());

			// set old font back
			if (hOldFont != nullptr)
				::SelectObject(tempDC.GetSafeHdc(),hOldFont);

			// we must set TTM_SETMAXTIPWIDTH to use \n in tooltips
			// just to do the first time, but how to access the tooltip during init ?
			::SendMessage(pTTTStruct->hwndFrom, TTM_SETMAXTIPWIDTH, 0, 5000);
			SetToolTipsFirstTime(pTTTStruct->hwndFrom);
			return TRUE;
		}
	}
	return FALSE;
}

void CEditorFilePathBar::OnSetFocusEdit(UINT id)
{
	const int pane = id - IDC_STATIC_TITLE_PANE0;
	if (pane < 0 || pane >= m_nPanes)
		return;
	InvalidateRect(nullptr, false);
	if (m_setFocusCallbackfunc)
		m_setFocusCallbackfunc(pane);
}

void CEditorFilePathBar::OnKillFocusEdit(UINT id)
{
	InvalidateRect(nullptr, false);
}

void CEditorFilePathBar::OnChangeEdit(UINT id)
{
	const int pane = id - IDC_STATIC_TITLE_PANE0;
	if (pane < 0 || pane >= m_nPanes)
		return;
	InvalidateRect(nullptr, false);
	if (m_captionChangedCallbackfunc)
	{
		CString text;
		m_Edit[pane].GetWindowText(text);
		m_captionChangedCallbackfunc(pane, (const tchar_t*)text);
	}
}

void CEditorFilePathBar::OnSelectEdit(UINT id)
{
	const int pane = id - IDC_STATIC_TITLE_PANE0;
	if (pane < 0 || pane >= m_nPanes)
		return;
	InvalidateRect(nullptr, false);
	String selectedPath = m_Edit[pane].GetSelectedPath();
	if (m_fileSelectedCallbackfunc)
		m_fileSelectedCallbackfunc(pane, selectedPath, _T(""));
	else if (m_folderSelectedCallbackfunc)
		m_folderSelectedCallbackfunc(pane, selectedPath);
}

/** 
 * @brief Get the path for one side
 *
 * @param [in] pane Index (0-based) of pane to update.
 */
String CEditorFilePathBar::GetCaption(int pane) const
{
	ASSERT (pane >= 0 && pane < static_cast<int>(std::size(m_Edit)));

	// Check for `nullptr` since window may be closing..
	if (m_hWnd == nullptr)
		return _T("");

	CString str;
	m_Edit[pane].GetWindowText(str);
	return String(str);
}

/** 
 * @brief Set the path for one side
 *
 * @param [in] pane Index (0-based) of pane to update.
 * @param [in] lpszString New text for pane.
 */
void CEditorFilePathBar::SetCaption(int pane, const String& sString)
{
	ASSERT (pane >= 0 && pane < static_cast<int>(std::size(m_Edit)));

	// Check for `nullptr` since window may be closing..
	if (m_hWnd == nullptr)
		return;

	m_Edit[pane].SetOriginalText(sString);
}

String CEditorFilePathBar::GetPath(int pane) const
{
	ASSERT (pane >= 0 && pane < static_cast<int>(std::size(m_Edit)));

	// Check for `nullptr` since window may be closing..
	if (m_hWnd == nullptr)
		return _T("");

	return m_Edit[pane].GetPath();
}

void CEditorFilePathBar::SetPath(int pane, const String& sString)
{
	ASSERT (pane >= 0 && pane < static_cast<int>(std::size(m_Edit)));

	// Check for `nullptr` since window may be closing..
	if (m_hWnd == nullptr)
		return;

	m_Edit[pane].SetPath(sString);
}

int CEditorFilePathBar::GetActive() const
{
	for (int pane = 0; pane < m_nPanes; pane++)
	{
		if (m_Edit[pane].GetActive())
			return pane;
	}
	return -1;
}

/** 
 * @brief Set the active status for one status (change the appearance)
 *
 * @param [in] pane Index (0-based) of pane to update.
 * @param [in] bActive If `true` activates pane, `false` deactivates.
 */
void CEditorFilePathBar::SetActive(int pane, bool bActive)
{
	ASSERT (pane >= 0 && pane < static_cast<int>(std::size(m_Edit)));

	// Check for `nullptr` since window may be closing..
	if (m_hWnd == nullptr)
		return;

	if (bActive != m_Edit[pane].GetActive())
		InvalidateRect(nullptr, false);
	m_Edit[pane].SetActive(bActive);
}

void CEditorFilePathBar::SetToolTipsFirstTime(HWND hTip)
{
	if (m_Tips.find(hTip) == m_Tips.end())
	{
		m_Tips.insert(hTip);
		DarkMode::setDarkTooltips(hTip, static_cast<int>(DarkMode::ToolTipsType::tooltip));
	}
}

void CEditorFilePathBar::EditActivePanePath()
{
	const int pane = GetActive();
	if (pane >= 0)
		m_Edit[pane].PostMessage(WM_COMMAND, ID_EDITOR_EDIT_PATH, 0);
}

void CEditorFilePathBar::SetOnGetRecentItemsCallback(const std::function<std::vector<String>(int pane, unsigned maxCount, MruHelper::RecentItemType type)> callbackfunc)
{
	m_getRecentItemsCallbackfunc = callbackfunc;
}

void CEditorFilePathBar::SetOnGetClipboardHistoryCallback(const std::function<std::vector<ClipboardHistory::Item>(unsigned maxCount)> callbackfunc)
{
	m_getClipboardHistoryCallbackfunc = callbackfunc;
}

std::vector<String> CEditorFilePathBar::GetRecentItems(int pane, unsigned maxCount, MruHelper::RecentItemType type) const
{
	if (m_getRecentItemsCallbackfunc)
		return m_getRecentItemsCallbackfunc(pane, maxCount, type);
	return {};
}

std::vector<ClipboardHistory::Item> CEditorFilePathBar::GetClipboardHistory(unsigned maxCount) const
{
	if (m_getClipboardHistoryCallbackfunc)
		return m_getClipboardHistoryCallbackfunc(maxCount);
	return {};
}

void CEditorFilePathBar::OnRecentItemSelected(int pane, const String& path)
{
	bool isFolder = false;
	if (!paths::IsURLorCLSID(path))
	{
		// Check if the path exists
		paths::PATH_EXISTENCE pathExists = paths::DoesPathExist(path);

		if (pathExists == paths::DOES_NOT_EXIST)
		{
			// Show error message in caption
			String errorMsg = strutils::format_string1(m_fileSelectedCallbackfunc ? _("File not found: %1") : _("Folder not found: %1"), path);
			SetCaption(pane, errorMsg);
			return;
		}
		 isFolder = paths::EndsWithSlash(path);
	}

	if (isFolder && m_folderSelectedCallbackfunc)
	{
		m_folderSelectedCallbackfunc(pane, path);
	}
	else if (!isFolder && m_fileSelectedCallbackfunc)
	{
		m_fileSelectedCallbackfunc(pane, path, _T(""));
	}
	else if (m_fileSelectedCallbackfunc)
	{
		// Fallback to file callback if folder callback is not set
		m_fileSelectedCallbackfunc(pane, path, _T(""));
	}
}

void CEditorFilePathBar::OnClipboardItemSelected(int pane, int itemIndex)
{
	// Use cached clipboard items to ensure consistency with displayed menu
	if (itemIndex < 0 || itemIndex >= static_cast<int>(m_cachedClipboardItems.size()))
		return;

	const auto& clipItem = m_cachedClipboardItems[itemIndex];

	// Determine which temp file to use - bitmap takes precedence over text
	String clipboardPath;
	std::shared_ptr<TempFile> tempFile;

	if (clipItem.pBitmapTempFile)
	{
		// Use bitmap temp file
		clipboardPath = clipItem.pBitmapTempFile->GetPath();
		tempFile = clipItem.pBitmapTempFile;
	}
	else if (clipItem.pTextTempFile)
	{
		// Use text temp file
		clipboardPath = clipItem.pTextTempFile->GetPath();
		tempFile = clipItem.pTextTempFile;
	}
	else
	{
		// No valid content
		return;
	}

	// Check if the clipboard content file exists
	paths::PATH_EXISTENCE pathExists = paths::DoesPathExist(clipboardPath);
	if (pathExists == paths::DOES_NOT_EXIST)
		return;

	// Save the temp file to prevent deletion
	// Limit the number of cached temp files to prevent memory leak
	constexpr size_t MAX_TEMP_FILES = 50;
	if (m_tempFiles.size() >= MAX_TEMP_FILES)
	{
		// Remove oldest temp files
		m_tempFiles.erase(m_tempFiles.begin(), m_tempFiles.begin() + (m_tempFiles.size() - MAX_TEMP_FILES + 1));
	}
	m_tempFiles.push_back(tempFile);

	// Use file callback to notify about the clipboard content (always treated as file)
	// Pass the description so the caller can set the caption
	if (m_fileSelectedCallbackfunc)
	{
		m_fileSelectedCallbackfunc(pane, clipboardPath, clipItem.description);
	}
	else if (m_folderSelectedCallbackfunc)
	{
		String path = strutils::trim_ws(clipItem.previewText);
		if (!path.empty() && path[0] == '"')
		{
			// Remove surrounding quotes if present
			path = path.substr(1, path.length() - 2);
		}
		paths::PATH_EXISTENCE pathExists2 = paths::DoesPathExist(path);
		if (pathExists2 == paths::DOES_NOT_EXIST || pathExists2 == paths::IS_EXISTING_FILE)
		{
			// Show error message in caption
			String errorMsg = strutils::format_string1(_("Folder not found: %1"), path);
			SetCaption(pane, errorMsg);
			return;
		}
		m_folderSelectedCallbackfunc(pane, path);
	}
}

void CEditorFilePathBar::OnMenuItemSelected(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
	NMMENUITEMSELECTED* pNM = reinterpret_cast<NMMENUITEMSELECTED*>(pNMHDR);
	const int pane = id - IDC_STATIC_TITLE_PANE0;

	if (pane < 0 || pane >= m_nPanes)
	{
		*pResult = 0;
		return;
	}

	UINT menuId = pNM->menuId;

	// Handle recent item selection
	if (menuId >= ID_EDITOR_RECENT_FIRST && menuId <= ID_EDITOR_RECENT_LAST)
	{
		int index = menuId - ID_EDITOR_RECENT_FIRST;

		// Get the actual path from the stored recent items
		MruHelper::RecentItemType itemType = MruHelper::RecentItemType::All;
		if (m_Edit[pane].IsFileSelectionEnabled() && !m_Edit[pane].IsFolderSelectionEnabled())
			itemType = MruHelper::RecentItemType::FilesOnly;
		else if (m_Edit[pane].IsFolderSelectionEnabled() && !m_Edit[pane].IsFileSelectionEnabled())
			itemType = MruHelper::RecentItemType::FoldersOnly;

		auto recentPaths = GetRecentItems(pane, MAX_HISTORY_ITEMS, itemType);
		if (index < static_cast<int>(recentPaths.size()))
		{
			OnRecentItemSelected(pane, recentPaths[index]);
		}
	}
	// Handle clipboard history selection
	else if (menuId >= ID_EDITOR_CLIPBOARD_FIRST && menuId <= ID_EDITOR_CLIPBOARD_LAST)
	{
		int index = menuId - ID_EDITOR_CLIPBOARD_FIRST;
		OnClipboardItemSelected(pane, index);
	}
	// Handle "Open Clipboard" menu item - opens the current clipboard content
	else if (menuId == ID_EDITOR_OPEN_CLIPBOARD)
	{
		// Open the most recent clipboard item (index 0)
		OnClipboardItemSelected(pane, 0);
	}
	else if (menuId == ID_EDITOR_SAVE_FILE)
	{
		// Notify parent to save the current file
		if (m_saveFileCallbackfunc)
			m_saveFileCallbackfunc(pane);
	}

	*pResult = 0;
}

void CEditorFilePathBar::OnCustomizeContextMenu(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
	NMHEADERBARCONTEXTMENU* pNM = reinterpret_cast<NMHEADERBARCONTEXTMENU*>(pNMHDR);
	CMenu* pPopup = pNM->pMenu;
	const int pane = id - IDC_STATIC_TITLE_PANE0;

	if (pane < 0 || pane >= m_nPanes)
	{
		*pResult = 0;
		return;
	}

	// Determine which type of items to show based on enabled callbacks
	MruHelper::RecentItemType itemType = MruHelper::RecentItemType::All;
	if (m_Edit[pane].IsFileSelectionEnabled() && !m_Edit[pane].IsFolderSelectionEnabled())
		itemType = MruHelper::RecentItemType::FilesOnly;
	else if (m_Edit[pane].IsFolderSelectionEnabled() && !m_Edit[pane].IsFileSelectionEnabled())
		itemType = MruHelper::RecentItemType::FoldersOnly;
	// Add Recent Files/Folders submenu
	auto recentPaths = GetRecentItems(pane, MAX_HISTORY_ITEMS, itemType);
	if (!recentPaths.empty())
	{
		pPopup->AppendMenu(MF_SEPARATOR);

		CMenu recentMenu;
		recentMenu.CreatePopupMenu();
		int ID = ID_EDITOR_RECENT_FIRST;
		for (size_t i = 0; i < recentPaths.size() && ID <= ID_EDITOR_RECENT_LAST; ++i, ++ID)
		{
			// Extract filename or folder name for display
			String displayName;
			if (paths::EndsWithSlash(recentPaths[i]))
			{
				// For folders, get the last directory name
				String pathWithoutSlash = recentPaths[i].substr(0, recentPaths[i].length() - 1);
				displayName = paths::FindFileName(pathWithoutSlash);
			}
			else
			{
				// For files, get the filename
				displayName = paths::FindFileName(recentPaths[i]);
			}

			String menuText = strutils::format(_T("&%c %s"), "123456789abcdef"[i], displayName.c_str());
			recentMenu.AppendMenu(MF_STRING, ID, menuText.c_str());
		}
		pPopup->AppendMenu(MF_POPUP, reinterpret_cast<UINT_PTR>(recentMenu.m_hMenu), _("Recent F&iles or Folders").c_str());
		recentMenu.Detach();
	}

	// Add Clipboard History submenu
	// Cache clipboard items for consistency between menu display and selection
	m_cachedClipboardItems = GetClipboardHistory(MAX_HISTORY_ITEMS);
	if (m_cachedClipboardItems.size() > 1)
		ClipboardHistoryMenu::PopulateMenu(pPopup, m_cachedClipboardItems, ID_EDITOR_CLIPBOARD_FIRST, ID_EDITOR_CLIPBOARD_LAST);

	*pResult = 0;
}
