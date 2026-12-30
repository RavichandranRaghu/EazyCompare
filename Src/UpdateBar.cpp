/**
 * @file  UpdateBar.cpp
 *
 * @brief Line at the right of the menu that finds, downloads and installs a newer version.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "UpdateBar.h"
#include <ctime>
#include <thread>
#include <TlHelp32.h>
#include "darkmodelib.h"
#include "EazyIcons.h"
#include "Environment.h"
#include "Merge.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "paths.h"
#include "Shell.h"
#include "unicoder.h"
#include "VersionInfo.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
constexpr UINT MSG_CHECKED = WM_APP + 1, MSG_DOWNLOADED = WM_APP + 2, MSG_CLOSE_FOR_UPDATE = WM_APP + 43;
constexpr UINT_PTR TimerProgress = 1, TimerHide = 2, TimerDaily = 3;
constexpr UINT IDC_BUTTON = 101, IDC_CLOSE = 102;

int GetHoursNow()
{
	return static_cast<int>(time(nullptr) / 3600);
}

/** @brief Only an installed program can be updated by the installer. */
bool IsInstalled()
{
	return paths::DoesPathExist(paths::ConcatPath(env::GetProgPath(), _T("unins000.exe"))) == paths::IS_EXISTING_FILE;
}

String GetCurrentVersion()
{
	return strutils::trim_ws(CVersionInfo().GetProductVersion());
}

bool WantsBeta()
{
	return UpdateCheck::WantsBeta(ucr::toUTF8(GetCurrentVersion()), GetOptionsMgr()->GetBool(OPT_UPDATE_BETA));
}

int Scale(int n)
{
	return MulDiv(n, GetSystemMetrics(SM_CXSMICON), 16);
}

/** @brief Is this program open a second time? The installer cannot replace a file that is in use. */
bool IsOpenTwice()
{
	const HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (hSnapshot == INVALID_HANDLE_VALUE)
		return false;
	bool bFound = false;
	PROCESSENTRY32 entry{ sizeof entry };
	const String own = paths::ConcatPath(env::GetProgPath(), _T("EazyCompare.exe"));
	for (BOOL bMore = Process32First(hSnapshot, &entry); bMore && !bFound; bMore = Process32Next(hSnapshot, &entry))
	{
		if (entry.th32ProcessID == GetCurrentProcessId() || strutils::compare_nocase(entry.szExeFile, _T("EazyCompare.exe")) != 0)
			continue;
		if (const HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID))
		{
			std::vector<tchar_t> name(32767);
			DWORD length = static_cast<DWORD>(name.size());
			bFound = QueryFullProcessImageName(hProcess, 0, name.data(), &length) && strutils::compare_nocase(name.data(), own) == 0;
			CloseHandle(hProcess);
		}
	}
	CloseHandle(hSnapshot);
	return bFound;
}
}

BEGIN_MESSAGE_MAP(CUpdateBar, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_BUTTON, OnButton)
	ON_BN_CLICKED(IDC_CLOSE, OnCloseButton)
	ON_MESSAGE(MSG_CHECKED, OnChecked)
	ON_MESSAGE(MSG_DOWNLOADED, OnDownloaded)
END_MESSAGE_MAP()

void CUpdateBar::Check(CReBar& rebar)
{
	m_pReBar = &rebar;
	if (m_state == State::Checking || m_state == State::Downloading)
		return;
	if (!m_installer.empty() && paths::DoesPathExist(m_installer) == paths::IS_EXISTING_FILE)
	{
		Show(State::Ready, strutils::format_string1(_("Version %1 is ready to install"), ucr::toTString(UpdateCheck::ToString(m_release.version))), _("Restart"));
		return;
	}
	m_installer.clear();
	m_bQuiet = false;
	Show(State::Checking, _("Looking for a newer version..."));
	StartJob();
	std::thread([pJob = m_pJob, bBeta = WantsBeta()]() {
		pJob->result = UpdateCheck::FindNewest(bBeta);
		::PostMessage(pJob->hWnd, MSG_CHECKED, pJob->id, 0);
	}).detach();
}

