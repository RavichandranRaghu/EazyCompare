/**
 * @file  HomeFrame.cpp
 *
 * @brief Home page with new comparisons, saved sessions and recent comparisons.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "HomeFrame.h"
#include "DarkModeLib.h"
#include "EazyIcons.h"
#include "MainFrm.h"
#include "Merge.h"
#include "MergeCmdLineInfo.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "cecolor.h"
#include "paths.h"
#include "utils/hqbitmap.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
constexpr UINT HOME_TILE = 2001, HOME_FILTER = 2020, HOME_LIST = 2021;
constexpr UINT_PTR TIMER_READ = 1;

struct Tile
{
	UINT command;
	int icon;
};
const Tile Tiles[] =
{
	{ ID_FILE_NEW, EazyIcons::TypeText },
	{ ID_FILE_NEW_FOLDER, EazyIcons::TypeFolder },
	{ ID_EAZY_NEW_FOLDER_SYNC, EazyIcons::FolderSync },
	{ ID_FILE_NEW3, EazyIcons::Merge },
	{ ID_FILE_NEW_TABLE, EazyIcons::TypeTable },
	{ ID_FILE_NEW_HEX, EazyIcons::TypeHex },
	{ ID_FILE_NEW_IMAGE, EazyIcons::TypePicture },
	{ ID_FILE_NEW_WEBPAGE, EazyIcons::TypeWebpage },
	{ ID_FILE_OPEN, EazyIcons::OpenWith },
};

String GetTileText(int i)
{
	switch (i)
	{
	case 0: return _("Text Compare");
	case 1: return _("Folder Compare");
	case 2: return _("Folder Sync");
	case 3: return _("Text Merge (3 sides)");
	case 4: return _("Table Compare");
	case 5: return _("Hex Compare");
	case 6: return _("Picture Compare");
	case 7: return _("Webpage Compare");
	default: return _("Open Files...");
	}
}

String FormatTime(const FILETIME& time)
{
	SYSTEMTIME st, stLocal;
	tchar_t date[80]{}, clock[80]{};
	if ((time.dwLowDateTime | time.dwHighDateTime) == 0 || !FileTimeToSystemTime(&time, &st) || !SystemTimeToTzSpecificLocalTime(nullptr, &st, &stLocal))
		return _T("");
	GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &stLocal, nullptr, date, static_cast<int>(std::size(date)));
	GetTimeFormat(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &stLocal, nullptr, clock, static_cast<int>(std::size(clock)));
	return String(date) + _T(" ") + clock;
}

}

IMPLEMENT_DYNCREATE(CHomeFrame, CMergeFrameCommon)

BEGIN_MESSAGE_MAP(CHomeFrame, CMergeFrameCommon)
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_SETFOCUS()
	ON_WM_DRAWITEM()
	ON_WM_CTLCOLOR()
	ON_WM_MDIACTIVATE()
	ON_WM_CONTEXTMENU()
	ON_WM_TIMER()
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_CONTROL_RANGE(BN_CLICKED, HOME_TILE, HOME_TILE + 8, OnTile)
	ON_CONTROL_RANGE(BN_SETFOCUS, HOME_TILE, HOME_TILE + 8, OnTileFocus)
	ON_EN_CHANGE(HOME_FILTER, OnFilterChanged)
	ON_EN_SETFOCUS(HOME_FILTER, OnFilterFocus)
	ON_NOTIFY(LVN_ITEMACTIVATE, HOME_LIST, OnListActivate)
	ON_NOTIFY(LVN_GETEMPTYMARKUP, HOME_LIST, OnGetEmptyMarkup)
	ON_NOTIFY(NM_SETFOCUS, HOME_LIST, OnListFocus)
END_MESSAGE_MAP()

static std::vector<CHomeFrame*> GetHomeFrames(CWnd* pMainFrame)
{
	std::vector<CHomeFrame*> frames;
	CWnd* pClient = pMainFrame != nullptr ? pMainFrame->GetDlgItem(AFX_IDW_PANE_FIRST) : nullptr;
	for (CWnd* pChild = pClient != nullptr ? pClient->GetWindow(GW_CHILD) : nullptr; pChild != nullptr; pChild = pChild->GetNextWindow())
		if (auto* pFrame = DYNAMIC_DOWNCAST(CHomeFrame, pChild))
			frames.push_back(pFrame);
	return frames;
}

CHomeFrame* CHomeFrame::Show(CMDIFrameWnd* pMainFrame, HMENU hMenu)
{
	const auto frames = GetHomeFrames(pMainFrame);
	if (!frames.empty())
	{
		frames[0]->ReadLists();
		pMainFrame->MDIActivate(frames[0]);
		return frames[0];
	}
	auto* pFrame = new CHomeFrame;
	pFrame->SetSharedMenu(hMenu);
	const tchar_t* wndClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(nullptr, IDC_ARROW), nullptr,
		AfxGetApp()->LoadIcon(IDR_MAINFRAME));
	if (!pFrame->Create(wndClass, _("Home").c_str(), WS_OVERLAPPEDWINDOW | WS_CHILD | WS_CLIPCHILDREN, rectDefault, pMainFrame) || !pFrame->CreateControls())
		return nullptr;
	const int nCmdShow = GetOptionsMgr()->GetBool(OPT_ACTIVE_FRAME_MAX) ? SW_SHOWMAXIMIZED : SW_SHOW;
	pFrame->ShowWindow(nCmdShow);
	pFrame->BringToTop(nCmdShow);
	pFrame->Layout();
	pFrame->m_tiles[0].SetFocus();
	return pFrame;
}

void CHomeFrame::RefreshAll()
{
	for (auto* pFrame : GetHomeFrames(AfxGetMainWnd()))
	{
		pFrame->UpdateColors();
		pFrame->ReadLists();
	}
}

bool CHomeFrame::CreateControls()
{
	m_dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	NONCLIENTMETRICS ncm{ sizeof ncm };
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
	m_font.CreateFontIndirect(&ncm.lfMessageFont);
	LOGFONT lf = ncm.lfMessageFont;
	lf.lfHeight = -MulDiv(12, m_dpi, 72);
	lf.lfWeight = FW_SEMIBOLD;
	m_fontTitle.CreateFontIndirect(&lf);

	const CRect rc(0, 0, 10, 10);
	for (int i = 0; i < static_cast<int>(std::size(m_tiles)); ++i)
	{
		if (!m_tiles[i].Create(GetTileText(i).c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | BS_NOTIFY, rc, this, HOME_TILE + i))
			return false;
		m_tiles[i].SetFont(&m_font);
	}
	if (!m_filter.CreateEx(WS_EX_CLIENTEDGE, _T("EDIT"), _T(""), WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, rc, this, HOME_FILTER))
		return false;
	m_filter.SetFont(&m_font);
	m_filter.SetCueBanner(_("Search sessions").c_str(), TRUE);
	if (!m_list.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER, rc, this, HOME_LIST))
		return false;
	m_list.SetFont(&m_font);
	m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP | LVS_EX_INFOTIP);
	m_list.InsertColumn(0, _("Name").c_str(), LVCFMT_LEFT, Scale(240));
	m_list.InsertColumn(1, _("Compared files or folders").c_str(), LVCFMT_LEFT, Scale(560));
	m_list.InsertColumn(2, _("Changed").c_str(), LVCFMT_LEFT, Scale(140));
	UpdateColors();
	ReadLists();
	return true;
}

void CHomeFrame::UpdateColors()
{
	const int size = Scale(32), smallSize = Scale(16);
	m_brush.DeleteObject();
	m_brush.CreateSolidBrush(GetSysColor(COLOR_WINDOW));
	m_icons.DeleteImageList();
	LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(size), EazyIcons::Count, size, size, m_icons, nullptr);
	CImageList smallIcons;
	LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(smallSize), EazyIcons::Count, smallSize, smallSize, smallIcons, nullptr);
	m_list.SetImageList(&smallIcons, LVSIL_SMALL);
	m_smallIcons.DeleteImageList();
	m_smallIcons.Attach(smallIcons.Detach());
	DarkMode::setWindowCtlColorSubclass(m_hWnd); // search field
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	// This dark theme has light group titles, DarkMode_Explorer has dark blue ones
	SetWindowTheme(m_list.m_hWnd, EazyIcons::g_bDark ? L"DarkMode_ItemsView" : L"Explorer", nullptr);
	SetWindowTheme(m_hWnd, EazyIcons::g_bDark ? L"DarkMode_Explorer" : L"Explorer", nullptr); // scroll bar
	m_list.SetBkColor(GetSysColor(COLOR_WINDOW));
	m_list.SetTextBkColor(GetSysColor(COLOR_WINDOW));
	m_list.SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	LVGROUPMETRICS metrics{ sizeof metrics, LVGMF_TEXTCOLOR };
	metrics.crHeader = GetSysColor(COLOR_WINDOWTEXT);
	m_list.SetGroupMetrics(&metrics);
	Invalidate();
}

void CHomeFrame::ReadLists()
{
	m_entries = SessionStore::List(SessionStore::Kind::Session);
	const auto workspaces = SessionStore::List(SessionStore::Kind::Workspace);
	m_entries.insert(m_entries.end(), workspaces.begin(), workspaces.end());
	m_recent = MruHelper::GetRecentCompares(GetOptionsMgr()->GetInt(OPT_MRU_MAX));
	FillList();
}

void CHomeFrame::FillList()
{
	if (m_list.m_hWnd == nullptr)
		return;
	CString filter;
	m_filter.GetWindowText(filter);
	const String search = strutils::makelower(static_cast<LPCTSTR>(filter));
	auto matches = [&](const String& name, const String& location) {
		return search.empty() || strutils::makelower(name).find(search) != String::npos || strutils::makelower(location).find(search) != String::npos;
	};
	enum { GroupPinned, GroupSessions, GroupWorkspaces, GroupRecent, GroupCount };
	UINT collapsed[GroupCount]{};
	for (int i = 0; i < GroupCount; ++i)
		collapsed[i] = static_cast<UINT>(m_list.SendMessage(LVM_GETGROUPSTATE, i, LVGS_COLLAPSED)) & LVGS_COLLAPSED;
	const int nSelected = GetSelectedItem();
	const String selected = nSelected >= 0 ? m_rows[m_list.GetItemData(nSelected)].key : String();
	int nSelect = -1;
	m_list.SetRedraw(FALSE);
	m_list.DeleteAllItems();
	m_list.RemoveAllGroups();
	m_rows.clear();
	m_list.EnableGroupView(TRUE);
	const String titles[GroupCount] = { _("Pinned"), _("Saved Sessions"), _("Workspaces"), _("Recent") };
	bool used[GroupCount]{};
	auto add = [&](int nGroup, int icon, const String& name, const String& location, const String& time, Row row) {
		if (!used[nGroup])
		{
			used[nGroup] = true;
			LVGROUP group{ sizeof group, LVGF_HEADER | LVGF_GROUPID | LVGF_STATE };
			group.pszHeader = const_cast<LPWSTR>(titles[nGroup].c_str());
			group.iGroupId = nGroup;
			group.stateMask = LVGS_COLLAPSIBLE | LVGS_COLLAPSED;
			group.state = LVGS_COLLAPSIBLE | collapsed[nGroup];
			m_list.InsertGroup(nGroup, &group);
		}
		LVITEM item{};
		item.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_GROUPID | LVIF_PARAM;
		item.iItem = m_list.GetItemCount();
		item.pszText = const_cast<LPTSTR>(name.c_str());
		item.iImage = icon;
		item.iGroupId = nGroup;
		item.lParam = static_cast<LPARAM>(m_rows.size());
		const int nItem = m_list.InsertItem(&item);
		m_list.SetItemText(nItem, 1, location.c_str());
		m_list.SetItemText(nItem, 2, time.c_str());
		if (!selected.empty() && row.key == selected)
			nSelect = nItem;
		m_rows.push_back(row);
	};
	for (const bool bPinned : { true, false })
	{
		for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
		{
			const auto& entry = m_entries[i];
			if (entry.bPinned != bPinned || !matches(entry.name, entry.location))
				continue;
			const bool bWorkspace = entry.kind == SessionStore::Kind::Workspace;
			add(bPinned ? GroupPinned : bWorkspace ? GroupWorkspaces : GroupSessions,
				entry.bLocked ? EazyIcons::Lock : bWorkspace ? EazyIcons::Workspace : entry.bFolder ? EazyIcons::TypeFolder : EazyIcons::TypeText,
				entry.name, entry.location, FormatTime(entry.time), Row{ i, -1, entry.path });
		}
	}
	for (int i = 0; i < static_cast<int>(m_recent.size()); ++i)
	{
		if (matches(m_recent[i].title, m_recent[i].params))
		{
			bool bFolder = false;
			const String location = MruHelper::GetLocation(m_recent[i].params, bFolder);
			add(GroupRecent, bFolder ? EazyIcons::TypeFolder : EazyIcons::TypeText, m_recent[i].title, location, _T(""), Row{ -1, i, m_recent[i].params });
		}
	}
	if (nSelect >= 0)
	{
		m_list.SetItemState(nSelect, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		m_list.EnsureVisible(nSelect, FALSE);
	}
	m_list.SetRedraw(TRUE);
	m_list.Invalidate();
	const bool bEmpty = m_rows.empty() && search.empty();
	if (bEmpty != m_bEmpty)
	{
		m_bEmpty = bEmpty;
		m_list.ShowWindow(bEmpty ? SW_HIDE : SW_SHOWNA);
		m_filter.ShowWindow(bEmpty ? SW_HIDE : SW_SHOWNA);
		Invalidate();
	}
}

void CHomeFrame::Layout()
{
	if (m_list.m_hWnd == nullptr || m_bInLayout || IsIconic())
		return;
	m_bInLayout = true;
	CRect rc;
	const int margin = Scale(24), gap = Scale(8);
	const int tileWidth = Scale(132), tileHeight = Scale(78);
	const int minListHeight = Scale(160);
	int width = 0, columns = 1;
	// The scroll bar changes the width, so the second pass uses the final width
	for (int pass = 0; pass < 2; ++pass)
	{
		GetClientRect(&rc);
		width = (std::max)(static_cast<int>(rc.Width()) - 2 * margin, tileWidth);
		columns = std::clamp((width + gap) / (tileWidth + gap), 1, static_cast<int>(std::size(m_tiles)));
		const int rows = (static_cast<int>(std::size(m_tiles)) + columns - 1) / columns;
		m_yListTitle = Scale(48) + rows * (tileHeight + gap) + Scale(12);
		SCROLLINFO si{ sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS };
		si.nMax = m_yListTitle + Scale(34) + minListHeight + Scale(16) - 1;
		si.nPage = static_cast<UINT>(rc.Height());
		si.nPos = m_yScroll;
		SetScrollInfo(SB_VERT, &si);
	}
	m_yScroll = GetScrollPos(SB_VERT);
	const int top = Scale(48) - m_yScroll;
	for (int i = 0; i < static_cast<int>(std::size(m_tiles)); ++i)
		WindowBorder::MoveControl(m_tiles[i], margin + (i % columns) * (tileWidth + gap), top + (i / columns) * (tileHeight + gap), tileWidth, tileHeight);
	const int filterWidth = (std::min)(Scale(260), width / 2);
	WindowBorder::MoveControl(m_filter, margin + width - filterWidth, m_yListTitle - m_yScroll, filterWidth, Scale(24));
	const int yList = m_yListTitle + Scale(34) - m_yScroll;
	WindowBorder::MoveControl(m_list, margin, yList, width, (std::max)(static_cast<int>(rc.bottom) - yList - Scale(16), minListHeight));
	m_list.SetColumnWidth(0, (std::max)(width / 4, Scale(160)));
	m_list.SetColumnWidth(2, Scale(140));
	m_list.SetColumnWidth(1, (std::max)(width - m_list.GetColumnWidth(0) - Scale(140) - GetSystemMetrics(SM_CXVSCROLL) - Scale(4), Scale(120)));
	Invalidate();
	m_bInLayout = false;
}

void CHomeFrame::ScrollTo(int y)
{
	if ((GetStyle() & WS_VSCROLL) == 0)
		return;
	m_yScroll = y;
	Layout();
}

/** @brief Set the focus to a control and scroll to it. */
void CHomeFrame::FocusControl(CWnd* pWnd)
{
	pWnd->SetFocus();
	CRect rc, rcClient;
	GetClientRect(&rcClient);
	pWnd->GetWindowRect(&rc);
	ScreenToClient(&rc);
	if (rc.top < 0)
		ScrollTo(m_yScroll + rc.top - Scale(8));
	else if (rc.bottom > rcClient.bottom)
		ScrollTo(m_yScroll + static_cast<int>((std::min)(rc.bottom - rcClient.bottom, rc.top)) + Scale(8));
}

