/**
 * @file  SessionListPopup.cpp
 *
 * @brief List under the Sessions button: new, saved and recent comparisons.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "SessionListPopup.h"
#include "SessionStore.h"
#include "MruHelper.h"
#include "Common/ShortenTitle.h"
#include "MainFrm.h"
#include "Merge.h"
#include "EazyIcons.h"
#include "utils/hqbitmap.h"
#include "OptionsMgr.h"
#include "OptionsDef.h"
#include "DarkModeLib.h"
#include "resource.h"
#include "cecolor.h"
#include <strsafe.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
constexpr UINT TREE_ID = 100;

/** @brief Days between the local dates of a time and now, -1 if the time is not known. */
int GetAgeInDays(long long time)
{
	if (time <= 0)
		return -1;
	auto toLocalDay = [](const FILETIME& ft) {
		FILETIME local{};
		FileTimeToLocalFileTime(&ft, &local);
		constexpr long long day = 24LL * 60 * 60 * 10000000;
		return ((static_cast<long long>(local.dwHighDateTime) << 32) | local.dwLowDateTime) / day;
	};
	FILETIME now{};
	GetSystemTimeAsFileTime(&now);
	const FILETIME then{ static_cast<DWORD>(time), static_cast<DWORD>(time >> 32) };
	return static_cast<int>((std::max)(0LL, toLocalDay(now) - toLocalDay(then)));
}

String GetAgeText(int days)
{
	if (days == 0)
		return _("Today");
	if (days == 1)
		return _("Yesterday");
	if (days > 1 && days < 7)
		return strutils::format_string1(_("%1 days ago"), strutils::to_str(days));
	return _("Older");
}

/** @brief Name of a recent comparison. If both sides have the same name, it is shown once. */
String GetRecentName(const String& title)
{
	const String name = strutils::trim_ws(title), separator = _T(" - ");
	const size_t half = name.length() > separator.length() ? (name.length() - separator.length()) / 2 : 0;
	if (half > 0 && 2 * half + separator.length() == name.length() && name.compare(half, separator.length(), separator) == 0 && name.compare(0, half, name, half + separator.length(), half) == 0)
		return name.substr(0, half);
	return name;
}
}

BEGIN_MESSAGE_MAP(CSessionListPopup, CWnd)
	ON_WM_ACTIVATE()
	ON_NOTIFY(NM_CLICK, TREE_ID, OnTreeClick)
	ON_NOTIFY(TVN_GETINFOTIP, TREE_ID, OnTreeInfoTip)
END_MESSAGE_MAP()

void CSessionListPopup::Show(CMainFrame* pMainFrame, const CRect& rcButton)
{
	auto* pPopup = new CSessionListPopup(pMainFrame);
	if (!pPopup->CreateAt(rcButton) && pPopup->m_hWnd == nullptr)
		delete pPopup;
}

