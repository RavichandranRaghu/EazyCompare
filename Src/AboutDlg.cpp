/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ // SPDX-License-Identifier: GPL-2.0-or-later
/** 
 * @file  AboutDlg.cpp
 *
 * @brief Implementation of the About-dialog.
 *
 */

#include "stdafx.h"
#include "AboutDlg.h"
#include "TrDialogs.h"
#include "paths.h"
#include "Environment.h"
#include "resource.h" // IDD_ABOUTBOX
#include "DarkModeLib.h"

/** 
 * @brief About-dialog class.
 * 
 * Shows the logo, the version number and the other texts.
 */
class CAboutDlg::Impl : public CTrDialog
{
public:
	explicit Impl(CAboutDlg *p, CWnd* pParent = nullptr);
	~Impl() { if (m_hLogo) DestroyIcon(m_hLogo); }

// Dialog Data
	//{{AFX_DATA(CAboutDlg::Impl)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg::Impl)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg::Impl)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOpenContributors();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg void OnBnClickedWWW(NMHDR *pNMHDR, LRESULT *pResult);

private:
	CAboutDlg *const m_p;
	HICON m_hLogo = nullptr;
	CFont m_fontTitle;
};

BEGIN_MESSAGE_MAP(CAboutDlg::Impl, CTrDialog)
	//{{AFX_MSG_MAP(CAboutDlg::Impl)
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDC_OPEN_CONTRIBUTORS, OnBnClickedOpenContributors)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
	ON_NOTIFY(NM_CLICK, IDC_WWW, OnBnClickedWWW)
END_MESSAGE_MAP()

CAboutDlg::Impl::Impl(CAboutDlg *p, CWnd* pParent /*= nullptr*/)
	: CTrDialog(CAboutDlg::Impl::IDD)
	, m_p(p)
{
}

void CAboutDlg::Impl::DoDataExchange(CDataExchange* pDX)
{
	CTrDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg::Impl)
	DDX_Text(pDX, IDC_COMPANY, m_p->m_info.copyright);
	DDX_Text(pDX, IDC_VERSION, m_p->m_info.version);
	//}}AFX_DATA_MAP
}

/** 
 * @brief Read version info from resource to dialog.
 */
BOOL CAboutDlg::Impl::OnInitDialog()
{
	CTrDialog::OnInitDialog();

	const int logoSize = MulDiv(64, CClientDC(this).GetDeviceCaps(LOGPIXELSX), 96);
	LoadIconWithScaleDown(AfxGetResourceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME), logoSize, logoSize, &m_hLogo);

	m_fontTitle.CreatePointFont(20 * 10, _T("Segoe UI Semibold"));
	GetDlgItem(IDC_ABOUT_TITLE)->SetFont(&m_fontTitle);

	String link;
	GetDlgItemText(IDC_WWW, link);
	link = _T("<a href=\"") + m_p->m_info.website + _T("\">") + link + _T("</a>");
	SetDlgItemText(IDC_WWW, link);

	UpdateData(FALSE);

	if (HWND hLink = GetDlgItem(IDC_WWW)->GetSafeHwnd())
		DarkMode::enableSysLinkCtrlCtlColor(hLink);

	if (HWND hSelf = m_hWnd)
	{
		DarkMode::removeWindowEraseBgSubclass(hSelf);
	}
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

HBRUSH CAboutDlg::Impl::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	if (nCtlColor == CTLCOLOR_STATIC)
	{
		const int ctrlId = pWnd->GetDlgCtrlID();
		if (ctrlId == IDC_ABOUT_TITLE || ctrlId == IDC_COMPANY || ctrlId == IDC_VERSION)
		{
			pDC->SetTextColor(ctrlId == IDC_ABOUT_TITLE ? RGB(15, 92, 102) : GetSysColor(COLOR_WINDOWTEXT));
			pDC->SetBkColor(GetSysColor(COLOR_WINDOW));
			return GetSysColorBrush(COLOR_WINDOW);
		}
	}
	return CTrDialog::OnCtlColor(pDC, pWnd, nCtlColor);
}

BOOL CAboutDlg::Impl::OnEraseBkgnd(CDC* pDC)
{
	const bool dark = DarkMode::isEnabled();
	CRect rc, rcFooter(0, 142, 0, 142), rcLogo(14, 14, 0, 0);
	GetClientRect(&rc);
	MapDialogRect(&rcFooter);
	MapDialogRect(&rcLogo);
	const int bottom = rc.bottom;
	rc.bottom = rcFooter.top;
	pDC->FillSolidRect(&rc, dark ? DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_WINDOW));
	rc.top = rc.bottom;
	rc.bottom = bottom;
	pDC->FillSolidRect(&rc, dark ? DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_BTNFACE));
	if (m_hLogo)
		DrawIconEx(pDC->m_hDC, rcLogo.left, rcLogo.top, m_hLogo, 0, 0, 0, nullptr, DI_NORMAL);
	return TRUE;
}

/**
 * @brief Show contributors list.
 * Opens Contributors.txt into notepad.
 */
void CAboutDlg::Impl::OnBnClickedOpenContributors()
{
	int tmp = 0;
	m_p->m_onclick_contributers.notify(m_p, tmp);
}

void CAboutDlg::Impl::OnBnClickedWWW(NMHDR *pNMHDR, LRESULT *pResult)
{
	int tmp = 0;
	m_p->m_onclick_url.notify(m_p, tmp);
}

CAboutDlg::CAboutDlg() : m_pimpl(new CAboutDlg::Impl(this)) {}
CAboutDlg::~CAboutDlg() = default;
int CAboutDlg::DoModal() { return static_cast<int>(m_pimpl->DoModal()); }
