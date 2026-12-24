/**
 * @file  TextFormatsDlg.cpp
 *
 * @brief Text Formats window.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "TextFormatsDlg.h"
#include "FileOrFolderSelect.h"
#include "TextDefinition.h"
#include "charsets.h"
#include "ExConverter.h"
#include "unicoder.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CTextFormatsDlg, CTrDialog)
	ON_LBN_SELCHANGE(IDC_FORMAT_LIST, OnSelectFormat)
	ON_BN_CLICKED(IDC_FORMAT_APPLY, OnApply)
	ON_BN_CLICKED(IDC_FORMAT_DEFAULTS, OnDefaults)
	ON_BN_CLICKED(IDC_FORMAT_IMPORT, OnImport)
	ON_BN_CLICKED(IDC_FORMAT_EXPORT, OnExport)
	ON_BN_CLICKED(IDC_FORMAT_CONVERTERS, OnConverters)
END_MESSAGE_MAP()

static const UINT WordControls[TextFormats::WordKindCount] = { IDC_FORMAT_KEYWORDS, IDC_FORMAT_NAMES, IDC_FORMAT_DIRECTIVES };

CTextFormatsDlg::CTextFormatsDlg(int nFormat, std::function<void()> onApply, CWnd* pParent)
	: CTrDialog(IDD_EAZY_FORMATS, pParent), m_nFormat(nFormat), m_onApply(onApply)
{
}

BOOL CTextFormatsDlg::OnInitDialog()
{
	SetDlgItemComboBoxList(IDC_FORMAT_TABTYPE, { _("Use the general option"), _("Insert tabs"), _("Insert spaces") });
	CTrDialog::OnInitDialog();
	CComboBox* pCodepages = static_cast<CComboBox*>(GetDlgItem(IDC_FORMAT_CODEPAGE));
	pCodepages->SetItemData(pCodepages->AddString(_("Detect").c_str()), 0);
	pCodepages->SetItemData(pCodepages->AddString(_T("65001 - UTF-8")), ucr::CP_UTF_8);
	if (IExconverter* pexconv = Exconverter::getInstance())
	{
		std::vector<CodePageInfo> codepages = pexconv->enumCodePages();
		std::sort(codepages.begin(), codepages.end(), [](const CodePageInfo& a, const CodePageInfo& b) { return a.codepage < b.codepage; });
		for (const auto& info : codepages)
		{
			// UTF-16 is always detected
			if (info.codepage == 0 || info.codepage == ucr::CP_UTF_8 || info.codepage == 1200 || info.codepage == 1201 || GetEncodingNameFromCodePage(info.codepage) == nullptr)
				continue;
			pCodepages->SetItemData(pCodepages->AddString(strutils::format(_T("%05d - %s"), info.codepage, info.desc).c_str()), info.codepage);
		}
	}
	CListBox* pList = static_cast<CListBox*>(GetDlgItem(IDC_FORMAT_LIST));
	int nSelected = -1;
	for (int i = LangServices::LanguageId::SRC_ABAP; i < LangServices::LanguageId::SRC_MAX_ENTRY; ++i)
	{
		const auto* def = LangServices::GetTextType(i);
		if (def == nullptr)
			continue;
		String name = I18n::LoadString(ID_COLORSCHEME_FIRST + i);
		strutils::replace(name, _T("&"), _T(""));
		const int nItem = pList->AddString(name.empty() ? def->name : name.c_str());
		pList->SetItemData(nItem, i);
	}
	for (int nItem = 0; nItem < pList->GetCount(); ++nItem)
		if (static_cast<int>(pList->GetItemData(nItem)) == m_nFormat)
			nSelected = nItem;
	pList->SetCurSel((std::max)(nSelected, 0));
	m_nFormat = static_cast<int>(pList->GetItemData((std::max)(nSelected, 0)));
	ShowFormat();
	CenterWindow();
	return TRUE;
}

void CTextFormatsDlg::ShowFormat()
{
	auto it = m_settings.find(m_nFormat);
	if (it == m_settings.end())
		it = m_settings.emplace(m_nFormat, TextFormats::Load(*LangServices::GetTextType(m_nFormat))).first;
	const auto& settings = it->second;
	SetDlgItemText(IDC_FORMAT_MASKS, settings.masks);
	SetDlgItemText(IDC_FORMAT_TABSIZE, settings.nTabSize > 0 ? strutils::to_str(settings.nTabSize) : _T(""));
	static_cast<CComboBox*>(GetDlgItem(IDC_FORMAT_TABTYPE))->SetCurSel(settings.nTabType + 1);
	CComboBox* pCodepages = static_cast<CComboBox*>(GetDlgItem(IDC_FORMAT_CODEPAGE));
	pCodepages->SetCurSel(0);
	for (int i = 0; i < pCodepages->GetCount(); ++i)
		if (static_cast<int>(pCodepages->GetItemData(i)) == settings.nCodepage)
			pCodepages->SetCurSel(i);
	CheckDlgButton(IDC_FORMAT_TRIM, settings.bTrimOnSave);
	CheckDlgButton(IDC_FORMAT_LEADINGTABS, settings.bLeadingTabsOnSave);
	for (int i = 0; i < TextFormats::WordKindCount; ++i)
		SetDlgItemText(WordControls[i], settings.words[i]);
}

void CTextFormatsDlg::ReadControls()
{
	auto& settings = m_settings[m_nFormat];
	String tabSize;
	GetDlgItemText(IDC_FORMAT_MASKS, settings.masks);
	// Both "*.java" and "java" can be typed
	strutils::replace(settings.masks, _T("*."), _T(""));
	// The parser needs one semicolon between the types
	String masks;
	for (const tchar_t ch : settings.masks)
	{
		const bool bSeparator = ch == ' ' || ch == ',' || ch == ';';
		if (!bSeparator)
			masks += ch;
		else if (!masks.empty() && masks.back() != ';')
			masks += ';';
	}
	if (!masks.empty() && masks.back() == ';')
		masks.pop_back();
	settings.masks = masks;
	GetDlgItemText(IDC_FORMAT_TABSIZE, tabSize);
	settings.nTabSize = std::clamp(_ttoi(tabSize.c_str()), 0, 64);
	settings.nTabType = static_cast<CComboBox*>(GetDlgItem(IDC_FORMAT_TABTYPE))->GetCurSel() - 1;
	const CComboBox* pCodepages = static_cast<CComboBox*>(GetDlgItem(IDC_FORMAT_CODEPAGE));
	settings.nCodepage = pCodepages->GetCurSel() < 0 ? 0 : static_cast<int>(pCodepages->GetItemData(pCodepages->GetCurSel()));
	settings.bTrimOnSave = IsDlgButtonChecked(IDC_FORMAT_TRIM) == BST_CHECKED;
	settings.bLeadingTabsOnSave = IsDlgButtonChecked(IDC_FORMAT_LEADINGTABS) == BST_CHECKED;
	for (int i = 0; i < TextFormats::WordKindCount; ++i)
	{
		GetDlgItemText(WordControls[i], settings.words[i]);
		for (auto& ch : settings.words[i])
			if (ch == '\r' || ch == '\n' || ch == '\t')
				ch = ' ';
	}
}

void CTextFormatsDlg::OnSelectFormat()
{
	ReadControls();
	CListBox* pList = static_cast<CListBox*>(GetDlgItem(IDC_FORMAT_LIST));
	m_nFormat = static_cast<int>(pList->GetItemData(pList->GetCurSel()));
	ShowFormat();
}

bool CTextFormatsDlg::SaveAll()
{
	bool bChanged = false;
	for (const auto& [nFormat, settings] : m_settings)
	{
		const auto& def = *LangServices::GetTextType(nFormat);
		if (settings == TextFormats::Load(def))
			continue;
		TextFormats::Save(def, settings);
		bChanged = true;
	}
	return bChanged;
}

void CTextFormatsDlg::OnApply()
{
	ReadControls();
	if (SaveAll() && m_onApply)
		m_onApply();
	ShowFormat();
}

void CTextFormatsDlg::OnOK()
{
	OnApply();
	CTrDialog::OnOK();
}

void CTextFormatsDlg::OnDefaults()
{
	m_settings[m_nFormat] = TextFormats::LoadDefault(*LangServices::GetTextType(m_nFormat));
	ShowFormat();
}

void CTextFormatsDlg::OnExport()
{
	String path = _T("EazyFormats.ini");
	if (!SelectFile(m_hWnd, path, false, path.c_str(), _("Export Formats"), _("Format Files (*.ini)|*.ini||"), _T(".ini")))
		return;
	OnApply();
	const int nCount = TextFormats::Export(path);
	AfxMessageBox(nCount < 0 ? _("The file cannot be written.").c_str() :
		strutils::format_string1(_("Formats exported: %1"), strutils::to_str(nCount)).c_str(), nCount < 0 ? MB_ICONEXCLAMATION : MB_ICONINFORMATION);
}

void CTextFormatsDlg::OnImport()
{
	String path;
	if (!SelectFile(m_hWnd, path, true, nullptr, _("Import Formats"), _("Format Files (*.ini)|*.ini||"), _T(".ini")))
		return;
	OnApply(); // changes in this window to other formats are kept
	const int nCount = TextFormats::Import(path);
	m_settings.clear();
	ShowFormat();
	if (nCount > 0 && m_onApply)
		m_onApply();
	AfxMessageBox(strutils::format_string1(_("Formats imported: %1"), strutils::to_str(nCount)).c_str(), MB_ICONINFORMATION);
}

void CTextFormatsDlg::OnConverters()
{
	AfxGetMainWnd()->SendMessage(WM_COMMAND, ID_PLUGINS_LIST);
}