bool CSessionListPopup::CreateAt(const CRect& rcButton)
{
	m_dpi = CClientDC(m_pMainFrame).GetDeviceCaps(LOGPIXELSX);
	// The window shows through as a thin edge around the list. The brushes live as long as the program.
	static std::map<COLORREF, HBRUSH> edgeBrushes;
	const COLORREF clrEdge = CEColor::GetIntermediateColor(GetSysColor(COLOR_BTNTEXT), GetSysColor(COLOR_3DFACE), 0.2f);
	HBRUSH& hEdgeBrush = edgeBrushes[clrEdge];
	if (hEdgeBrush == nullptr)
		hEdgeBrush = CreateSolidBrush(clrEdge);
	const tchar_t* wndClass = AfxRegisterWndClass(CS_DROPSHADOW, ::LoadCursor(nullptr, IDC_ARROW), hEdgeBrush);
	if (!CreateEx(WS_EX_TOOLWINDOW, wndClass, _("Sessions").c_str(), WS_POPUP | WS_CLIPCHILDREN, CRect(0, 0, 10, 10), m_pMainFrame, 0))
		return false;
	if (!m_tree.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_FULLROWSELECT | TVS_TRACKSELECT | TVS_INFOTIP | TVS_NOHSCROLL,
		CRect(0, 0, 10, 10), this, TREE_ID))
	{
		DestroyWindow();
		return false;
	}
	NONCLIENTMETRICS ncm{ sizeof ncm };
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
	m_font.CreateFontIndirect(&ncm.lfMessageFont);
	m_tree.SetFont(&m_font);
	const int size = Scale(16);
	LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(size), EazyIcons::Count, size, size, m_icons, nullptr);
	m_tree.SetImageList(&m_icons, TVSIL_NORMAL);
	m_tree.SetItemHeight(static_cast<SHORT>(Scale(20)));
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	SetWindowTheme(m_tree.m_hWnd, EazyIcons::g_bDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
	m_tree.SetBkColor(GetSysColor(COLOR_WINDOW));
	m_tree.SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	Fill();

	// As high as the items, but not too high and inside the screen. The other items can be scrolled to.
	MONITORINFO mi{ sizeof mi };
	GetMonitorInfo(MonitorFromRect(&rcButton, MONITOR_DEFAULTTONEAREST), &mi);
	int rows = 0;
	for (HTREEITEM h = m_tree.GetRootItem(); h != nullptr; h = m_tree.GetNextVisibleItem(h))
		++rows;
	const int width = Scale(460);
	const int itemHeight = m_tree.GetItemHeight();
	const int height = (std::min)({ rows * itemHeight + Scale(6), 20 * itemHeight + itemHeight / 2, static_cast<int>(mi.rcWork.bottom) - static_cast<int>(rcButton.bottom) - Scale(8) });
	const int x = (std::max)(static_cast<int>(mi.rcWork.left), (std::min)(static_cast<int>(rcButton.left), static_cast<int>(mi.rcWork.right) - width));
	SetWindowPos(&wndTop, x, rcButton.bottom, width, height, SWP_NOACTIVATE);
	CRect rc;
	GetClientRect(&rc);
	rc.DeflateRect(1, 1);
	m_tree.MoveWindow(&rc);
	m_tree.SelectItem(m_tree.GetChildItem(m_tree.GetRootItem()));
	m_tree.EnsureVisible(m_tree.GetRootItem());
	ShowWindow(SW_SHOW);
	m_tree.SetFocus();
	return true;
}

HTREEITEM CSessionListPopup::Add(HTREEITEM hParent, int icon, const String& text, const Item& item)
{
	const HTREEITEM hItem = m_tree.InsertItem(text.c_str(), icon, icon, hParent);
	m_tree.SetItemData(hItem, m_items.size());
	m_items.push_back(item);
	return hItem;
}

HTREEITEM CSessionListPopup::AddGroup(HTREEITEM hParent, int icon, const String& text)
{
	return Add(hParent, icon, text, {});
}