void CHomeFrame::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	CRect rc;
	GetClientRect(&rc);
	switch (nSBCode)
	{
	case SB_LINEUP: ScrollTo(m_yScroll - Scale(32)); break;
	case SB_LINEDOWN: ScrollTo(m_yScroll + Scale(32)); break;
	case SB_PAGEUP: ScrollTo(m_yScroll - rc.Height()); break;
	case SB_PAGEDOWN: ScrollTo(m_yScroll + rc.Height()); break;
	case SB_TOP: ScrollTo(0); break;
	case SB_BOTTOM: ScrollTo(GetScrollLimit(SB_VERT)); break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: ScrollTo(static_cast<int>(nPos)); break;
	}
}

BOOL CHomeFrame::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	ScrollTo(m_yScroll - MulDiv(zDelta, Scale(96), WHEEL_DELTA));
	return TRUE;
}

void CHomeFrame::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);
	Layout();
}

BOOL CHomeFrame::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, GetSysColor(COLOR_WINDOW));
	return TRUE;
}

void CHomeFrame::OnPaint()
{
	CPaintDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_fontTitle);
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	const String titleNew = _("New Comparison"), titleOpen = _("Open");
	dc.TextOut(Scale(24), Scale(14) - m_yScroll, titleNew.c_str(), static_cast<int>(titleNew.length()));
	dc.TextOut(Scale(24), m_yListTitle - m_yScroll, titleOpen.c_str(), static_cast<int>(titleOpen.length()));
	if (m_bEmpty)
		DrawWelcome(dc);
	dc.SelectObject(pOldFont);
}