void CUpdateBar::CheckDaily(CReBar& rebar)
{
	m_pReBar = &rebar;
	CreateLine();
	// The program starts first
	SetTimer(TimerDaily, 5000, nullptr);
}

void CUpdateBar::CheckQuietly()
{
	// Not while the line shows something
	if (m_state != State::Hidden || m_pJob != nullptr || !GetOptionsMgr()->GetBool(OPT_UPDATE_DAILY))
		return;
	const int hours = GetHoursNow() - GetOptionsMgr()->GetInt(OPT_UPDATE_LAST_CHECK);
	if (hours >= 0 && hours < 24)
		return;
	m_bQuiet = true;
	StartJob();
	std::thread([pJob = m_pJob, bBeta = WantsBeta()]() {
		UpdateCheck::RemoveOldInstallers();
		pJob->result = UpdateCheck::FindNewest(bBeta);
		::PostMessage(pJob->hWnd, MSG_CHECKED, pJob->id, 0);
	}).detach();
}

LRESULT CUpdateBar::OnChecked(WPARAM wParam, LPARAM)
{
	if (m_pJob == nullptr || wParam != m_pJob->id)
		return 0;
	const UpdateCheck::Result result = m_pJob->result;
	m_pJob.reset();
	const String current = GetCurrentVersion();
	const auto version = UpdateCheck::ParseVersion(ucr::toUTF8(current));
	// A newer version is offered at each start, until the user closes the line
	if (result.status == UpdateCheck::Status::NoRelease || (result.status == UpdateCheck::Status::Found && version && result.version <= *version))
		GetOptionsMgr()->SaveOption(OPT_UPDATE_LAST_CHECK, GetHoursNow());
	if (m_bQuiet)
	{
		m_bQuiet = false;
		if (result.status != UpdateCheck::Status::Found || !version || result.version <= *version)
			return 0;
		Offer(result);
		return 0;
	}
	if (result.status == UpdateCheck::Status::NoRelease)
		Show(State::Message, _("No version has been published yet"), _T(""), 8);
	else if (result.status == UpdateCheck::Status::Failed || !version)
		Show(State::Problem, _("No connection to look for a newer version"), _("Try Again"));
	else if (result.version <= *version)
		Show(State::Message, strutils::format_string1(_("You have the newest version, %1"), current), _T(""), 8);
	else
		Offer(result);
	return 0;
}

/** @brief Tell the user about a newer version. Nothing is downloaded before the user wants it. */
void CUpdateBar::Offer(const UpdateCheck::Result& release)
{
	m_release = release;
	Show(IsInstalled() ? State::Available : State::Page, strutils::format_string1(_("Version %1 is available"), ucr::toTString(UpdateCheck::ToString(m_release.version))),
		IsInstalled() ? _("Download") : _("Open Page"));
}

void CUpdateBar::StartDownload()
{
	StartJob();
	Show(State::Downloading, strutils::format_string1(_("Downloading version %1"), ucr::toTString(UpdateCheck::ToString(m_release.version))), _("Cancel"));
	SetTimer(TimerProgress, 200, nullptr);
	std::thread([pJob = m_pJob, offered = m_release, bBeta = WantsBeta()]() {
		const bool bCom = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
		pJob->result = UpdateCheck::ChooseRelease(offered, UpdateCheck::FindNewest(bBeta));
		pJob->path = UpdateCheck::Download(pJob->result, [&](unsigned long long received, unsigned long long total) {
			pJob->total = total;
			pJob->received = received;
			return !pJob->canceled;
		}, pJob->error);
		if (bCom)
			CoUninitialize();
		::PostMessage(pJob->hWnd, MSG_DOWNLOADED, pJob->id, 0);
	}).detach();
}

LRESULT CUpdateBar::OnDownloaded(WPARAM wParam, LPARAM)
{
	if (m_pJob == nullptr || wParam != m_pJob->id)
		return 0;
	const JobPtr pJob = std::move(m_pJob);
	m_pJob.reset();
	KillTimer(TimerProgress);
	m_installer = pJob->path;
	m_release = pJob->result;
	if (!m_installer.empty())
		Show(State::Ready, strutils::format_string1(_("Version %1 is ready to install"), ucr::toTString(UpdateCheck::ToString(m_release.version))), _("Restart"));
	else
		Show(State::Problem, pJob->error, _("Try Again"));
	return 0;
}