void CSessionListPopup::Fill()
{
	std::vector<HTREEITEM> groups;
	groups.push_back(AddGroup(TVI_ROOT, EazyIcons::New, _("New")));
	const struct { UINT command; int icon; String text; } newItems[] = {
		{ ID_FILE_NEW_FOLDER, EazyIcons::TypeFolder, _("Folder Compare") },
		{ ID_FILE_NEW3_FOLDER, EazyIcons::Merge, _("Folder Merge (3 sides)") },
		{ ID_EAZY_NEW_FOLDER_SYNC, EazyIcons::FolderSync, _("Folder Sync") },
		{ ID_FILE_NEW, EazyIcons::TypeText, _("Text Compare") },
		{ ID_FILE_NEW3, EazyIcons::Merge, _("Text Merge (3 sides)") },
		{ ID_FILE_NEW_HEX, EazyIcons::TypeHex, _("Hex Compare") },
		{ ID_FILE_NEW_IMAGE, EazyIcons::TypePicture, _("Picture Compare") },
		{ ID_FILE_NEW_TABLE, EazyIcons::TypeTable, _("Table Compare") },
		{ ID_FILE_NEW_WEBPAGE, EazyIcons::TypeWebpage, _("Webpage Compare") },
		{ ID_EAZY_COMPARE_REGISTRY, EazyIcons::TypeRegistry, _("Registry Compare") },
	};
	for (const auto& newItem : newItems)
	{
		Item item;
		item.command = newItem.command;
		Add(groups[0], newItem.icon, newItem.text, item);
	}

	for (const auto kind : { SessionStore::Kind::Session, SessionStore::Kind::Workspace })
	{
		const bool bWorkspace = kind == SessionStore::Kind::Workspace;
		HTREEITEM hGroup = nullptr;
		for (const auto& entry : SessionStore::List(kind))
		{
			if (hGroup == nullptr)
			{
				hGroup = AddGroup(TVI_ROOT, bWorkspace ? EazyIcons::Workspace : EazyIcons::Sessions, bWorkspace ? _("Workspaces") : _("Saved Sessions"));
				groups.push_back(hGroup);
			}
			Item item;
			item.session = entry.path;
			Add(hGroup, entry.bLocked ? EazyIcons::Lock : bWorkspace ? EazyIcons::Workspace : entry.bFolder ? EazyIcons::TypeFolder : EazyIcons::TypeText, entry.name, item);
		}
	}

	// Recent comparisons, newest first, under the day on which they were last opened
	HTREEITEM hRecent = nullptr, hAge = nullptr;
	String lastAge;
	for (const auto& recent : MruHelper::GetRecentCompares(GetOptionsMgr()->GetInt(OPT_MRU_MAX)))
	{
		if (hRecent == nullptr)
		{
			hRecent = AddGroup(TVI_ROOT, EazyIcons::Sessions, _("Recent"));
			groups.push_back(hRecent);
		}
		const String age = GetAgeText(GetAgeInDays(recent.time));
		if (hAge == nullptr || age != lastAge)
		{
			hAge = AddGroup(hRecent, EazyIcons::Sessions, age);
			groups.push_back(hAge);
			lastAge = age;
		}
		Item item;
		item.recent = recent.params;
		bool bFolder = false;
		item.location = MruHelper::GetLocation(recent.params, bFolder);
		Add(hAge, bFolder ? EazyIcons::TypeFolder : EazyIcons::TypeText, ShortenTitle(GetRecentName(recent.title).c_str(), 60).GetString(), item);
	}
	for (const HTREEITEM hGroup : groups)
		m_tree.Expand(hGroup, TVE_EXPAND);
}

void CSessionListPopup::Open(HTREEITEM hItem)
{
	if (hItem == nullptr || m_bClosing)
		return;
	const Item item = m_items[m_tree.GetItemData(hItem)];
	if (item.command == 0 && item.session.empty() && item.recent.empty())
	{
		m_tree.Expand(hItem, TVE_TOGGLE);
		return;
	}
	CMainFrame* pMainFrame = m_pMainFrame;
	m_bClosing = true;
	pMainFrame->SetActiveWindow();
	DestroyWindow(); // deletes this object
	if (item.command != 0)
		pMainFrame->PostMessage(WM_COMMAND, item.command);
	else if (!item.session.empty())
		theApp.LoadAndOpenProjectFile(item.session);
	else
		pMainFrame->OpenRecentCompare(item.recent);
}

BOOL CSessionListPopup::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE)
	{
		PostMessage(WM_CLOSE);
		return TRUE;
	}
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN)
	{
		Open(m_tree.GetSelectedItem());
		return TRUE;
	}
	// The shortcuts of the main window must not run here
	return pMsg->message == WM_KEYDOWN ? CWnd::PreTranslateInput(pMsg) : FALSE;
}

void CSessionListPopup::OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized)
{
	CWnd::OnActivate(nState, pWndOther, bMinimized);
	if (nState == WA_INACTIVE && !m_bClosing)
	{
		m_bClosing = true;
		PostMessage(WM_CLOSE);
	}
}

void CSessionListPopup::OnTreeClick(NMHDR*, LRESULT* pResult)
{
	*pResult = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_tree.ScreenToClient(&pt);
	UINT flags = 0;
	const HTREEITEM hItem = m_tree.HitTest(pt, &flags);
	if (hItem != nullptr && (flags & TVHT_ONITEMBUTTON) == 0)
	{
		*pResult = 1;
		Open(hItem);
	}
}

void CSessionListPopup::OnTreeInfoTip(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	auto* pTip = reinterpret_cast<NMTVGETINFOTIP*>(pNMHDR);
	const Item& item = m_items[m_tree.GetItemData(pTip->hItem)];
	const String& text = !item.session.empty() ? item.session : item.location;
	if (!text.empty())
		StringCchCopy(pTip->pszText, pTip->cchTextMax, text.c_str());
}
