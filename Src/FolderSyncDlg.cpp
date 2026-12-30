/**
 * @file  FolderSyncDlg.cpp
 *
 * @brief Folder Sync window: choose the direction, look at the plan, run it.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "FolderSyncDlg.h"
#include "DarkModeLib.h"
#include "DiffContext.h"
#include "DiffItem.h"
#include "DirDoc.h"
#include "DirView.h"
#include "EazyIcons.h"
#include "Environment.h"
#include "paths.h"
#include "resource.h"
#include "utils/hqbitmap.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using namespace FolderSync;

namespace
{
constexpr UINT MSG_ENTRY_DONE = WM_APP + 1, MSG_FINISHED = WM_APP + 2;
enum Column { ColAction, ColPath, ColReason, ColLeftDate, ColLeftSize, ColRightDate, ColRightSize };

String FormatDate(const Item& item)
{
	if (!item.bExists || item.bFolder)
		return _T("");
	const FILETIME ft{ static_cast<DWORD>(item.time), static_cast<DWORD>(item.time >> 32) };
	SYSTEMTIME utc{}, local{};
	tchar_t date[80]{}, clock[80]{};
	if (!FileTimeToSystemTime(&ft, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local))
		return _T("");
	GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &local, nullptr, date, static_cast<int>(std::size(date)));
	GetTimeFormat(LOCALE_USER_DEFAULT, 0, &local, nullptr, clock, static_cast<int>(std::size(clock)));
	return String(date) + _T(" ") + clock;
}

String FormatSize(const Item& item)
{
	return !item.bExists ? String() : item.bFolder ? _("Folder") : strutils::to_str(item.size);
}

/** @brief Is this still the file that was compared? Times are compared in steps of two seconds. */
bool IsSameAsCompared(const DiffFileInfo& compared, const Item& item)
{
	if (item.bFolder)
		return true;
	constexpr long long epoch = 116444736000000000LL; // 1970 in FILETIME units
	const long long time = compared.mtime.epochMicroseconds() * 10 + epoch;
	return static_cast<long long>(compared.size) == item.size && std::abs(time - item.time) <= 20000000;
}
}

BEGIN_MESSAGE_MAP(CFolderSyncDlg, CTrDialog)
	ON_CBN_SELCHANGE(IDC_SYNC_MODE, OnModeChanged)
	ON_BN_CLICKED(IDC_SYNC_SHOWSAME, OnShowSame)
	ON_BN_CLICKED(IDC_SYNC_RUN, OnSync)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_SYNC_LIST, OnGetDispInfo)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_SYNC_LIST, OnCustomDraw)
	ON_WM_CONTEXTMENU()
	ON_MESSAGE(MSG_ENTRY_DONE, OnEntryDone)
	ON_MESSAGE(MSG_FINISHED, OnFinished)
END_MESSAGE_MAP()

CFolderSyncDlg::CFolderSyncDlg(const CDirDoc& doc, CWnd* pParent)
	: CTrDialog(IDD_EAZY_FOLDER_SYNC, pParent)
{
	ReadPlan(doc);
}

CFolderSyncDlg::~CFolderSyncDlg()
{
	m_bCancel = true;
	if (m_worker.joinable())
		m_worker.join();
}

String CFolderSyncDlg::GetProblem(const CDirDoc& doc)
{
	if (!doc.HasDiffs() || doc.m_diffThread.GetThreadState() != CDiffThread::THREAD_COMPLETED)
		return _("Wait until the folders are compared.");
	if (doc.m_diffThread.IsAborting())
		return _("The comparison was stopped before it was complete. Compare the folders again.");
	if (doc.m_nDirs != 2)
		return _("Only two folders can be synchronized.");
	const CDiffContext& ctxt = doc.GetDiffContext();
	// A folder from an archive can also be open in its own tab. The files are temporary and would be lost.
	const String temp = env::GetTemporaryPath();
	if (doc.IsArchiveFolders() || (!temp.empty() && (IsInside(ctxt.GetPath(0), temp) || IsInside(ctxt.GetPath(1), temp))))
		return _("The contents of archives cannot be synchronized.");
	if (Overlap(ctxt.GetPath(0), ctxt.GetPath(1)))
		return _("One folder is inside the other, or both are the same folder.");
	return String();
}