void CUpdateBar::OnButton()
{
	switch (m_state)
	{
	case State::Problem:
		m_state = State::Hidden;
		if (m_pReBar != nullptr)
			Check(*m_pReBar);
		break;
	case State::Available:
		StartDownload();
		break;
	case State::Page:
		shell::Open(UpdateCheck::GetReleaseURL(m_release.version).c_str());
		Hide();
		break;
	case State::Downloading:
		Show(State::Message, _("The download was canceled"), _T(""), 5);
		break;
	case State::Ready:
		Restart();
		break;
	}
}

void CUpdateBar::OnCloseButton()
{
	if (m_state == State::Available || m_state == State::Page)
		GetOptionsMgr()->SaveOption(OPT_UPDATE_LAST_CHECK, GetHoursNow());
	Hide();
}

/** @brief Close the program. Then the installer runs without questions and opens the program again. */
void CUpdateBar::Restart()
{
	if (IsOpenTwice())
	{
		Show(State::Ready, _("Close the other Eazy Compare windows first"), _("Restart"));
		return;
	}
	if (paths::DoesPathExist(m_installer) != paths::IS_EXISTING_FILE)
	{
		m_installer.clear();
		Show(State::Problem, _("The downloaded file is gone"), _("Try Again"));
		return;
	}
	GetOptionsMgr()->SaveOption(OPT_UPDATE_PENDING, ucr::toTString(UpdateCheck::ToString(m_release.version)));
	theApp.SetInstallerToStart(m_installer);
	AfxGetMainWnd()->PostMessage(MSG_CLOSE_FOR_UPDATE);
}

void CUpdateBar::KeptOpen()
{
	theApp.SetInstallerToStart(_T(""));
	GetOptionsMgr()->SaveOption(OPT_UPDATE_PENDING, String());
	// Offer it again
	if (m_pReBar != nullptr)
		Check(*m_pReBar);
}

void CUpdateBar::ShowLastUpdate(CReBar& rebar)
{
	const String pending = GetOptionsMgr()->GetString(OPT_UPDATE_PENDING);
	if (pending.empty())
		return;
	GetOptionsMgr()->SaveOption(OPT_UPDATE_PENDING, String());
	m_pReBar = &rebar;
	const String current = GetCurrentVersion();
	const auto wanted = UpdateCheck::ParseVersion(ucr::toUTF8(pending)), now = UpdateCheck::ParseVersion(ucr::toUTF8(current));
	if (!wanted || !now)
		return;
	if (*now >= *wanted)
		Show(State::Message, strutils::format_string1(_("Updated to version %1"), current), _T(""), 15);
	else
		Show(State::Problem, strutils::format_string1(_("Version %1 was not installed. You still have the old one."), pending), _("Try Again"));
}

CUpdateBar::JobPtr CUpdateBar::StartJob()
{
	CancelJob();
	m_pJob = std::make_shared<Job>();
	m_pJob->hWnd = m_hWnd;
	m_pJob->id = ++m_nLastJob;
	return m_pJob;
}

/** @brief Stop a download. Its thread removes the unfinished file. */
void CUpdateBar::CancelJob()
{
	if (m_pJob != nullptr)
		m_pJob->canceled = true;
	m_pJob.reset();
	if (m_hWnd != nullptr)
		KillTimer(TimerProgress);
}

void CUpdateBar::CreateLine()
{
	if (m_hWnd != nullptr)
		return;
	CreateEx(WS_EX_CONTROLPARENT, AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(nullptr, IDC_ARROW)), _T(""), WS_CHILD | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), m_pReBar, 0);
	m_button.Create(_T(""), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, CRect(0, 0, 0, 0), this, IDC_BUTTON);
	m_close.Create(L"\u00D7", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, CRect(0, 0, 0, 0), this, IDC_CLOSE);
	for (CButton* pButton : { &m_button, &m_close })
		pButton->SetFont(&theApp.m_fontGUI);
}

