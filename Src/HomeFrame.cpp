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
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "cecolor.h"
#include "paths.h"
#include "utils/hqbitmap.h"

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
	{ ID_EAZY_NEW_FOLDER_SYNC, EazyIcons::Swap },
	{ ID_FILE_NEW3, EazyIcons::Merge },
	{ ID_FILE_NEW_TABLE, EazyIcons::TypeTable },
	{ ID_FILE_NEW_HEX, EazyIcons::TypeHex },
	{ ID_FILE_NEW_IMAGE, EazyIcons::TypePicture },
	{ ID_FILE_NEW_WEBPAGE, EazyIcons::TypeWebpage },
	{ ID_FILE_OPEN, EazyIcons::Open },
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
	ON_CONTROL_RANGE(BN_CLICKED, HOME_TILE, HOME_TILE + 8, OnTile)
	ON_EN_CHANGE(HOME_FILTER, OnFilterChanged)
	ON_NOTIFY(LVN_ITEMACTIVATE, HOME_LIST, OnListActivate)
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
		if (!m_tiles[i].Create(GetTileText(i).c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, rc, this, HOME_TILE + i))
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
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	SetWindowTheme(m_list.m_hWnd, EazyIcons::g_bDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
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
	m_list.SetRedraw(FALSE);
	m_list.DeleteAllItems();
	m_list.RemoveAllGroups();
	m_rows.clear();
	m_list.EnableGroupView(TRUE);
	enum { GroupPinned, GroupSessions, GroupWorkspaces, GroupRecent, GroupCount };
	const String titles[GroupCount] = { _("Pinned"), _("Saved Sessions"), _("Workspaces"), _("Recent") };
	bool used[GroupCount]{};
	auto add = [&](int nGroup, int icon, const String& name, const String& location, const String& time, Row row) {
		if (!used[nGroup])
		{
			used[nGroup] = true;
			LVGROUP group{ sizeof group, LVGF_HEADER | LVGF_GROUPID | LVGF_STATE };
			group.pszHeader = const_cast<LPWSTR>(titles[nGroup].c_str());
			group.iGroupId = nGroup;
			group.state = group.stateMask = LVGS_COLLAPSIBLE;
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
				entry.name, entry.location, FormatTime(entry.time), Row{ i, -1 });
		}
	}
	for (int i = 0; i < static_cast<int>(m_recent.size()); ++i)
	{
		if (matches(m_recent[i].title, m_recent[i].params))
		{
			// Show the paths without the quotes of the command line
			String location = m_recent[i].params;
			strutils::replace(location, _T("\" \""), _T("  |  "));
			strutils::replace(location, _T("\""), _T(""));
			const String name = strutils::trim_ws(m_recent[i].title);
			const bool bFolder = name.find('.') == String::npos;
			add(GroupRecent, bFolder ? EazyIcons::TypeFolder : EazyIcons::TypeText, m_recent[i].title, location, _T(""), Row{ -1, i });
		}
	}
	m_list.SetRedraw(TRUE);
	m_list.Invalidate();
}

void CHomeFrame::Layout()
{
	if (m_list.m_hWnd == nullptr)
		return;
	CRect rc;
	GetClientRect(&rc);
	const int margin = Scale(24), gap = Scale(8);
	const int tileWidth = Scale(132), tileHeight = Scale(78);
	const int width = (std::max)(static_cast<int>(rc.Width()) - 2 * margin, tileWidth);
	const int columns = std::clamp((width + gap) / (tileWidth + gap), 1, static_cast<int>(std::size(m_tiles)));
	const int top = Scale(48);
	for (int i = 0; i < static_cast<int>(std::size(m_tiles)); ++i)
		m_tiles[i].MoveWindow(margin + (i % columns) * (tileWidth + gap), top + (i / columns) * (tileHeight + gap), tileWidth, tileHeight);
	const int rows = (static_cast<int>(std::size(m_tiles)) + columns - 1) / columns;
	m_yListTitle = top + rows * (tileHeight + gap) + Scale(12);
	const int filterWidth = (std::min)(Scale(260), width / 2);
	m_filter.MoveWindow(margin + width - filterWidth, m_yListTitle, filterWidth, Scale(24));
	const int yList = m_yListTitle + Scale(34);
	m_list.MoveWindow(margin, yList, width, (std::max)(static_cast<int>(rc.bottom) - yList - Scale(16), Scale(60)));
	m_list.SetColumnWidth(0, (std::max)(width / 4, Scale(160)));
	m_list.SetColumnWidth(2, Scale(140));
	m_list.SetColumnWidth(1, (std::max)(width - m_list.GetColumnWidth(0) - Scale(140) - GetSystemMetrics(SM_CXVSCROLL) - Scale(4), Scale(120)));
	Invalidate();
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
	dc.TextOut(Scale(24), Scale(14), titleNew.c_str(), static_cast<int>(titleNew.length()));
	dc.TextOut(Scale(24), m_yListTitle, titleOpen.c_str(), static_cast<int>(titleOpen.length()));
	dc.SelectObject(pOldFont);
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
	const COLORREF clrFrame = bFocus ? clrHighlight : CEColor::GetIntermediateColor(GetSysColor(COLOR_WINDOWTEXT), clrWindow, 0.2f);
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
	if (m_list.m_hWnd != nullptr)
		m_tiles[0].SetFocus();
}

void CHomeFrame::OnTile(UINT nID)
{
	GetMainFrame()->PostMessage(WM_COMMAND, Tiles[nID - HOME_TILE].command);
}

void CHomeFrame::OnFilterChanged()
{
	FillList();
}

void CHomeFrame::OpenRow(int nItem)
{
	if (nItem < 0)
		return;
	const Row row = m_rows[m_list.GetItemData(nItem)];
	if (row.entry >= 0)
	{
		const String path = m_entries[row.entry].path;
		theApp.LoadAndOpenProjectFile(path);
	}
	else
	{
		const String params = m_recent[row.recent].params;
		GetMainFrame()->OpenRecentCompare(params);
	}
}

void CHomeFrame::OnListActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	OpenRow(reinterpret_cast<NMITEMACTIVATE*>(pNMHDR)->iItem);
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
	const Row row = m_rows[m_list.GetItemData(nItem)];
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, CmdOpen, _("&Open").c_str());
	if (row.entry >= 0)
	{
		const auto& entry = m_entries[row.entry];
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
		OpenRow(nItem);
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
	const SessionStore::Entry entry = m_entries[row.entry];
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
				pNext->SetFocus();
			return TRUE;
		}
		if (pMsg->wParam == 'F' && bControl && !bShift)
		{
			m_filter.SetFocus();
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
					m_list.SetFocus();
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
					pNext->SetFocus();
				return TRUE;
			}
		}
	}
	return __super::PreTranslateMessage(pMsg);
}