/** @brief Make the list of files from the results of the folder comparison. */
void CFolderSyncDlg::ReadPlan(const CDirDoc& doc)
{
	const CDiffContext& ctxt = doc.GetDiffContext();
	m_left = ctxt.GetPath(0);
	m_right = ctxt.GetPath(1);
	m_bReadOnly[0] = doc.GetReadOnly(0);
	m_bReadOnly[1] = doc.GetReadOnly(1);
	String blockedFolder; // the contents of links and other blocked folders are not touched
	Reason blockedReason = Reason::NotCompared;
	for (DIFFITEM* pos = ctxt.GetFirstDiffPosition(); pos != nullptr; )
	{
		const DIFFITEM& di = ctxt.GetNextDiffPosition(pos);
		const bool bLeft = di.diffcode.exists(0), bRight = di.diffcode.exists(1);
		if (di.diffcode.isResultFiltered() || (!bLeft && !bRight))
			continue;
		auto getPath = [&](int side) { return paths::ConcatPath(di.diffFileInfo[side].path.get(), di.diffFileInfo[side].filename.get()); };
		Entry entry;
		entry.path = getPath(bLeft ? 0 : 1);
		entry.left = ReadItem(paths::ConcatPath(m_left, entry.path));
		entry.right = ReadItem(paths::ConcatPath(m_right, entry.path));
		const bool bFolder = di.diffcode.isDirectory(), bBoth = bLeft && bRight;
		entry.bSame = bBoth && (bFolder || di.diffcode.isResultSame());

		const bool bInBlocked = !blockedFolder.empty() && strutils::makelower(entry.path).compare(0, blockedFolder.length(), blockedFolder) == 0;
		if (bInBlocked)
		{
			entry.bBlocked = true;
			entry.reason = blockedReason;
		}
		else if (entry.left.bLink || entry.right.bLink)
		{
			entry.bBlocked = true;
			entry.reason = Reason::Link;
		}
		// Also what the buttons and the box above the list do not show. A folder is checked by its files.
		else if ((di.customFlags & ViewCustomFlags::HIDDEN) != 0 || (!bFolder && !entry.bSame && doc.GetMainView() != nullptr && !doc.GetMainView()->IsShown(di)))
		{
			entry.bBlocked = true;
			entry.reason = Reason::Hidden;
		}
		else if (entry.left.bUnknown || entry.right.bUnknown || entry.left.bExists != bLeft || entry.right.bExists != bRight ||
			(bBoth && strutils::compare_nocase(getPath(0), getPath(1)) != 0) ||
			(bLeft && !IsSameAsCompared(di.diffFileInfo[0], entry.left)) || (bRight && !IsSameAsCompared(di.diffFileInfo[1], entry.right)) ||
			(bFolder && (!ctxt.m_bRecursive || (!bBoth && !ctxt.m_bWalkUniques))) ||
			(!bFolder && bBoth && !di.diffcode.isResultSame() && !di.diffcode.isResultDiff()))
		{
			entry.bBlocked = true;
			entry.reason = Reason::NotCompared;
		}
		if (bFolder && entry.bBlocked && !bInBlocked)
		{
			blockedFolder = strutils::makelower(entry.path) + _T("\\");
			blockedReason = entry.reason;
		}
		m_entries.push_back(std::move(entry));
	}
}

