/**
 * @file  RulesPage.cpp
 *
 * @brief Page of the Compare Rules window that says which differences matter.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "RulesPage.h"
#include "I18nGUI.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CRulesPage, CTrPropertyPage)
	ON_BN_CLICKED(IDC_RULE_DEFAULTS, OnDefaults)
END_MESSAGE_MAP()

CRulesPage::CRulesPage(const DIFFOPTIONS& options, bool bMovedBlocks, bool bAlignSimilar, bool bCodepage, bool bOwn, bool bCanBeOwn)
	: CTrPropertyPage(IDD)
	, m_options(options)
	, m_bMovedBlocks(bMovedBlocks)
	, m_bAlignSimilar(bAlignSimilar)
	, m_bCodepage(bCodepage)
	, m_bOwn(bOwn)
	, m_bCanBeOwn(bCanBeOwn)
	, m_nScope(bOwn ? 1 : 0)
{
	// The title of the tab
	m_strCaption = I18n::LoadDialogCaption(m_lpszTemplateName).c_str();
	m_psp.pszTitle = m_strCaption;
	m_psp.dwFlags |= PSP_USETITLE;
}

BOOL CRulesPage::OnInitDialog()
{
	SetDlgItemComboBoxList(IDC_RULE_WHITESPACE,
		{ _("All spaces matter"), _("The number of spaces does not matter"), _("Spaces do not matter") });
	SetDlgItemComboBoxList(IDC_RULE_ALGORITHM,
		{ _("default"), _("minimal"), _("patience"), _("histogram"), _("none") });
	SetDlgItemComboBoxList(IDC_RULE_SCOPE, { _("Use for all comparisons"), _("Use for this comparison only") });
	CTrPropertyPage::OnInitDialog();
	GetDlgItem(IDC_RULE_SCOPE)->EnableWindow(m_bCanBeOwn);
	return TRUE;
}

void CRulesPage::DoDataExchange(CDataExchange* pDX)
{
	CTrPropertyPage::DoDataExchange(pDX);
	// A check mark means that the difference matters
	auto matters = [pDX](int nID, bool& bIgnore) {
		int nCheck = bIgnore ? BST_UNCHECKED : BST_CHECKED;
		::DDX_Check(pDX, nID, nCheck);
		if (pDX->m_bSaveAndValidate)
			bIgnore = nCheck == BST_UNCHECKED;
	};
	::DDX_CBIndex(pDX, IDC_RULE_WHITESPACE, m_options.nIgnoreWhitespace);
	matters(IDC_RULE_CASE, m_options.bIgnoreCase);
	matters(IDC_RULE_COMMENTS, m_options.bFilterCommentsLines);
	matters(IDC_RULE_NUMBERS, m_options.bIgnoreNumbers);
	matters(IDC_RULE_BLANKLINES, m_options.bIgnoreBlankLines);
	matters(IDC_RULE_EOL, m_options.bIgnoreEol);
	matters(IDC_RULE_LASTEOL, m_options.bIgnoreMissingTrailingEol);
	matters(IDC_RULE_LINEBREAKS, m_options.bIgnoreLineBreaks);
	bool bCodepage = m_bCodepage != FALSE;
	matters(IDC_RULE_CODEPAGE, bCodepage);
	m_bCodepage = bCodepage;
	::DDX_CBIndex(pDX, IDC_RULE_ALGORITHM, m_options.nDiffAlgorithm);
	::DDX_Check(pDX, IDC_RULE_MOVED, m_bMovedBlocks);
	::DDX_Check(pDX, IDC_RULE_SIMILAR, m_bAlignSimilar);
	int nHeuristic = m_options.bIndentHeuristic ? BST_CHECKED : BST_UNCHECKED;
	::DDX_Check(pDX, IDC_RULE_INDENT, nHeuristic);
	m_options.bIndentHeuristic = nHeuristic == BST_CHECKED;
	::DDX_CBIndex(pDX, IDC_RULE_SCOPE, m_nScope);
	m_bOwn = m_nScope == 1;
}

void CRulesPage::OnDefaults()
{
	UpdateData(TRUE); // keeps the chosen scope
	const bool bHideMinor = m_options.bCompletelyBlankOutIgnoredChanges;
	m_options = DIFFOPTIONS{};
	m_options.bIndentHeuristic = true;
	m_options.bCompletelyBlankOutIgnoredChanges = bHideMinor;
	m_bMovedBlocks = FALSE;
	m_bAlignSimilar = FALSE;
	m_bCodepage = FALSE;
	UpdateData(FALSE);
}