/** @brief Tell a new user what will be here, instead of an empty list. */
void CHomeFrame::DrawWelcome(CDC& dc)
{
	CRect rc;
	m_list.GetWindowRect(&rc);
	ScreenToClient(&rc);
	const COLORREF clrWindow = GetSysColor(COLOR_WINDOW), clrText = GetSysColor(COLOR_WINDOWTEXT);
	const COLORREF clrBox = CEColor::GetIntermediateColor(GetSysColor(COLOR_HIGHLIGHT), clrWindow, 0.03f);
	const COLORREF clrEdge = WindowBorder::GetLineColor();
	CPen pen(PS_SOLID, 1, clrEdge);
	CBrush brush(clrBox);
	CPen* pOldPen = dc.SelectObject(&pen);
	CBrush* pOldBrush = dc.SelectObject(&brush);
	dc.RoundRect(&rc, CPoint(Scale(12), Scale(12)));
	dc.SelectObject(pOldPen);
	dc.SelectObject(pOldBrush);

	const int size = Scale(32), line = Scale(26);
	int y = rc.top + (std::max)((rc.Height() - size - Scale(12) - 3 * line) / 2, Scale(8));
	if (m_icons.GetSafeHandle())
		m_icons.Draw(&dc, EazyIcons::Sessions, CPoint(rc.CenterPoint().x - size / 2, y), ILD_NORMAL);
	y += size + Scale(12);
	dc.SelectObject(&m_fontTitle);
	dc.SetTextColor(clrText);
	CRect rcText(rc.left + Scale(16), y, rc.right - Scale(16), y + line);
	dc.DrawText(_("Your comparisons will be listed here").c_str(), -1, &rcText, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	dc.SelectObject(&m_font);
	dc.SetTextColor(CEColor::GetIntermediateColor(clrText, clrWindow, 0.65f));
	rcText.top = rcText.bottom + Scale(4);
	rcText.bottom = rc.bottom - Scale(4);
	dc.DrawText(_("Choose a type above, or drop two files or folders on this window.\nSave a comparison as a session to open it again with one click.").c_str(), -1, &rcText, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
}

HBRUSH CHomeFrame::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	if (nCtlColor == CTLCOLOR_BTN)
		return m_brush;
	return __super::OnCtlColor(pDC, pWnd, nCtlColor);
}

void CHomeFrame::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT pDraw)
{
	const int nTile = nIDCtl - static_cast<int>(HOME_TILE);
	if (nTile < 0 || nTile >= static_cast<int>(std::size(m_tiles)))
	{
		__super::OnDrawItem(nIDCtl, pDraw);
		return;
	}
	CDC* pDC = CDC::FromHandle(pDraw->hDC);
	CRect rc(pDraw->rcItem);
	const COLORREF clrWindow = GetSysColor(COLOR_WINDOW), clrHighlight = GetSysColor(COLOR_HIGHLIGHT);
	const bool bPressed = (pDraw->itemState & ODS_SELECTED) != 0, bFocus = (pDraw->itemState & ODS_FOCUS) != 0;
	pDC->FillSolidRect(&rc, CEColor::GetIntermediateColor(clrHighlight, clrWindow, bPressed ? 0.25f : bFocus ? 0.10f : 0.03f));
	const COLORREF clrFrame = bFocus ? clrHighlight : WindowBorder::GetLineColor();
	pDC->Draw3dRect(&rc, clrFrame, clrFrame);
	const int size = Scale(32);
	if (m_icons.GetSafeHandle())
		m_icons.Draw(pDC, Tiles[nTile].icon, CPoint(rc.left + (rc.Width() - size) / 2, rc.top + Scale(12)), ILD_TRANSPARENT);
	CFont* pOldFont = pDC->SelectObject(&m_font);
	pDC->SetBkMode(TRANSPARENT);
	pDC->SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	CRect rcText(rc.left + 2, rc.top + Scale(48), rc.right - 2, rc.bottom - 2);
	const String text = GetTileText(nTile);
	pDC->DrawText(text.c_str(), static_cast<int>(text.length()), &rcText, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
	pDC->SelectObject(pOldFont);
}

void CHomeFrame::OnMDIActivate(BOOL bActivate, CWnd* pActivateWnd, CWnd* pDeactivateWnd)
{
	__super::OnMDIActivate(bActivate, pActivateWnd, pDeactivateWnd);
	if (bActivate)
	{
		SetTimer(TIMER_READ, 50, nullptr);
		GetParentFrame()->PostMessage(WM_USER + 1);
	}
}

void CHomeFrame::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TIMER_READ)
	{
		KillTimer(TIMER_READ);
		ReadLists();
		return;
	}
	__super::OnTimer(nIDEvent);
}