BOOL CFolderSyncDlg::OnInitDialog()
{
	SetDlgItemComboBoxList(IDC_SYNC_MODE, { _("Update Right  >"), _("<  Update Left"), _("<  Update Both  >"), _("Mirror to Right  >>"), _("<<  Mirror to Left") });
	CTrDialog::OnInitDialog();
	m_constraint.InitializeCurrentSize(this);
	m_constraint.SetMinSizePixels(MulDiv(720, CClientDC(this).GetDeviceCaps(LOGPIXELSX), 96), MulDiv(360, CClientDC(this).GetDeviceCaps(LOGPIXELSX), 96));
	m_constraint.ConstrainItem(IDC_SYNC_LEFT, 0, .5, 0, 0);
	m_constraint.ConstrainItem(IDC_SYNC_MODE, .5, 0, 0, 0);
	m_constraint.ConstrainItem(IDC_SYNC_RIGHT, .5, .5, 0, 0);
	m_constraint.ConstrainItem(IDC_SYNC_SUMMARY, 0, 1, 0, 0);
	m_constraint.ConstrainItem(IDC_SYNC_RUN, 1, 0, 0, 0);
	m_constraint.ConstrainItem(IDC_SYNC_LIST, 0, 1, 0, 1);
	for (const UINT id : { IDC_SYNC_SHOWSAME, IDC_SYNC_RECYCLE, IDC_SYNC_HINT })
		m_constraint.ConstrainItem(id, 0, 0, 1, 0);
	m_constraint.ConstrainItem(IDC_SYNC_PROGRESS, 0, 1, 1, 0);
	m_constraint.ConstrainItem(IDCANCEL, 1, 0, 1, 0);
	m_constraint.SubclassWnd();

	SetDlgItemText(IDC_SYNC_LEFT, m_left);
	SetDlgItemText(IDC_SYNC_RIGHT, m_right);
	CheckDlgButton(IDC_SYNC_RECYCLE, BST_CHECKED);
	static_cast<CComboBox*>(GetDlgItem(IDC_SYNC_MODE))->SetCurSel(0);
	LOGFONT lf{};
	GetFont()->GetLogFont(&lf);
	lf.lfWeight = FW_SEMIBOLD;
	m_fontBold.CreateFontIndirect(&lf);
	GetDlgItem(IDC_SYNC_SUMMARY)->SetFont(&m_fontBold);

	auto* pList = static_cast<CListCtrl*>(GetDlgItem(IDC_SYNC_LIST));
	pList->SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
	const int size = GetSystemMetrics(SM_CXSMICON);
	LoadPngResourceToImageList(AfxGetInstanceHandle(), EazyIcons::GetStripResource(size), EazyIcons::Count, size, size, m_icons, nullptr);
	pList->SetImageList(&m_icons, LVSIL_SMALL);
	const int dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	int nColumn = 0;
	auto add = [&](const String& title, int width, int format = LVCFMT_LEFT) { pList->InsertColumn(nColumn++, title.c_str(), format, MulDiv(width, dpi, 96)); };
	add(_("Action"), 125);
	add(_("File or folder"), 210);
	add(_("Why"), 150);
	add(_("Left Date"), 150);
	add(_("Left Size"), 70, LVCFMT_RIGHT);
	add(_("Right Date"), 150);
	add(_("Right Size"), 70, LVCFMT_RIGHT);
	SetWindowTheme(pList->m_hWnd, EazyIcons::g_bDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
	pList->SetBkColor(GetSysColor(COLOR_WINDOW));
	pList->SetTextBkColor(GetSysColor(COLOR_WINDOW));
	pList->SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	GetDlgItem(IDC_SYNC_PROGRESS)->ShowWindow(SW_HIDE);
	// The Enter key goes to OnOK, not to the Close button
	SetDefID(IDOK);
	SendDlgItemMessage(IDCANCEL, BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
	SetIcon(AfxGetApp()->LoadIcon(IDR_MAINFRAME), FALSE);
	ApplyMode();
	GetDlgItem(IDC_SYNC_MODE)->SetFocus();
	return FALSE;
}

void CFolderSyncDlg::ApplyMode()
{
	const auto mode = static_cast<Mode>(static_cast<CComboBox*>(GetDlgItem(IDC_SYNC_MODE))->GetCurSel());
	for (Entry& entry : m_entries)
	{
		Decide(entry, mode);
		const bool bWritesLeft = entry.action == Action::CopyLeft || entry.action == Action::DeleteLeft;
		if (entry.action != Action::None && m_bReadOnly[bWritesLeft ? 0 : 1])
		{
			entry.action = Action::None;
			entry.reason = Reason::ReadOnlySide;
		}
	}
	UpdateList();
	UpdateSummary();
}

void CFolderSyncDlg::UpdateList()
{
	const bool bSame = IsDlgButtonChecked(IDC_SYNC_SHOWSAME) == BST_CHECKED;
	m_shown.clear();
	for (size_t i = 0; i < m_entries.size(); ++i)
		if (bSame || m_entries[i].action != Action::None || m_entries[i].reason != Reason::Same)
			m_shown.push_back(i);
	auto* pList = static_cast<CListCtrl*>(GetDlgItem(IDC_SYNC_LIST));
	// The selection is kept by row, and the rows now show other files
	pList->SetItemState(-1, 0, LVIS_SELECTED);
	pList->SetItemCountEx(static_cast<int>(m_shown.size()), LVSICF_NOSCROLL);
	pList->Invalidate();
}

void CFolderSyncDlg::UpdateSummary()
{
	const Summary summary = Summarize(m_entries);
	String text;
	auto add = [&](const String& line, int count, int replaced = 0) {
		if (count == 0)
			return;
		text += (text.empty() ? _T("") : _T("     ")) + strutils::format_string1(line, strutils::to_str(count));
		if (replaced > 0)
			text += _T(" ") + strutils::format_string1(_("(%1 replaced)"), strutils::to_str(replaced));
	};
	add(_("Copy to right: %1"), summary.copyRight, summary.replaceRight);
	add(_("Copy to left: %1"), summary.copyLeft, summary.replaceLeft);
	add(_("Delete left: %1"), summary.deleteLeft);
	add(_("Delete right: %1"), summary.deleteRight);
	const bool bAny = std::any_of(m_entries.begin(), m_entries.end(), [](const Entry& entry) { return entry.action != Action::None; });
	if (text.empty())
		text = bAny ? _("Only folders are changed.") : _("Nothing to do.");
	SetDlgItemText(IDC_SYNC_SUMMARY, text);
	EnableDlgItem(IDC_SYNC_RUN, bAny && !m_bFinished);
}

String CFolderSyncDlg::GetActionText(const Entry& entry) const
{
	const bool bFolder = entry.IsFolder();
	switch (entry.action)
	{
	case Action::CopyRight:   return bFolder ? _("New folder right") : entry.right.bExists ? _("Replace right") : _("Copy to right");
	case Action::CopyLeft:    return bFolder ? _("New folder left") : entry.left.bExists ? _("Replace left") : _("Copy to left");
	case Action::DeleteLeft:  return _("Delete left");
	case Action::DeleteRight: return _("Delete right");
	default:                  return _("Leave alone");
	}
}

String CFolderSyncDlg::GetReasonText(const Entry& entry) const
{
	switch (entry.result)
	{
	case Result::Done:   return _("Done");
	case Result::Failed:
	case Result::Kept:   return entry.error;
	default: break;
	}
	switch (entry.reason)
	{
	case Reason::Same:         return _("Same on both sides");
	case Reason::OnlyLeft:     return _("Only on the left");
	case Reason::OnlyRight:    return _("Only on the right");
	case Reason::NewerLeft:    return _("Left is newer");
	case Reason::NewerRight:   return _("Right is newer");
	case Reason::Different:    return _("Different");
	case Reason::SameTime:     return _("Different, but with the same time. Choose a side.");
	case Reason::TargetNewer:  return _("The other side is newer");
	case Reason::Hidden:       return _("Hidden in the folder comparison");
	case Reason::Link:         return _("A link to another folder or file");
	case Reason::ReadOnlySide: return _("This side is read-only");
	case Reason::Chosen:       return _("Chosen by you");
	default:                   return _("Not compared, or changed after the comparison");
	}
}

void CFolderSyncDlg::OnGetDispInfo(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	LVITEM& item = reinterpret_cast<NMLVDISPINFO*>(pNMHDR)->item;
	if (item.iItem < 0 || item.iItem >= static_cast<int>(m_shown.size()))
		return;
	const Entry& entry = m_entries[m_shown[item.iItem]];
	if ((item.mask & LVIF_TEXT) != 0)
	{
		String text;
		switch (item.iSubItem)
		{
		case ColAction:    text = GetActionText(entry); break;
		case ColPath:      text = entry.path; break;
		case ColLeftDate:  text = FormatDate(entry.left); break;
		case ColLeftSize:  text = FormatSize(entry.left); break;
		case ColRightDate: text = FormatDate(entry.right); break;
		case ColRightSize: text = FormatSize(entry.right); break;
		case ColReason:    text = GetReasonText(entry); break;
		}
		_tcsncpy_s(item.pszText, item.cchTextMax, text.c_str(), _TRUNCATE);
	}
	if ((item.mask & LVIF_IMAGE) != 0)
	{
		item.iImage = entry.result == Result::Failed ? EazyIcons::StateError :
			entry.action == Action::CopyRight ? EazyIcons::CopyRight : entry.action == Action::CopyLeft ? EazyIcons::CopyLeft :
			entry.action != Action::None ? EazyIcons::Delete : entry.reason == Reason::Same ? EazyIcons::StateSame : I_IMAGENONE;
	}
}

void CFolderSyncDlg::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
	auto* pDraw = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);
	*pResult = CDRF_DODEFAULT;
	if (pDraw->nmcd.dwDrawStage == CDDS_PREPAINT)
	{
		*pResult = CDRF_NOTIFYITEMDRAW;
	}
	else if (pDraw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && pDraw->nmcd.dwItemSpec < m_shown.size())
	{
		const Entry& entry = m_entries[m_shown[pDraw->nmcd.dwItemSpec]];
		if (entry.result == Result::Failed || entry.action == Action::DeleteLeft || entry.action == Action::DeleteRight)
			pDraw->clrText = EazyIcons::g_bDark ? RGB(255, 128, 128) : RGB(192, 32, 32);
		else if (entry.action == Action::None)
			pDraw->clrText = GetSysColor(COLOR_GRAYTEXT);
		else
			pDraw->clrText = GetSysColor(COLOR_WINDOWTEXT);
	}
}

