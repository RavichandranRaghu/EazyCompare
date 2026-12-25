/**
 * @file  DiffListBar.cpp
 *
 * @brief List of all differences with review marks and notes.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "DiffListBar.h"
#include "FileOrFolderSelect.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "MergeLineFlags.h"
#include "SessionStore.h"
#include "EazyIcons.h"
#include "DarkModeLib.h"
#include "UniFile.h"
#include "paths.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static constexpr UINT IDC_LIST = 1001;
static constexpr int MAX_ITEMS = 20000;

BEGIN_MESSAGE_MAP(CDiffListBar, CControlBar)
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	ON_WM_CONTEXTMENU()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST, OnItemChanged)
	ON_NOTIFY(NM_CLICK, IDC_LIST, OnClick)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST, OnClick)
END_MESSAGE_MAP()

static uint64_t Hash(const String& text, uint64_t hash = 14695981039346656037ull)
{
	for (tchar_t ch : text)
		hash = (hash ^ static_cast<uint64_t>(ch)) * 1099511628211ull;
	return hash;
}

BOOL CDiffListBar::Create(CWnd* pParentWnd, CMergeDoc* pDoc, UINT nID)
{
	m_pDoc = pDoc;
	m_dwStyle = CBRS_ALIGN_BOTTOM;
	if (!CWnd::Create(AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW)), _T(""), WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, CRect(0, 0, 0, 0), pParentWnd, nID))
		return FALSE;
	NONCLIENTMETRICS ncm{ sizeof ncm };
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
	m_font.CreateFontIndirect(&ncm.lfMessageFont);
	m_list.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER, CRect(0, 0, 10, 10), this, IDC_LIST);
	m_list.SetFont(&m_font);
	m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
	UpdateColors();
	const int dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	int nColumn = 0;
	auto add = [&](const String& name, int width) { m_list.InsertColumn(nColumn++, name.c_str(), LVCFMT_LEFT, MulDiv(width, dpi, 96)); };
	add(_("Done"), 60);
	add(_("Left"), 80);
	if (m_pDoc->m_nBuffers > 2)
		add(_("Middle"), 80);
	add(_("Right"), 80);
	add(_("Kind"), 90);
	add(_("Text"), 460);
	add(_("Note"), 260);
	return TRUE;
}

void CDiffListBar::UpdateColors()
{
	if (m_nDark == (EazyIcons::g_bDark ? 1 : 0))
		return;
	m_nDark = EazyIcons::g_bDark ? 1 : 0;
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	SetWindowTheme(m_list.m_hWnd, m_nDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
	// New check boxes for the theme. They lose their marks.
	m_bFilling = true;
	std::vector<BOOL> marks;
	for (int i = 0; i < m_list.GetItemCount(); ++i)
		marks.push_back(m_list.GetCheck(i));
	m_list.SetExtendedStyle(m_list.GetExtendedStyle() & ~LVS_EX_CHECKBOXES);
	m_list.SetExtendedStyle(m_list.GetExtendedStyle() | LVS_EX_CHECKBOXES);
	if (m_nDark != 0)
		DarkMode::setDarkListViewCheckboxes(m_list.m_hWnd);
	for (int i = 0; i < static_cast<int>(marks.size()); ++i)
		m_list.SetCheck(i, marks[i]);
	m_bFilling = false;
	m_list.SetBkColor(GetSysColor(COLOR_WINDOW));
	m_list.SetTextBkColor(GetSysColor(COLOR_WINDOW));
	m_list.SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
	m_list.Invalidate();
}

CSize CDiffListBar::CalcFixedLayout(BOOL, BOOL)
{
	return CSize(SHRT_MAX, MulDiv(170, CClientDC(this).GetDeviceCaps(LOGPIXELSX), 96));
}

void CDiffListBar::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);
	if (m_list.m_hWnd != nullptr)
		m_list.MoveWindow(0, 1, cx, (std::max)(cy - 1, 0));
}

BOOL CDiffListBar::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(0, 0, rc.right, 1, WindowBorder::GetLineColor());
	return TRUE;
}

String CDiffListBar::GetStorePath() const
{
	String names;
	for (int i = 0; i < m_pDoc->m_nBuffers; ++i)
		names += strutils::makelower(m_pDoc->m_filePaths[i]) + _T("|");
	return paths::ConcatPath(paths::ConcatPath(paths::GetParentPath(SessionStore::GetFolder(SessionStore::Kind::Session)), _T("Reviews")),
		strutils::format(_T("%016llx.txt"), Hash(names)));
}

void CDiffListBar::LoadReviews()
{
	// Notes that are already here are kept, because the files can get a new name
	m_sStorePath = GetStorePath();
	UniMemFile file;
	if (paths::DoesPathExist(m_sStorePath) != paths::IS_EXISTING_FILE || !file.OpenReadOnly(m_sStorePath))
		return;
	file.ReadBom();
	file.SetUnicoding(ucr::UTF8);
	String line;
	bool bLossy = false;
	while (file.ReadString(line, &bLossy))
	{
		const size_t a = line.find('\t'), b = a == String::npos ? a : line.find('\t', a + 1);
		if (b != String::npos)
			m_reviews[line.substr(0, a)] = { line.substr(a + 1, 1) == _T("1"), line.substr(b + 1) };
	}
	file.Close();
}

void CDiffListBar::SaveReviews()
{
	paths::CreateIfNeeded(paths::GetParentPath(m_sStorePath));
	UniStdioFile file;
	if (!file.OpenCreateUtf8(m_sStorePath))
	{
		AfxMessageBox(_("The file cannot be written.").c_str(), MB_ICONEXCLAMATION);
		return;
	}
	for (const auto& [key, review] : m_reviews)
		if (review.bDone || !review.note.empty())
			file.WriteString(key + (review.bDone ? _T("\t1\t") : _T("\t0\t")) + review.note + _T("\n"));
	file.Close();
}

void CDiffListBar::UpdateList()
{
	if (m_hWnd == nullptr || !IsWindowVisible())
		return;
	UpdateColors();
	// The differences do not fit to the text until the files are compared again
	if (m_pDoc->IsEditedAfterRescan() && !m_items.empty())
		return;
	const int nDiffs = (std::min)(static_cast<int>(m_pDoc->m_diffList.GetSize()), MAX_ITEMS);
	uint64_t nState = m_pDoc->m_diffList.GetSize() + static_cast<uint64_t>(m_pDoc->GetView(0, 0)->GetLoadCount()) * 1000003;
	for (int nDiff = 0; nDiff < nDiffs; ++nDiff)
	{
		DIFFRANGE cd;
		if (m_pDoc->m_diffList.GetDiff(nDiff, cd))
			nState = (nState ^ ((static_cast<uint64_t>(cd.dbegin) << 32) + cd.dend)) * 1099511628211ull + static_cast<int>(cd.op);
	}
	for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
		nState = Hash(m_pDoc->m_filePaths[pane], nState * 31 + m_pDoc->m_ptBuf[pane]->m_dwCurrentRevisionNumber * 7 + m_pDoc->m_ptBuf[pane]->GetLineCount());
	if (nState == m_nState)
		return;
	m_nState = nState;
	if (m_sStorePath != GetStorePath())
		LoadReviews();
	m_bFilling = true;
	const int nOldItem = m_list.GetNextItem(-1, LVNI_SELECTED);
	const int nOldTop = m_list.GetTopIndex();
	const String sOldKey = nOldItem >= 0 && nOldItem < static_cast<int>(m_items.size()) ? m_items[nOldItem].key : String();
	m_items.clear();
	std::map<String, int> counts;
	for (int nDiff = 0; nDiff < nDiffs; ++nDiff)
	{
		DIFFRANGE cd;
		if (!m_pDoc->m_diffList.GetDiff(nDiff, cd))
			continue;
		Item item{ nDiff };
		uint64_t hash = 14695981039346656037ull;
		int nPresent = 0;
		for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
		{
			CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[pane].get();
			int nFirst = -1, nLast = -1;
			for (int nLine = cd.dbegin; nLine <= cd.dend && nLine < pBuf->GetLineCount(); ++nLine)
			{
				if ((pBuf->GetLineFlags(nLine) & LF_GHOST) != 0)
					continue;
				nLast = pBuf->ComputeRealLine(nLine) + 1;
				if (nFirst == -1)
					nFirst = nLast;
				const String text(pBuf->GetLineLength(nLine) > 0 ? pBuf->GetLineChars(nLine) : _T(""), pBuf->GetLineLength(nLine));
				hash = Hash(text, hash);
				if (item.text.empty())
					item.text = strutils::trim_ws(text).substr(0, 300);
			}
			hash = Hash(_T("|"), hash);
			nPresent += nFirst != -1 ? 1 : 0;
			item.lines[pane] = nFirst == -1 ? _T("") : nFirst == nLast ? strutils::to_str(nFirst) : strutils::to_str(nFirst) + _T("-") + strutils::to_str(nLast);
		}
		item.key = strutils::format(_T("%016llx"), hash);
		// Differences with the same text have their own marks
		if (const int nSame = counts[item.key]++; nSame > 0)
			item.key += _T("-") + strutils::to_str(nSame);
		item.kind = cd.op == OP_TRIVIAL ? _("Minor") : nPresent == m_pDoc->m_nBuffers ? _("Changed") : _("One side");
		m_items.push_back(std::move(item));
	}
	m_list.SetRedraw(FALSE);
	m_list.DeleteAllItems();
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i)
	{
		const Item& item = m_items[i];
		int nColumn = 1;
		m_list.InsertItem(i, strutils::to_str(i + 1).c_str());
		for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
			m_list.SetItemText(i, nColumn++, item.lines[pane].c_str());
		m_list.SetItemText(i, nColumn++, item.kind.c_str());
		m_list.SetItemText(i, nColumn++, item.text.c_str());
		const auto it = m_reviews.find(item.key);
		if (it != m_reviews.end())
		{
			m_list.SetItemText(i, nColumn, it->second.note.c_str());
			m_list.SetCheck(i, it->second.bDone);
		}
	}
	// Stay at the same place in the list
	const int nCount = static_cast<int>(m_items.size());
	if (nCount > 0 && nOldTop > 0)
	{
		m_list.EnsureVisible(nCount - 1, FALSE);
		m_list.EnsureVisible((std::min)(nOldTop, nCount - 1), FALSE);
	}
	for (int i = 0; i < nCount && !sOldKey.empty(); ++i)
	{
		if (m_items[i].key == sOldKey)
		{
			m_list.SetItemState(i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
			break;
		}
	}
	m_list.SetRedraw(TRUE);
	m_bFilling = false;
}

void CDiffListBar::OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	const auto* pNM = reinterpret_cast<NMLISTVIEW*>(pNMHDR);
	if (m_bFilling || pNM->iItem < 0 || pNM->iItem >= static_cast<int>(m_items.size()))
		return;
	if ((pNM->uChanged & LVIF_STATE) != 0 && ((pNM->uNewState ^ pNM->uOldState) & LVIS_STATEIMAGEMASK) != 0)
	{
		m_reviews[m_items[pNM->iItem].key].bDone = m_list.GetCheck(pNM->iItem) != FALSE;
		SaveReviews();
	}
}

void CDiffListBar::OnClick(NMHDR*, LRESULT* pResult)
{
	*pResult = 0;
	const int nItem = m_list.GetNextItem(-1, LVNI_SELECTED);
	if (nItem < 0 || nItem >= static_cast<int>(m_items.size()))
		return;
	CMergeEditView* pView = m_pDoc->GetActiveMergeView();
	pView->SelectDiff(m_items[nItem].diff, true, false);
}

void CDiffListBar::EditNote(int nItem)
{
	Review& review = m_reviews[m_items[nItem].key];
	String note = review.note;
	if (!SessionStore::AskName(this, _("Note"), _("Note for this difference:"), note, false))
		return;
	for (auto& ch : note)
		if (ch == '\t' || ch == '\r' || ch == '\n')
			ch = ' ';
	review.note = note;
	m_list.SetItemText(nItem, 3 + m_pDoc->m_nBuffers, note.c_str());
	SaveReviews();
}

void CDiffListBar::OnContextMenu(CWnd*, CPoint point)
{
	const int nItem = m_list.GetNextItem(-1, LVNI_SELECTED);
	if (point.x == -1 && point.y == -1)
	{
		// Opened with the keyboard
		CRect rc;
		m_list.GetClientRect(&rc);
		CRect rcItem;
		if (nItem >= 0 && m_list.GetItemRect(nItem, &rcItem, LVIR_BOUNDS))
			rc.top = std::clamp(static_cast<int>(rcItem.bottom), 0, static_cast<int>(rc.bottom));
		point = rc.TopLeft();
		m_list.ClientToScreen(&point);
	}
	enum { CmdNote = 1, CmdReport, CmdClose };
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING | (nItem < 0 ? MF_GRAYED : 0), CmdNote, _("&Note...").c_str());
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING, CmdReport, _("&Save Review Report...").c_str());
	menu.AppendMenu(MF_STRING, CmdClose, _("&Hide Difference List").c_str());
	switch (menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, point.x, point.y, this))
	{
	case CmdNote:
		EditNote(nItem);
		break;
	case CmdReport:
		SaveReport();
		break;
	case CmdClose:
		GetParentFrame()->SendMessage(WM_COMMAND, ID_EAZY_DIFF_LIST);
		break;
	}
}

static String Escape(String text)
{
	strutils::replace(text, _T("&"), _T("&amp;"));
	strutils::replace(text, _T("<"), _T("&lt;"));
	strutils::replace(text, _T(">"), _T("&gt;"));
	return text;
}

void CDiffListBar::SaveReport()
{
	String path = _T("Review.html");
	if (!SelectFile(GetSafeHwnd(), path, false, path.c_str(), _("Save Review Report"), _("Web Pages (*.html)|*.html||"), _T(".html")))
		return;
	UniStdioFile file;
	if (!file.OpenCreateUtf8(path))
	{
		AfxMessageBox(_("The file cannot be written.").c_str(), MB_ICONEXCLAMATION);
		return;
	}
	int nDone = 0;
	String rows;
	for (size_t i = 0; i < m_items.size(); ++i)
	{
		const Item& item = m_items[i];
		const auto it = m_reviews.find(item.key);
		const bool bDone = it != m_reviews.end() && it->second.bDone;
		nDone += bDone ? 1 : 0;
		rows += _T("<tr><td>") + strutils::to_str(i + 1) + _T("</td><td>") + (bDone ? L"\u2713" : L"") + _T("</td>");
		for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
			rows += _T("<td>") + item.lines[pane] + _T("</td>");
		rows += _T("<td>") + Escape(item.kind) + _T("</td><td><code>") + Escape(item.text) + _T("</code></td><td>") +
			(it != m_reviews.end() ? Escape(it->second.note) : String()) + _T("</td></tr>\n");
	}
	String head = _T("<tr><th>#</th><th>") + Escape(_("Done")) + _T("</th><th>") + Escape(_("Left")) + _T("</th>");
	if (m_pDoc->m_nBuffers > 2)
		head += _T("<th>") + Escape(_("Middle")) + _T("</th>");
	head += _T("<th>") + Escape(_("Right")) + _T("</th><th>") + Escape(_("Kind")) + _T("</th><th>") + Escape(_("Text")) + _T("</th><th>") + Escape(_("Note")) + _T("</th></tr>\n");
	String files;
	for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
		files += _T("<div>") + Escape(m_pDoc->m_filePaths[pane]) + _T("</div>");
	const bool bWritten = file.WriteString(_T("<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>") + Escape(_("Review Report")) +
		_T("</title><style>body{font:10pt 'Segoe UI',sans-serif;margin:24px}table{border-collapse:collapse;margin-top:16px}td,th{padding:4px 10px;border-bottom:1px solid #ddd;text-align:left;vertical-align:top}code{font:9pt Consolas,monospace}</style></head><body><h1>") +
		Escape(_("Review Report")) + _T("</h1>") + files + _T("<p>") + Escape(strutils::format_string2(_("%1 of %2 differences are done."), strutils::to_str(nDone), strutils::to_str(m_items.size()))) +
		_T("</p><table>") + head + rows + _T("</table></body></html>\n"));
	file.Close();
	if (!bWritten)
	{
		AfxMessageBox(_("The file cannot be written.").c_str(), MB_ICONEXCLAMATION);
		return;
	}
	ShellExecute(m_hWnd, _T("open"), path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
