/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ /**
 * @file FiltersPropertySheet.cpp
 * @brief Implementation file for CFiltersPropertySheet
 */
#include <stdafx.h>
#include "FiltersPropertySheet.h"
#include "FileFiltersDlg.h"
#include "LineFiltersDlg.h"
#include "SubstitutionFiltersList.h"
#include "SubstitutionFiltersDlg.h"
#include "EazyIcons.h"
#include "utils/hqbitmap.h"

constexpr UINT_PTR IDT_LOADPOSITION = 1;

/////////////////////////////////////////////////////////////////////////////
// CFiltersPropertySheet dialog

IMPLEMENT_DYNAMIC(CFiltersPropertySheet, CPropertySheet)

CFiltersPropertySheet::CFiltersPropertySheet() : CPropertySheet()
{
	EnableDynamicLayout();
}

CFiltersPropertySheet::CFiltersPropertySheet(UINT nIDCaption, CWnd* pParentWnd, UINT iSelectPage) : CPropertySheet(nIDCaption, pParentWnd, iSelectPage)
{
	EnableDynamicLayout();
}

CFiltersPropertySheet::CFiltersPropertySheet(LPCTSTR pszCaption, CWnd* pParentWnd, UINT iSelectPage) : CPropertySheet(pszCaption, pParentWnd, iSelectPage)
{
	EnableDynamicLayout();
}

BEGIN_MESSAGE_MAP(CFiltersPropertySheet, CPropertySheet)
	//{{AFX_MSG_MAP(CFiltersPropertySheet)
	ON_WM_TIMER()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CFiltersPropertySheet::OnInitDialog()
{
	BOOL bResult = CPropertySheet::OnInitDialog();
	I18n::TranslateDialog(m_hWnd);

	// Icons of the tabs. Windows itself would reduce them to a few colors.
	CTabCtrl* pTabs = GetTabControl();
	const int size = GetSystemMetrics(SM_CXSMICON);
	if (pTabs != nullptr && LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(size), EazyIcons::Count, size, size, m_icons, nullptr))
	{
		pTabs->SetImageList(&m_icons);
		for (int i = 0; i < GetPageCount(); ++i)
		{
			CPropertyPage* pPage = GetPage(i);
			TCITEM item{ TCIF_IMAGE };
			item.iImage = dynamic_cast<FileFiltersDlg*>(pPage) != nullptr ? EazyIcons::FileFilter : dynamic_cast<LineFiltersDlg*>(pPage) != nullptr ? EazyIcons::LineFilter :
				dynamic_cast<SubstitutionFiltersDlg*>(pPage) != nullptr ? EazyIcons::TextFilter : EazyIcons::Rules;
			pTabs->SetItem(i, &item);
		}
	}

	m_constraint.InitializeCurrentSize(this);
	m_constraint.SubclassWnd(); // install subclassing

	SetTimer(IDT_LOADPOSITION, 1, nullptr);

	return bResult;
}

void CFiltersPropertySheet::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == IDT_LOADPOSITION)
	{
		KillTimer(nIDEvent);
		// persist size via registry
		m_constraint.LoadPosition(_T("ResizeableDialogs"), _T("FiltersPropertySheet"), false);

		CenterWindow();
	}
}