void CFolderSyncDlg::OnModeChanged()
{
	ApplyMode();
}

void CFolderSyncDlg::OnShowSame()
{
	UpdateList();
}

/** @brief Choose another action for the selected files. */
void CFolderSyncDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	auto* pList = static_cast<CListCtrl*>(GetDlgItem(IDC_SYNC_LIST));
	if (pWnd != pList || m_bRunning || m_bFinished || pList->GetSelectedCount() == 0)
		return;
	std::vector<Entry*> selected;
	for (POSITION pos = pList->GetFirstSelectedItemPosition(); pos != nullptr; )
		selected.push_back(&m_entries[m_shown[pList->GetNextSelectedItem(pos)]]);
	// An action for a folder is also for everything in it
	for (Entry& entry : m_entries)
	{
		if (std::find(selected.begin(), selected.end(), &entry) != selected.end())
			continue;
		if (std::any_of(selected.begin(), selected.begin() + pList->GetSelectedCount(), [&](const Entry* pFolder) {
				return (pFolder->left.bFolder || pFolder->right.bFolder) && FolderSync::IsInside(entry.path, pFolder->path); }))
			selected.push_back(&entry);
	}
	if (point == CPoint(-1, -1))
	{
		CRect rc;
		pList->GetItemRect(pList->GetNextItem(-1, LVNI_SELECTED), &rc, LVIR_LABEL);
		pList->ClientToScreen(&rc);
		point = rc.CenterPoint();
	}
	auto isPossible = [&](const Entry& entry, Action action) {
		const bool bWritesLeft = action == Action::CopyLeft || action == Action::DeleteLeft;
		return IsPossible(entry, action) && (action == Action::None || !m_bReadOnly[bWritesLeft ? 0 : 1]);
	};
	const std::pair<Action, String> items[] = { { Action::CopyRight, _("Copy to &Right") }, { Action::CopyLeft, _("Copy to &Left") },
		{ Action::DeleteLeft, _("Delete on L&eft Side") }, { Action::DeleteRight, _("Delete on Ri&ght Side") }, { Action::None, _("Leave &Alone") } };
	CMenu menu;
	menu.CreatePopupMenu();
	for (int i = 0; i < static_cast<int>(std::size(items)); ++i)
	{
		const bool bEnabled = std::any_of(selected.begin(), selected.end(), [&](const Entry* pEntry) { return isPossible(*pEntry, items[i].first); });
		menu.AppendMenu(MF_STRING | (bEnabled ? 0 : MF_GRAYED), i + 1, items[i].second.c_str());
	}
	const int nChosen = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, point.x, point.y, this);
	if (nChosen == 0)
		return;
	for (Entry* pEntry : selected)
	{
		if (!isPossible(*pEntry, items[nChosen - 1].first) || pEntry->bBlocked)
			continue;
		pEntry->action = items[nChosen - 1].first;
		pEntry->reason = Reason::Chosen;
	}
	pList->Invalidate();
	UpdateSummary();
}