void CHomeFrame::OnSetFocus(CWnd* pOldWnd)
{
	if (m_list.m_hWnd == nullptr)
		return;
	CWnd* pLast = m_nFocusID != 0 ? GetDlgItem(m_nFocusID) : nullptr;
	FocusControl(pLast != nullptr ? pLast : &m_tiles[0]);
}

void CHomeFrame::OnTileFocus(UINT nID)
{
	m_nFocusID = nID;
}

void CHomeFrame::OnFilterFocus()
{
	m_nFocusID = HOME_FILTER;
}

void CHomeFrame::OnListFocus(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	m_nFocusID = HOME_LIST;
}

void CHomeFrame::OnTile(UINT nID)
{
	GetMainFrame()->PostMessage(WM_COMMAND, Tiles[nID - HOME_TILE].command);
}

void CHomeFrame::OnFilterChanged()
{
	FillList();
}

/** @brief Open a session or a recent comparison. The row is a copy, because the list can be read again meanwhile. */
void CHomeFrame::OpenRow(Row row)
{
	if (row.entry >= 0)
		theApp.LoadAndOpenProjectFile(row.key);
	else
		GetMainFrame()->OpenRecentCompare(row.key);
}

void CHomeFrame::OnListActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	const int nItem = reinterpret_cast<NMITEMACTIVATE*>(pNMHDR)->iItem;
	if (nItem >= 0)
		OpenRow(m_rows[m_list.GetItemData(nItem)]);
}

