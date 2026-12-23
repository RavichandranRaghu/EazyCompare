/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /**
 * @file  ShortcutKeys.cpp
 *
 * @brief Shortcut sets and their names in menus.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "ShortcutKeys.h"
#include "BCMenu.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "UniFile.h"
#include "resource.h"
#include <map>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{

std::map<UINT, String> s_current; /**< Texts of the chosen set */
std::map<UINT, String> s_other;   /**< Texts of the set that is not used */
bool s_loaded = false;

String GetKeyText(const ACCEL& accel)
{
	String text;
	if (accel.fVirt & FCONTROL)
		text += _T("Ctrl+");
	if (accel.fVirt & FALT)
		text += _T("Alt+");
	if (accel.fVirt & FSHIFT)
		text += _T("Shift+");
	const WORD key = accel.key;
	if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z'))
		return text + static_cast<tchar_t>(key);
	if (key >= VK_F1 && key <= VK_F24)
		return text + strutils::format(_T("F%d"), key - VK_F1 + 1);
	static const std::map<WORD, const tchar_t*> names = {
		{ VK_LEFT, _T("Left") }, { VK_RIGHT, _T("Right") }, { VK_UP, _T("Up") }, { VK_DOWN, _T("Down") },
		{ VK_HOME, _T("Home") }, { VK_END, _T("End") }, { VK_PRIOR, _T("Page Up") }, { VK_NEXT, _T("Page Down") },
		{ VK_DELETE, _T("Del") }, { VK_INSERT, _T("Ins") }, { VK_RETURN, _T("Enter") }, { VK_BACK, _T("Backspace") },
		{ VK_OEM_COMMA, _T(",") }, { VK_OEM_PLUS, _T("+") }, { VK_ADD, _T("+") }, { VK_OEM_MINUS, _T("-") },
		{ VK_SUBTRACT, _T("-") }, { VK_MULTIPLY, _T("*") },
	};
	const auto it = names.find(key);
	return it != names.end() ? text + it->second : String();
}

void ReadTable(UINT nID, std::map<UINT, String>& texts)
{
	texts.clear();
	const HACCEL hAccel = LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(nID));
	const int nCount = CopyAcceleratorTable(hAccel, nullptr, 0);
	std::vector<ACCEL> accels(nCount);
	CopyAcceleratorTable(hAccel, accels.data(), nCount);
	for (const ACCEL& accel : accels)
		texts.emplace(accel.cmd, GetKeyText(accel)); // the first shortcut of a command is shown
}

bool IsClassic()
{
	return GetOptionsMgr()->GetBool(OPT_CLASSIC_SHORTCUTS);
}

void Load()
{
	if (s_loaded)
		return;
	ReadTable(IsClassic() ? IDR_ACCEL_CLASSIC : IDR_MAINFRAME, s_current);
	ReadTable(IsClassic() ? IDR_MAINFRAME : IDR_ACCEL_CLASSIC, s_other);
	s_loaded = true;
}

String GetItemText(HMENU hMenu, int nItem)
{
	tchar_t text[256]{};
	::GetMenuString(hMenu, nItem, text, static_cast<int>(std::size(text)), MF_BYPOSITION);
	return text;
}

String EscapeHTML(String text)
{
	strutils::replace(text, _T("&"), _T("&amp;"));
	strutils::replace(text, _T("<"), _T("&lt;"));
	strutils::replace(text, _T(">"), _T("&gt;"));
	return text;
}

void AppendRows(HMENU hMenu, const String& parent, String& html)
{
	const int nCount = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < nCount; ++i)
	{
		String text = GetItemText(hMenu, i);
		const size_t tab = text.find('\t');
		const String name = strutils::strip_hot_key(text.substr(0, tab));
		if (HMENU hSubMenu = ::GetSubMenu(hMenu, i))
			AppendRows(hSubMenu, parent.empty() ? name : parent + _T(" > ") + name, html);
		else if (tab != String::npos && tab + 1 < text.length())
			html += _T("<tr><td>") + EscapeHTML(parent) + _T("</td><td>") + EscapeHTML(name) + _T("</td><td><kbd>") +
				EscapeHTML(text.substr(tab + 1)) + _T("</kbd></td></tr>\n");
	}
}

}

namespace ShortcutKeys
{

HACCEL LoadCurrent()
{
	return LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IsClassic() ? IDR_ACCEL_CLASSIC : IDR_MAINFRAME));
}

void Reset()
{
	s_loaded = false;
}

String GetText(UINT nID)
{
	Load();
	const auto it = s_current.find(nID);
	return it != s_current.end() ? it->second : String();
}

void UpdateMenu(HMENU hMenu, bool bFolders /*= false*/)
{
	Load();
	BCMenu* pBCMenu = dynamic_cast<BCMenu*>(CMenu::FromHandle(hMenu));
	const int nCount = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < nCount; ++i)
	{
		if (HMENU hSubMenu = ::GetSubMenu(hMenu, i))
		{
			UpdateMenu(hSubMenu, bFolders);
			continue;
		}
		const UINT nID = ::GetMenuItemID(hMenu, i);
		const String shortcut = bFolders && nID == ID_REFRESH ? String(_T("F5")) :
			bFolders && nID == ID_RESCAN ? String(_T("Ctrl+F5")) : GetText(nID);
		if (nID == 0 || (shortcut.empty() && s_other.find(nID) == s_other.end()))
			continue;
		const String text = GetItemText(hMenu, i);
		if (text.empty())
			continue;
		String newText = text.substr(0, text.find('\t'));
		if (!shortcut.empty())
			newText += _T("\t") + shortcut;
		if (newText == text)
			continue;
		if (pBCMenu != nullptr)
		{
			pBCMenu->SetMenuText(i, newText.c_str(), MF_BYPOSITION);
		}
		else
		{
			MENUITEMINFO mii{ sizeof mii, MIIM_STRING };
			mii.dwTypeData = const_cast<tchar_t*>(newText.c_str());
			::SetMenuItemInfo(hMenu, i, TRUE, &mii);
		}
	}
}

bool WriteList(HMENU hMenu, const String& path)
{
	String rows;
	AppendRows(hMenu, _T(""), rows);
	const String title = _("Eazy Compare Shortcuts");
	UniStdioFile file;
	if (!file.OpenCreateUtf8(path))
		return false;
	file.WriteString(_T("<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>") + EscapeHTML(title) +
		_T("</title><style>body{font:10pt 'Segoe UI',sans-serif;margin:24px;color:#111}h1{font-size:16pt;font-weight:600}")
		_T("table{border-collapse:collapse}td,th{padding:4px 16px 4px 8px;border-bottom:1px solid #ddd;text-align:left}")
		_T("kbd{background:#f0f0f0;border:1px solid #c0c0c0;border-radius:3px;padding:1px 6px;font:9pt Consolas,monospace}</style></head><body><h1>") +
		EscapeHTML(title) + _T("</h1><table><tr><th>") + EscapeHTML(_("Menu")) + _T("</th><th>") + EscapeHTML(_("Command")) +
		_T("</th><th>") + EscapeHTML(_("Shortcut")) + _T("</th></tr>\n") + rows + _T("</table></body></html>\n"));
	file.Close();
	return true;
}

}