void CFolderSyncDlg::OnSync()
{
	if (m_bRunning)
	{
		m_bCancel = true;
		EnableDlgItem(IDC_SYNC_RUN, false);
		return;
	}
	const Summary summary = Summarize(m_entries);
	const bool bRecycle = IsDlgButtonChecked(IDC_SYNC_RECYCLE) == BST_CHECKED;
	const int nLost = summary.replaceLeft + summary.replaceRight + summary.deleteLeft + summary.deleteRight;
	String text, plan;
	GetDlgItemText(IDC_SYNC_SUMMARY, plan);
	strutils::replace(plan, _T("     "), _T("\n"));
	text = _("Synchronize the folders now?") + _T("\n\n") + plan;
	if (nLost > 0)
		text += _T("\n\n") + (bRecycle ? _("Replaced and deleted files go to the Recycle Bin.") : _("Replaced and deleted files are lost for good. They do not go to the Recycle Bin."));
	if (AfxMessageBox(text.c_str(), MB_YESNO | (nLost > 0 ? MB_ICONWARNING | MB_DEFBUTTON2 : MB_ICONQUESTION)) != IDYES)
		return;

	m_bRunning = true;
	m_bCancel = false;
	m_nDone = 0;
	for (const UINT id : { IDC_SYNC_MODE, IDC_SYNC_RECYCLE, IDC_SYNC_SHOWSAME, IDCANCEL })
		EnableDlgItem(id, false);
	GetDlgItem(IDC_SYNC_HINT)->ShowWindow(SW_HIDE);
	auto* pProgress = static_cast<CProgressCtrl*>(GetDlgItem(IDC_SYNC_PROGRESS));
	pProgress->SetRange32(0, static_cast<int>(std::count_if(m_entries.begin(), m_entries.end(), [](const Entry& entry) { return entry.action != Action::None; })));
	pProgress->SetPos(0);
	pProgress->ShowWindow(SW_SHOW);
	SetDlgItemText(IDC_SYNC_RUN, _("&Stop"));
	m_work = m_entries;
	if (m_worker.joinable())
		m_worker.join();
	m_worker = std::thread([this, hWnd = m_hWnd, options = FolderSync::Options{ bRecycle }]() {
		const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
		Run(m_left, m_right, m_work, options, m_bCancel, [&](size_t i) {
			auto* pDone = new Progress{ i, m_work[i].result, m_work[i].error };
			if (!::PostMessage(hWnd, MSG_ENTRY_DONE, 0, reinterpret_cast<LPARAM>(pDone)))
				delete pDone;
		});
		if (SUCCEEDED(hr))
			CoUninitialize();
		// The message queue can be full
		while (!::PostMessage(hWnd, MSG_FINISHED, 0, 0) && ::IsWindow(hWnd))
			Sleep(50);
	});
}