void CHomeFrame::OnGetEmptyMarkup(NMHDR* pNMHDR, LRESULT* pResult)
{
	auto* pMarkup = reinterpret_cast<NMLVEMPTYMARKUP*>(pNMHDR);
	pMarkup->dwFlags = EMF_CENTERED;
	_tcsncpy_s(pMarkup->szMarkup, _("No comparisons were found.").c_str(), _TRUNCATE);
	*pResult = TRUE;
}

void CHomeFrame::RenameEntry(const SessionStore::Entry& entry)
{
	String name = entry.name, error;
	if (!SessionStore::AskName(this, _("Rename"), _("Name. Use \\ to put it in a folder, for example Project\\Orders."), name))
		return;
	if (!SessionStore::Rename(entry, name, error))
		AfxMessageBox(error.c_str(), MB_ICONEXCLAMATION);
	ReadLists();
}

void CHomeFrame::DeleteEntry(const SessionStore::Entry& entry)
{
	if (entry.bLocked)
	{
		AfxMessageBox(_("This session is locked. Unlock it first.").c_str(), MB_ICONINFORMATION);
		return;
	}
	const String text = strutils::format_string1(_("Move \"%1\" to the recycle bin? The compared files are not changed."), entry.name);
	if (AfxMessageBox(text.c_str(), MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2) != IDYES)
		return;
	SessionStore::Delete(m_hWnd, entry);
	ReadLists();
}