void CUpdateBar::Show(State state, const String& text, const String& button /*= _T("")*/, int seconds /*= 0*/)
{
	if (state != State::Checking && state != State::Downloading)
		CancelJob();
	CreateLine();
	DarkMode::setWindowCtlColorSubclass(m_hWnd);
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	m_state = state;
	m_text = text;
	m_button.SetWindowText(button.c_str());
	m_button.ShowWindow(button.empty() ? SW_HIDE : SW_SHOW);
	// Cancel is the only way out of a download
	m_close.ShowWindow(state == State::Downloading ? SW_HIDE : SW_SHOW);
	KillTimer(TimerHide);
	if (seconds > 0)
		SetTimer(TimerHide, seconds * 1000, nullptr);
	Layout();
	Invalidate();
	// Screen readers read the text of the window
	SetWindowText(text.c_str());
	::NotifyWinEvent(EVENT_OBJECT_NAMECHANGE, m_hWnd, OBJID_WINDOW, CHILDID_SELF);
}

void CUpdateBar::Hide()
{
	CancelJob();
	m_state = State::Hidden;
	if (m_hWnd == nullptr)
		return;
	KillTimer(TimerHide);
	CReBarCtrl& rebar = m_pReBar->GetReBarCtrl();
	for (UINT i = rebar.GetBandCount(); i-- > 0; )
	{
		REBARBANDINFO info{ sizeof info, RBBIM_CHILD };
		if (rebar.GetBandInfo(i, &info) && info.hwndChild == m_hWnd)
			rebar.DeleteBand(i);
	}
	ShowWindow(SW_HIDE);
	if (CFrameWnd* pFrame = GetParentFrame())
		pFrame->RecalcLayout();
}

/** @brief Put the line at the right end of the menu row, as wide as its text needs. */
void CUpdateBar::Layout()
{
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&theApp.m_fontGUI);
	int width = Scale(10);
	// Room for the percentage, so that the line does not change its width all the time
	width += dc.GetTextExtent((m_text + (m_state == State::Downloading ? _T("  100%") : _T(""))).c_str()).cx + Scale(8);
	CString label;
	m_button.GetWindowText(label);
	if (!label.IsEmpty())
		width += dc.GetTextExtent(label).cx + Scale(20) + Scale(4);
	if (m_state != State::Downloading)
		width += Scale(20) + Scale(4);
	dc.SelectObject(pOldFont);

	CReBarCtrl& rebar = m_pReBar->GetReBarCtrl();
	UINT index = 0;
	bool bShown = false;
	for (UINT i = 0; i < rebar.GetBandCount() && !bShown; ++i)
	{
		REBARBANDINFO info{ sizeof info, RBBIM_CHILD };
		if (!rebar.GetBandInfo(i, &info))
			continue;
		bShown = info.hwndChild == m_hWnd;
		if (bShown)
			index = i;
		else if (::GetDlgCtrlID(info.hwndChild) == AFX_IDW_MENUBAR)
			index = i + 1;
	}
	REBARBANDINFO info{ sizeof info, RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_SIZE | RBBIM_STYLE };
	info.fStyle = RBBS_NOGRIPPER | RBBS_FIXEDSIZE;
	info.hwndChild = m_hWnd;
	info.cxMinChild = info.cx = width;
	info.cyMinChild = Scale(26);
	if (!bShown)
		rebar.InsertBand(index, &info);
	else
		rebar.SetBandInfo(index, &info);
	ShowWindow(SW_SHOWNOACTIVATE);
	rebar.MinimizeBand(index);
	if (CFrameWnd* pFrame = GetParentFrame())
		pFrame->RecalcLayout();
	CRect rc;
	GetClientRect(&rc);
	OnSize(0, rc.Width(), rc.Height());
}

