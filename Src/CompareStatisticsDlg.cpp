/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ // SPDX-License-Identifier: GPL-2.0-or-later
/**
 * @file  CompareStatisticsDlg.cpp
 *
 * @brief Implementation file for CompareStatisticsDlg dialog
 */

#include "stdafx.h"
#include "CompareStatisticsDlg.h"
#include "EazyIcons.h"
#include "StateIcons.h"
#include "CompareStats.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// SaveClosingDlg dialog

IMPLEMENT_DYNAMIC(CompareStatisticsDlg, CTrDialog)

CompareStatisticsDlg::CompareStatisticsDlg(const CompareStats* pStats, CWnd* pParent /*= nullptr*/) :
	m_pCompareStats(pStats),
	CTrDialog(pStats->GetCompareDirs() < 3 ? IDD_COMPARE_STATISTICS : IDD_COMPARE_STATISTICS3, pParent)
{
	//{{AFX_DATA_INIT(CompareStatisticsDlg)
	//}}AFX_DATA_INIT
}

BEGIN_MESSAGE_MAP(CompareStatisticsDlg, CTrDialog)
	//{{AFX_MSG_MAP(SaveClosingDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// SaveClosingDlg message handlers

CompareStatisticsDlg::~CompareStatisticsDlg()
{
	for (const HICON hIcon : m_icons)
		::DestroyIcon(hIcon);
}

/**
 * @brief Initialize the dialog, set statistics and load icons.
 */
BOOL CompareStatisticsDlg::OnInitDialog()
{
	CTrDialog::OnInitDialog();
	int totalFiles = 0;
	int totalFolders = 0;
	const int iconCX = GetSystemMetrics(SM_CXSMICON);

	static const struct { int ctlID; CompareStats::RESULT resultType; bool isDir; } ctlResultTypeMap[] =
	{
		{ IDC_STAT_IDENTICFOLDER,  CompareStats::RESULT_DIRSAME,     true },
		{ IDC_STAT_IDENTICFILE,    CompareStats::RESULT_SAME,        false },
		{ IDC_STAT_IDENTICBINARY,  CompareStats::RESULT_BINSAME,     false },
		{ IDC_STAT_DIFFFOLDER,     CompareStats::RESULT_DIRDIFF,     true },
		{ IDC_STAT_DIFFFILE,       CompareStats::RESULT_DIFF,        false },
		{ IDC_STAT_DIFFBINARY,     CompareStats::RESULT_BINDIFF,     false },
		{ IDC_STAT_LUNIQFOLDER,    CompareStats::RESULT_LDIRUNIQUE,  true },
		{ IDC_STAT_LUNIQFILE,      CompareStats::RESULT_LUNIQUE,     false },
		{ IDC_STAT_MUNIQFOLDER,    CompareStats::RESULT_MDIRUNIQUE,  true },
		{ IDC_STAT_MUNIQFILE,      CompareStats::RESULT_MUNIQUE,     false },
		{ IDC_STAT_RUNIQFOLDER,    CompareStats::RESULT_RDIRUNIQUE,  true },
		{ IDC_STAT_RUNIQFILE,      CompareStats::RESULT_RUNIQUE,     false },
		{ IDC_STAT_LMISSINGFOLDER, CompareStats::RESULT_LDIRMISSING, true },
		{ IDC_STAT_LMISSINGFILE,   CompareStats::RESULT_LMISSING,    false },
		{ IDC_STAT_MMISSINGFOLDER, CompareStats::RESULT_MDIRMISSING, true },
		{ IDC_STAT_MMISSINGFILE,   CompareStats::RESULT_MMISSING,    false },
		{ IDC_STAT_RMISSINGFOLDER, CompareStats::RESULT_RDIRMISSING, true },
		{ IDC_STAT_RMISSINGFILE,   CompareStats::RESULT_RMISSING,    false },
	};
	for (auto&& map : ctlResultTypeMap)
	{
		int count = m_pCompareStats->GetCount(map.resultType);
		if (!map.isDir)
			totalFiles += count;
		else
			totalFolders += count;
		SetDlgItemInt(map.ctlID, count);
	}

	// Total
	SetDlgItemInt(IDC_STAT_TOTALFOLDER, totalFolders);
	SetDlgItemInt(IDC_STAT_TOTALFILE, totalFiles);

	// Load small folder icons
	using StateIcons::Badge;
	static const struct { int ctlID; int icon; Badge badge; } ctlIconMap[] =
	{
		{ IDC_STAT_ILUNIQFOLDER,    EazyIcons::TypeFolder, Badge::OneSide },
		{ IDC_STAT_IMUNIQFOLDER,    EazyIcons::TypeFolder, Badge::OneSide },
		{ IDC_STAT_IRUNIQFOLDER,    EazyIcons::TypeFolder, Badge::OneSide },
		{ IDC_STAT_ILMISSINGFOLDER, EazyIcons::TypeFolder, Badge::Missing },
		{ IDC_STAT_IMMISSINGFOLDER, EazyIcons::TypeFolder, Badge::Missing },
		{ IDC_STAT_IRMISSINGFOLDER, EazyIcons::TypeFolder, Badge::Missing },
		{ IDC_STAT_INOTEQUALFOLDER, EazyIcons::TypeFolder, Badge::Different },
		{ IDC_STAT_INOTEQUAL,       EazyIcons::TypeText, Badge::Different },
		{ IDC_STAT_IDIFFBINFILE,    EazyIcons::TypeHex, Badge::Different },
		{ IDC_STAT_ILUNIQFILE,      EazyIcons::TypeText, Badge::OneSide },
		{ IDC_STAT_IMUNIQFILE,      EazyIcons::TypeText, Badge::OneSide },
		{ IDC_STAT_IRUNIQFILE,      EazyIcons::TypeText, Badge::OneSide },
		{ IDC_STAT_ILMISSINGFILE,   EazyIcons::TypeText, Badge::Missing },
		{ IDC_STAT_IMMISSINGFILE,   EazyIcons::TypeText, Badge::Missing },
		{ IDC_STAT_IRMISSINGFILE,   EazyIcons::TypeText, Badge::Missing },
		{ IDC_STAT_IEQUALFILE,      EazyIcons::TypeText, Badge::None },
		{ IDC_STAT_IEQUALBINFILE,   EazyIcons::TypeHex, Badge::None },
		{ IDC_STAT_IIDENTICFOLDER,  EazyIcons::TypeFolder, Badge::None },
	};
	
	for (auto&& map : ctlIconMap)
	{
		if (GetDlgItem(map.ctlID))
		{
			m_icons.push_back(StateIcons::Create(map.icon, map.badge, iconCX));
			SendDlgItemMessage(map.ctlID, STM_SETICON, (WPARAM)m_icons.back(), 0L);
		}
	}

	return FALSE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}