void CHomeFrame::OnContextMenu(CWnd* pWnd, CPoint point)
{
	const int nItem = GetSelectedItem();
	if (pWnd != &m_list || nItem < 0)
		return;
	if (point.x == -1 && point.y == -1)
	{
		CRect rc;
		m_list.GetItemRect(nItem, &rc, LVIR_LABEL);
		m_list.ClientToScreen(&rc);
		point = CPoint(rc.left, rc.bottom);
	}
	enum { CmdOpen = 1, CmdPin, CmdLock, CmdRename, CmdDelete, CmdClearRecent };
	// Copies, because the list can be read again while the menu is open
	const Row row = m_rows[m_list.GetItemData(nItem)];
	const SessionStore::Entry entry = row.entry >= 0 ? m_entries[row.entry] : SessionStore::Entry{};
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, CmdOpen, _("&Open").c_str());
	if (row.entry >= 0)
	{
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (entry.bPinned ? MF_CHECKED : 0), CmdPin, _("&Pinned").c_str());
		menu.AppendMenu(MF_STRING | (entry.bLocked ? MF_CHECKED : 0), CmdLock, _("&Locked").c_str());
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, CmdRename, (_("&Rename...") + _T("\tF2")).c_str());
		menu.AppendMenu(MF_STRING, CmdDelete, (_("&Delete") + _T("\tDel")).c_str());
	}
	else
	{
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, CmdClearRecent, _("&Clear Recent List").c_str());
	}
	menu.SetDefaultItem(CmdOpen);
	const int nCommand = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, point.x, point.y, this);
	if (nCommand == CmdOpen)
	{
		OpenRow(row);
		return;
	}
	if (nCommand == CmdClearRecent)
	{
		if (AfxMessageBox(_("Clear the list of recent comparisons?").c_str(), MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2) == IDYES)
			MruHelper::ClearRecentCompares();
		ReadLists();
		return;
	}
	if (row.entry < 0 || nCommand == 0)
		return;
	switch (nCommand)
	{
	case CmdPin:
		SessionStore::SetPinned(entry.path, !entry.bPinned);
		break;
	case CmdLock:
		SessionStore::SetLocked(entry.path, !entry.bLocked);
		break;
	case CmdRename:
		RenameEntry(entry);
		return;
	case CmdDelete:
		DeleteEntry(entry);
		return;
	}
	ReadLists();
}