void CUpdateBar::OnSize(UINT, int cx, int cy)
{
	if (m_button.m_hWnd == nullptr || m_close.m_hWnd == nullptr)
		return;
	const int height = Scale(22), y = (cy - height) / 2;
	int right = cx - Scale(4);
	if (m_state != State::Downloading)
	{
		WindowBorder::MoveControl(m_close, right - Scale(20), y, Scale(20), height);
		right -= Scale(20) + Scale(4);
	}
	CString label;
	m_button.GetWindowText(label);
	if (!label.IsEmpty())
	{
		CClientDC dc(this);
		CFont* pOldFont = dc.SelectObject(&theApp.m_fontGUI);
		const int width = dc.GetTextExtent(label).cx + Scale(20);
		dc.SelectObject(pOldFont);
		WindowBorder::MoveControl(m_button, right - width, y, width, height);
	}
	Invalidate();
}

/** @brief Also used by the dark buttons, which draw this background below themselves. */
BOOL CUpdateBar::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);
	// The same color as the menu, see CMyReBar
	HIGHCONTRAST hc{ sizeof hc };
	SystemParametersInfo(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0);
	if (DarkMode::isEnabled())
		::FillRect(pDC->m_hDC, &rc, DarkMode::getDlgBackgroundBrush());
	else
		pDC->FillSolidRect(&rc, GetSysColor((hc.dwFlags & HCF_HIGHCONTRASTON) != 0 ? COLOR_BTNFACE : COLOR_3DHIGHLIGHT));
	return TRUE;
}

void CUpdateBar::OnPaint()
{
	CPaintDC dcPaint(this);
	CRect rc;
	GetClientRect(&rc);
	// Draw into a bitmap first, so that the percentage does not flicker
	CDC dc;
	dc.CreateCompatibleDC(&dcPaint);
	CBitmap bitmap;
	bitmap.CreateCompatibleBitmap(&dcPaint, rc.Width(), rc.Height());
	CBitmap* pOldBitmap = dc.SelectObject(&bitmap);
	OnEraseBkgnd(&dc);
	CFont* pOldFont = dc.SelectObject(&theApp.m_fontGUI);
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(m_state == State::Problem ? (EazyIcons::g_bDark ? RGB(255, 138, 138) : RGB(176, 32, 32)) : GetSysColor(COLOR_BTNTEXT));
	String text = m_text;
	const unsigned long long received = m_pJob != nullptr ? m_pJob->received.load() : 0, total = m_pJob != nullptr ? m_pJob->total.load() : 0;
	if (m_state == State::Downloading)
		text += total > 0 ? strutils::format(_T("  %d%%"), static_cast<int>(received * 100 / total)) : _T("  0%");
	CRect rcText(rc);
	rcText.left += Scale(10);
	dc.DrawText(text.c_str(), &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	if (m_state == State::Downloading)
	{
		// A thin line below the text
		CRect rcLine(rcText.left, rc.CenterPoint().y + Scale(10), rcText.left + dc.GetTextExtent((m_text + _T("  100%")).c_str()).cx, 0);
		rcLine.bottom = rcLine.top + (std::max)(2, Scale(2));
		dc.FillSolidRect(&rcLine, EazyIcons::g_bDark ? RGB(70, 80, 88) : RGB(208, 216, 220));
		if (total > 0)
		{
			rcLine.right = rcLine.left + static_cast<int>(rcLine.Width() * received / total);
			dc.FillSolidRect(&rcLine, EazyIcons::g_bDark ? RGB(79, 195, 209) : RGB(23, 128, 142));
		}
	}
	dcPaint.BitBlt(0, 0, rc.Width(), rc.Height(), &dc, 0, 0, SRCCOPY);
	dc.SelectObject(pOldFont);
	dc.SelectObject(pOldBitmap);
}

void CUpdateBar::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TimerDaily)
	{
		// The program can stay open for days
		SetTimer(TimerDaily, 60 * 60 * 1000, nullptr);
		CheckQuietly();
		return;
	}
	if (nIDEvent == TimerProgress)
		Invalidate();
	else if (nIDEvent == TimerHide)
		Hide();
}

void CUpdateBar::OnDestroy()
{
	CancelJob();
	__super::OnDestroy();
}
