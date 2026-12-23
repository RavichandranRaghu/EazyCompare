/**
 * @file  CommandSearchDlg.cpp
 *
 * @brief Find and run a menu command by its name.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "CommandSearchDlg.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CCommandSearchDlg, CTrDialog)
	ON_EN_CHANGE(IDC_COMMAND_TEXT, OnTextChanged)
	ON_LBN_DBLCLK(IDC_COMMAND_LIST, OnOK)
END_MESSAGE_MAP()

CCommandSearchDlg::CCommandSearchDlg(HMENU hMenu, CWnd* pParent)
	: CTrDialog(IDD_EAZY_COMMANDS, pParent)
{
	Collect(hMenu, _T(""));
}

void CCommandSearchDlg::Collect(HMENU hMenu, const String& parent)
{
	const int nCount = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < nCount; ++i)
	{
		tchar_t buffer[256]{};
		::GetMenuString(hMenu, i, buffer, static_cast<int>(std::size(buffer)), MF_BYPOSITION);
		const String full = buffer;
		const size_t tab = full.find('\t');
		const String name = strutils::strip_hot_key(full.substr(0, tab));
		const UINT nID = ::GetMenuItemID(hMenu, i);
		if (HMENU hSubMenu = ::GetSubMenu(hMenu, i))
		{
			Collect(hSubMenu, parent.empty() ? name : parent + _T(" > ") + name);
		}
		else if (nID != 0 && nID != static_cast<UINT>(-1) && !name.empty() && nID != ID_EAZY_COMMAND_SEARCH)
		{
			const String text = name + _T("   (") + parent + _T(")") + (tab != String::npos && tab + 1 < full.length() ? _T("   ") + full.substr(tab + 1) : _T(""));
			m_commands.push_back({ nID, text, strutils::makelower(name + _T(" ") + parent) });
		}
	}
}

BOOL CCommandSearchDlg::OnInitDialog()
{
	CTrDialog::OnInitDialog();
	Fill();
	CenterWindow();
	GetDlgItem(IDC_COMMAND_TEXT)->SetFocus();
	return FALSE;
}

void CCommandSearchDlg::Fill()
{
	String text;
	GetDlgItemText(IDC_COMMAND_TEXT, text);
	const String search = strutils::makelower(text);
	const auto words = strutils::split(search, ' ');
	CListBox* pList = static_cast<CListBox*>(GetDlgItem(IDC_COMMAND_LIST));
	pList->SetRedraw(FALSE);
	pList->ResetContent();
	for (const auto& command : m_commands)
	{
		if (std::all_of(words.begin(), words.end(), [&](const auto& word) { return command.search.find(String(word.data(), word.length())) != String::npos; }))
			pList->SetItemData(pList->AddString(command.text.c_str()), command.id);
	}
	pList->SetCurSel(0);
	pList->SetRedraw(TRUE);
	pList->Invalidate();
}

void CCommandSearchDlg::OnTextChanged()
{
	Fill();
}

void CCommandSearchDlg::OnOK()
{
	CListBox* pList = static_cast<CListBox*>(GetDlgItem(IDC_COMMAND_LIST));
	if (pList->GetCurSel() == LB_ERR)
		return;
	m_nCommand = static_cast<UINT>(pList->GetItemData(pList->GetCurSel()));
	CTrDialog::OnOK();
}

BOOL CCommandSearchDlg::PreTranslateMessage(MSG* pMsg)
{
	// The arrow keys move in the list while the text is typed
	if (pMsg->message == WM_KEYDOWN && (pMsg->wParam == VK_DOWN || pMsg->wParam == VK_UP || pMsg->wParam == VK_NEXT || pMsg->wParam == VK_PRIOR) &&
		pMsg->hwnd == GetDlgItem(IDC_COMMAND_TEXT)->m_hWnd)
	{
		GetDlgItem(IDC_COMMAND_LIST)->SendMessage(WM_KEYDOWN, pMsg->wParam, pMsg->lParam);
		return TRUE;
	}
	return CTrDialog::PreTranslateMessage(pMsg);
}