BOOL CHomeFrame::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN && m_list.m_hWnd != nullptr)
	{
		const HWND hFocus = ::GetFocus();
		const bool bControl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
		if (pMsg->wParam == VK_TAB && !bControl)
		{
			if (CWnd* pNext = GetNextDlgTabItem(GetFocus(), bShift))
				FocusControl(pNext);
			return TRUE;
		}
		if (pMsg->wParam == 'F' && bControl && !bShift)
		{
			FocusControl(&m_filter);
			m_filter.SetSel(0, -1);
			return TRUE;
		}
		if (hFocus == m_list.m_hWnd && GetSelectedItem() >= 0)
		{
			const Row row = m_rows[m_list.GetItemData(GetSelectedItem())];
			if (row.entry >= 0 && (pMsg->wParam == VK_F2 || pMsg->wParam == VK_DELETE))
			{
				const SessionStore::Entry entry = m_entries[row.entry];
				pMsg->wParam == VK_F2 ? RenameEntry(entry) : DeleteEntry(entry);
				return TRUE;
			}
		}
		if (hFocus == m_filter.m_hWnd)
		{
			UINT nMessage = 0;
			if (pMsg->wParam == VK_DOWN || pMsg->wParam == VK_RETURN)
			{
				if (m_list.GetItemCount() > 0)
				{
					FocusControl(&m_list);
					m_list.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
				}
				return TRUE;
			}
			if (bControl && !bShift)
			{
				switch (pMsg->wParam)
				{
				case 'A': m_filter.SetSel(0, -1); return TRUE;
				case 'C': case VK_INSERT: nMessage = WM_COPY; break;
				case 'X': nMessage = WM_CUT; break;
				case 'V': nMessage = WM_PASTE; break;
				case 'Z': nMessage = WM_UNDO; break;
				}
			}
			if (bShift && !bControl && pMsg->wParam == VK_INSERT)
				nMessage = WM_PASTE;
			if (bShift && !bControl && pMsg->wParam == VK_DELETE)
				nMessage = WM_CUT;
			if (nMessage != 0)
			{
				m_filter.SendMessage(nMessage);
				return TRUE;
			}
		}
		for (auto& tile : m_tiles)
		{
			if (hFocus != tile.m_hWnd)
				continue;
			if (pMsg->wParam == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000) == 0)
			{
				OnTile(tile.GetDlgCtrlID());
				return TRUE;
			}
			if (pMsg->wParam == VK_LEFT || pMsg->wParam == VK_RIGHT)
			{
				if (CWnd* pNext = GetNextDlgTabItem(&tile, pMsg->wParam == VK_LEFT))
					FocusControl(pNext);
				return TRUE;
			}
		}
	}
	return __super::PreTranslateMessage(pMsg);
}