LRESULT CFolderSyncDlg::OnEntryDone(WPARAM, LPARAM lParam)
{
	const std::unique_ptr<Progress> pDone(reinterpret_cast<Progress*>(lParam));
	m_entries[pDone->index].result = pDone->result;
	m_entries[pDone->index].error = pDone->error;
	m_bChanged = m_bChanged || pDone->result == Result::Done;
	static_cast<CProgressCtrl*>(GetDlgItem(IDC_SYNC_PROGRESS))->SetPos(++m_nDone);
	auto* pList = static_cast<CListCtrl*>(GetDlgItem(IDC_SYNC_LIST));
	const auto it = std::lower_bound(m_shown.begin(), m_shown.end(), pDone->index);
	if (it != m_shown.end() && *it == pDone->index)
		pList->Update(static_cast<int>(it - m_shown.begin()));
	return 0;
}

LRESULT CFolderSyncDlg::OnFinished(WPARAM, LPARAM)
{
	m_worker.join();
	m_bRunning = false;
	m_bFinished = true;
	// Messages about single files can be lost when the message queue is full
	m_entries.swap(m_work);
	int nDone = 0, nFailed = 0, nKept = 0, nLeft = 0;
	for (const Entry& entry : m_entries)
	{
		if (entry.action == Action::None)
			continue;
		++(entry.result == Result::Done ? nDone : entry.result == Result::Failed ? nFailed : entry.result == Result::Kept ? nKept : nLeft);
	}
	m_bChanged = m_bChanged || nDone > 0;
	String text = strutils::format_string1(_("Done: %1"), strutils::to_str(nDone));
	if (nFailed > 0)
		text += _T("     ") + strutils::format_string1(_("Not done, see the list: %1"), strutils::to_str(nFailed));
	if (nKept > 0)
		text += _T("     ") + strutils::format_string1(_("Folders kept: %1"), strutils::to_str(nKept));
	if (nLeft > 0)
		text += _T("     ") + strutils::format_string1(_("Stopped before: %1"), strutils::to_str(nLeft));
	SetDlgItemText(IDC_SYNC_SUMMARY, text);
	SetDlgItemText(IDC_SYNC_RUN, _("&Synchronize..."));
	EnableDlgItem(IDC_SYNC_RUN, false);
	EnableDlgItem(IDC_SYNC_SHOWSAME, true);
	EnableDlgItem(IDCANCEL, true);
	GotoDlgCtrl(GetDlgItem(IDCANCEL));
	GetDlgItem(IDC_SYNC_PROGRESS)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_SYNC_LIST)->Invalidate();
	return 0;
}

void CFolderSyncDlg::OnOK()
{
	// The Enter key must not start or close anything
}

void CFolderSyncDlg::OnCancel()
{
	if (m_bRunning)
	{
		m_bCancel = true;
		return;
	}
	CTrDialog::OnCancel();
}
