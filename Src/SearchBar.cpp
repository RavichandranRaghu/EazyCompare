/**
 * @file  SearchBar.cpp
 *
 * @brief Slim search and replace bar above the compared text.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "SearchBar.h"
#include "DarkModeLib.h"
#include "EazyIcons.h"
#include "FindTextHelper.h"
#include "ccrystaltextmarkers.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "MergeLineFlags.h"
#include "Merge.h"
#include "OptionsMgr.h"
#include "WindowBorder.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
constexpr UINT BAR_TEXT = 1001, BAR_REPLACE = 1002, BAR_CASE = 1003, BAR_WORD = 1004, BAR_REGEX = 1005, BAR_PREV = 1006,
	BAR_NEXT = 1007, BAR_CLOSE = 1008, BAR_ONE = 1009, BAR_ALL = 1010, BAR_SCOPE = 1011;
constexpr UINT_PTR TIMER_SEARCH = 1;
constexpr size_t MAX_MATCHES = 100000;
constexpr int MAX_HISTORY = 15;
const tchar_t MarkerKey[] = _T("EDITOR_MARKER");
const tchar_t Section[] = _T("Search");

/** @brief Background of the bar. The dark labels always have the color of dark windows. */
COLORREF GetBarColor()
{
	return DarkMode::isEnabled() ? DarkMode::getDlgBackgroundColor() : GetSysColor(COLOR_3DFACE);
}
}

BEGIN_MESSAGE_MAP(CSearchBar, CControlBar)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_WM_CTLCOLOR()
	ON_CBN_EDITCHANGE(BAR_TEXT, OnTextChanged)
	ON_CBN_SELENDOK(BAR_TEXT, OnTextSelected)
	ON_CBN_SELCHANGE(BAR_SCOPE, OnOption)
	ON_BN_CLICKED(BAR_CASE, OnOption)
	ON_BN_CLICKED(BAR_WORD, OnOption)
	ON_BN_CLICKED(BAR_REGEX, OnOption)
	ON_BN_CLICKED(BAR_NEXT, OnNext)
	ON_BN_CLICKED(BAR_PREV, OnPrev)
	ON_BN_CLICKED(BAR_CLOSE, OnCloseBar)
	ON_BN_CLICKED(BAR_ONE, OnReplace)
	ON_BN_CLICKED(BAR_ALL, OnReplaceAll)
END_MESSAGE_MAP()

BOOL CSearchBar::Create(CWnd* pParentWnd, CMergeDoc* pDoc, UINT nID)
{
	m_pDoc = pDoc;
	m_dwStyle = CBRS_ALIGN_TOP;
	const CString className = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW));
	if (!CWnd::Create(className, _T(""), WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), pParentWnd, nID))
		return FALSE;
	m_dpi = CClientDC(this).GetDeviceCaps(LOGPIXELSX);
	NONCLIENTMETRICS ncm{ sizeof ncm };
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
	m_font.CreateFontIndirect(&ncm.lfMessageFont);

	const CRect rc(0, 0, 10, 10);
	const DWORD base = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
	m_labelFind.Create(_("Find").c_str(), WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, rc, this);
	m_text.Create(base | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL, CRect(0, 0, 10, Scale(300)), this, BAR_TEXT);
	m_prev.Create(L"\u25B2", base | BS_PUSHBUTTON, rc, this, BAR_PREV);
	m_next.Create(L"\u25BC", base | BS_PUSHBUTTON, rc, this, BAR_NEXT);
	m_count.Create(_T(""), WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE | SS_ENDELLIPSIS, rc, this);
	m_case.Create(_("Match case").c_str(), base | BS_AUTOCHECKBOX, rc, this, BAR_CASE);
	m_word.Create(_("Whole word").c_str(), base | BS_AUTOCHECKBOX, rc, this, BAR_WORD);
	m_regex.Create(_("Regular expression").c_str(), base | BS_AUTOCHECKBOX, rc, this, BAR_REGEX);
	m_scope.Create(base | CBS_DROPDOWNLIST, CRect(0, 0, 10, Scale(200)), this, BAR_SCOPE);
	m_close.Create(L"\u2715", base | BS_PUSHBUTTON | BS_FLAT, rc, this, BAR_CLOSE);
	m_labelReplace.Create(_("Replace with").c_str(), WS_CHILD | SS_CENTERIMAGE, rc, this);
	m_replace.CreateEx(WS_EX_CLIENTEDGE, _T("EDIT"), _T(""), WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, rc, this, BAR_REPLACE);
	m_replaceOne.Create(_("Replace").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, rc, this, BAR_ONE);
	m_replaceAll.Create(_("Replace All").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, rc, this, BAR_ALL);
	for (CWnd* pWnd = GetWindow(GW_CHILD); pWnd != nullptr; pWnd = pWnd->GetNextWindow())
		pWnd->SetFont(&m_font);
	for (const String& text : { _("All sides"), _("Side in use"), _("Differences only"), _("Selection") })
		m_scope.AddString(text.c_str());

	CWinApp* pApp = AfxGetApp();
	const unsigned nFlags = pApp->GetProfileInt(Section, _T("Flags"), 0);
	m_case.SetCheck((nFlags & FIND_MATCH_CASE) != 0);
	m_word.SetCheck((nFlags & FIND_WHOLE_WORD) != 0);
	m_regex.SetCheck((nFlags & FIND_REGEXP) != 0);
	m_scope.SetCurSel(std::clamp(static_cast<int>(pApp->GetProfileInt(Section, _T("Scope"), ScopeBoth)), 0, static_cast<int>(ScopeDiffs)));
	for (int i = 0; i < MAX_HISTORY; ++i)
	{
		const CString text = pApp->GetProfileString(Section, strutils::format(_T("Text%d"), i).c_str());
		if (!text.IsEmpty())
			m_text.AddString(text);
	}
	m_tips.Create(this);
	m_tips.AddTool(&m_prev, _("Previous match (Shift+F3)").c_str());
	m_tips.AddTool(&m_next, _("Next match (F3)").c_str());
	m_tips.AddTool(&m_close, _("Close (Esc)").c_str());
	// Dark controls from the start, not only after the theme was changed
	DarkMode::setWindowCtlColorSubclass(m_hWnd);
	DarkMode::setChildCtrlsSubclassAndThemeEx(m_hWnd, true, true);
	return TRUE;
}

CSize CSearchBar::CalcFixedLayout(BOOL, BOOL)
{
	// The overview beside this bar needs a part of the width
	CRect rc;
	GetParentFrame()->GetClientRect(&rc);
	const int nWidth = rc.Width() - Scale(60);
	m_bWrapOptions = m_text.m_hWnd != nullptr && GetOneRowWidth(nWidth) > nWidth;
	return CSize(SHRT_MAX, Scale(32 + (m_bWrapOptions ? 28 : 0) + (m_bReplace ? 28 : 0)));
}

int CSearchBar::GetTextWidth(CDC& dc, const CWnd& wnd) const
{
	CString text;
	wnd.GetWindowText(text);
	return static_cast<int>(dc.GetTextExtent(text).cx);
}

/** @brief Width that is needed to show the search text and all options in one row. */
int CSearchBar::GetOneRowWidth(int nWidth)
{
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	const int gap = Scale(6);
	int x = Scale(12) + (std::max)(GetTextWidth(dc, m_labelFind), m_bReplace ? GetTextWidth(dc, m_labelReplace) : 0);
	x += std::clamp(nWidth / 4, Scale(140), Scale(360)) + gap + 2 * Scale(28) + gap + Scale(140) + gap;
	for (const CButton* pButton : { &m_case, &m_word, &m_regex })
		x += GetTextWidth(dc, *pButton) + Scale(24) + gap;
	dc.SelectObject(pOldFont);
	return x + Scale(130) + Scale(34);
}

void CSearchBar::Layout()
{
	if (m_text.m_hWnd == nullptr)
		return;
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(&m_font);
	auto textWidth = [&](const CWnd& wnd) { return GetTextWidth(dc, wnd); };
	CRect rc;
	GetClientRect(&rc);
	const int top = Scale(5), height = Scale(23), gap = Scale(6);
	const int label = (std::max)(textWidth(m_labelFind), m_bReplace ? textWidth(m_labelReplace) : 0) + Scale(4);
	const int xText = Scale(8) + label;
	const int widthText = std::clamp(static_cast<int>(rc.Width()) / 4, Scale(140), Scale(360));
	int x = xText;
	WindowBorder::MoveControl(m_labelFind, Scale(8), top, label, height);
	WindowBorder::MoveControl(m_text, x, top, widthText, Scale(300));
	x += widthText + gap;
	for (CButton* pButton : { &m_prev, &m_next })
	{
		WindowBorder::MoveControl(*pButton, x, top, Scale(26), height);
		x += Scale(26) + Scale(2);
	}
	x += gap;
	const int widthCount = Scale(140);
	WindowBorder::MoveControl(m_count, x, top, widthCount, height);
	x += widthCount + gap;
	const int right = rc.right - (m_bWrapOptions ? Scale(4) : Scale(34));
	const int topOptions = m_bWrapOptions ? top + Scale(28) : top;
	if (m_bWrapOptions)
		x = Scale(8);
	for (CButton* pButton : { &m_case, &m_word, &m_regex })
	{
		const int width = textWidth(*pButton) + Scale(24);
		pButton->ShowWindow(x + width <= right ? SW_SHOW : SW_HIDE);
		WindowBorder::MoveControl(*pButton, x, topOptions, width, height);
		x += width + gap;
	}
	const int widthScope = Scale(130);
	m_scope.ShowWindow(x + widthScope <= right ? SW_SHOW : SW_HIDE);
	WindowBorder::MoveControl(m_scope, x, topOptions, widthScope, Scale(200));
	WindowBorder::MoveControl(m_close, rc.right - Scale(30), top, Scale(24), height);
	const int top2 = topOptions + Scale(28), show = m_bReplace ? SW_SHOW : SW_HIDE;
	WindowBorder::MoveControl(m_labelReplace, Scale(8), top2, label, height);
	WindowBorder::MoveControl(m_replace, xText, top2, widthText, height);
	x = xText + widthText + gap;
	for (CButton* pButton : { &m_replaceOne, &m_replaceAll })
	{
		const int width = textWidth(*pButton) + Scale(22);
		WindowBorder::MoveControl(*pButton, x, top2, width, height);
		x += width + gap;
	}
	for (CWnd* pWnd : std::initializer_list<CWnd*>{ &m_labelReplace, &m_replace, &m_replaceOne, &m_replaceAll })
		pWnd->ShowWindow(show);
	dc.SelectObject(pOldFont);
}

void CSearchBar::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);
	Layout();
}

BOOL CSearchBar::OnEraseBkgnd(CDC* pDC)
{
	// Also used by the dark buttons and check boxes, which draw this background below themselves
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, GetBarColor());
	return TRUE;
}

void CSearchBar::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);
	dc.FillSolidRect(&rc, GetBarColor());
	dc.FillSolidRect(0, rc.bottom - 1, rc.right, 1, WindowBorder::GetLineColor());
}

HBRUSH CSearchBar::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	const HBRUSH hBrush = __super::OnCtlColor(pDC, pWnd, nCtlColor);
	if (pWnd == &m_count && m_bError)
	{
		pDC->SetBkMode(TRANSPARENT);
		pDC->SetTextColor(EazyIcons::g_bDark ? RGB(255, 138, 138) : RGB(208, 0, 0));
	}
	return hBrush;
}

void CSearchBar::Activate(bool bReplace)
{
	CMergeEditView* pView = m_pDoc->GetActiveMergeView();
	auto [ptStart, ptEnd] = pView->GetSelection();
	if (ptStart != ptEnd && ptStart.y == ptEnd.y)
	{
		CString text;
		pView->GetText(ptStart, ptEnd, text);
		m_text.SetWindowText(text);
	}
	else if (ptStart != ptEnd)
	{
		// Several lines are selected: search inside them
		m_selPane = pView->m_nThisPane;
		m_selStart = CPoint(ptStart.x, ptStart.y);
		m_selEnd = CPoint(ptEnd.x, ptEnd.y);
		m_scope.SetCurSel(ScopeSelection);
	}
	if (m_scope.GetCurSel() == ScopeSelection && m_selPane == -1)
		m_scope.SetCurSel(ScopeBoth);
	m_bReplace = bReplace;
	CFrameWnd* pFrame = GetParentFrame();
	pFrame->ShowControlBar(this, TRUE, FALSE);
	pFrame->RecalcLayout();
	Layout();
	Invalidate();
	m_text.SetFocus();
	m_text.SetEditSel(0, -1);
	Search();
}

void CSearchBar::Hide()
{
	KillTimer(TIMER_SEARCH);
	SaveHistory();
	m_matches.clear();
	m_searched.clear();
	m_nCurrent = -1;
	m_selPane = -1;
	theApp.GetMainMarkers()->DeleteMarker(MarkerKey);
	theApp.GetMainMarkers()->UpdateViews();
	GetParentFrame()->ShowControlBar(this, FALSE, FALSE);
	m_pDoc->GetActiveMergeView()->RepaintLocationPane();
	m_pDoc->GetActiveMergeView()->SetFocus();
}

void CSearchBar::SaveHistory()
{
	CString text;
	m_text.GetWindowText(text);
	CWinApp* pApp = AfxGetApp();
	pApp->WriteProfileInt(Section, _T("Flags"), GetFlags());
	if (m_scope.GetCurSel() != ScopeSelection)
		pApp->WriteProfileInt(Section, _T("Scope"), m_scope.GetCurSel());
	if (text.IsEmpty())
		return;
	const int nOld = m_text.FindStringExact(-1, text);
	if (nOld == 0)
		return;
	if (nOld > 0)
		m_text.DeleteString(nOld);
	const DWORD dwSel = m_text.GetEditSel();
	m_text.InsertString(0, text);
	m_text.SetWindowText(text);
	m_text.SetEditSel(LOWORD(dwSel), HIWORD(dwSel));
	while (m_text.GetCount() > MAX_HISTORY)
		m_text.DeleteString(m_text.GetCount() - 1);
	for (int i = 0; i < m_text.GetCount(); ++i)
	{
		CString item;
		m_text.GetLBText(i, item);
		pApp->WriteProfileString(Section, strutils::format(_T("Text%d"), i).c_str(), item);
	}
}

unsigned CSearchBar::GetFlags() const
{
	return (m_case.GetCheck() ? FIND_MATCH_CASE : 0) | (m_word.GetCheck() ? FIND_WHOLE_WORD : 0) |
		(m_regex.GetCheck() ? FIND_REGEXP : 0) | FIND_NO_WRAP;
}

void CSearchBar::OnTextChanged()
{
	SetTimer(TIMER_SEARCH, 200, nullptr);
}

void CSearchBar::OnTextSelected()
{
	CString text;
	const int nSel = m_text.GetCurSel();
	if (nSel >= 0)
	{
		m_text.GetLBText(nSel, text);
		m_text.SetWindowText(text);
	}
	Search();
}

void CSearchBar::OnOption()
{
	if (m_scope.GetCurSel() == ScopeSelection)
	{
		CMergeEditView* pView = m_pDoc->GetActiveMergeView();
		auto [ptStart, ptEnd] = pView->GetSelection();
		if (m_selPane == -1 || ptStart.y != ptEnd.y)
		{
			m_selPane = pView->m_nThisPane;
			m_selStart = CPoint(ptStart.x, ptStart.y);
			m_selEnd = CPoint(ptEnd.x, ptEnd.y);
		}
	}
	Search();
}

void CSearchBar::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TIMER_SEARCH)
	{
		KillTimer(TIMER_SEARCH);
		Search();
	}
	else
	{
		__super::OnTimer(nIDEvent);
	}
}

void CSearchBar::OnDestroy()
{
	// The other windows show this highlight too
	if (!m_searched.empty())
		theApp.GetMainMarkers()->DeleteMarker(MarkerKey);
	__super::OnDestroy();
}

/** @param [in] pNode The regular expression, or nullptr to search for plain text. */
void CSearchBar::SearchLine(int pane, int line, int from, int to, unsigned nFlags, RxNode* pNode)
{
	const CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[pane].get();
	const int nLength = (std::min)(pBuf->GetLineLength(line), to);
	if (nLength <= 0 || (pBuf->GetLineFlags(line) & (LF_GHOST | LF_INVISIBLE)) != 0)
		return;
	const tchar_t* pszLine = pBuf->GetLineChars(line);
	for (int nPos = from; nPos < nLength; )
	{
		int nMatchLength = 0;
		ptrdiff_t nFound = -1;
		if (pNode == nullptr)
		{
			RxNode* pUnused = nullptr;
			nFound = FindStringHelper(pszLine, nLength, pszLine + nPos, m_searched.c_str(), nFlags, nMatchLength, pUnused, nullptr);
		}
		else if (m_searched[0] != '^' || nPos == 0)
		{
			RxMatchRes matches;
			if (RxExec(pNode, pszLine, nLength, pszLine + nPos, &matches))
			{
				nFound = matches.Open[0];
				nMatchLength = static_cast<int>(matches.Close[0] - matches.Open[0]);
			}
		}
		if (nFound < 0)
			break;
		const int nBegin = static_cast<int>(nFound);
		if (nMatchLength > 0 && nBegin + nMatchLength <= nLength)
			m_matches.push_back({ pane, line, nBegin, nMatchLength });
		if (m_matches.size() >= MAX_MATCHES)
			return;
		nPos = nBegin + (std::max)(nMatchLength, 1);
	}
}

static uint64_t GetRevision(CMergeDoc* pDoc)
{
	uint64_t nRevision = pDoc->GetView(0, 0)->GetLoadCount();
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
		// The buffer itself counts too, because the sides can be swapped
		nRevision = ((nRevision * 1000003 + reinterpret_cast<uintptr_t>(pDoc->m_ptBuf[pane].get())) * 1000003 + pDoc->m_ptBuf[pane]->m_dwCurrentRevisionNumber) * 1000003 + pDoc->m_ptBuf[pane]->GetLineCount();
	return nRevision;
}

void CSearchBar::Search()
{
	CString text;
	m_text.GetWindowText(text);
	m_searched = text;
	m_matches.clear();
	m_nCurrent = -1;
	m_bTooMany = false;
	m_nRevision = m_nWaitingRevision = GetRevision(m_pDoc);
	const unsigned nFlags = GetFlags();
	const bool bRegex = (nFlags & FIND_REGEXP) != 0 && !m_searched.empty();
	RxNode* pNode = bRegex ? RxCompile(m_searched.c_str(), (nFlags & FIND_MATCH_CASE) != 0 ? RX_CASE : 0) : nullptr;
	m_bInvalid = bRegex && pNode == nullptr;
	if (!m_searched.empty() && !m_bInvalid)
	{
		const int nScope = m_scope.GetCurSel();
		const int nActive = m_pDoc->GetLastActivePane();
		const int nLines = m_pDoc->m_ptBuf[0]->GetLineCount();
		for (int line = 0; line < nLines && m_matches.size() < MAX_MATCHES; ++line)
		{
			if (nScope == ScopeDiffs && m_pDoc->m_diffList.LineToDiff(line) == -1)
				continue;
			for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
			{
				if (line >= m_pDoc->m_ptBuf[pane]->GetLineCount())
					continue;
				int from = 0, to = INT_MAX;
				if (nScope == ScopeSide && pane != nActive)
					continue;
				if (nScope == ScopeSelection)
				{
					if (pane != m_selPane || line < m_selStart.y || line > m_selEnd.y)
						continue;
					from = line == m_selStart.y ? m_selStart.x : 0;
					to = line == m_selEnd.y ? m_selEnd.x : INT_MAX;
				}
				SearchLine(pane, line, from, to, nFlags, pNode);
			}
		}
		m_bTooMany = m_matches.size() >= MAX_MATCHES;
	}
	RxFree(pNode);
	SetMarker();
	ShowCount();
	m_pDoc->GetActiveMergeView()->RepaintLocationPane();
}

/** @brief Highlight all matches in the text. */
void CSearchBar::SetMarker()
{
	CCrystalTextMarkers* pMarkers = theApp.GetMainMarkers();
	if (m_searched.empty() || m_bInvalid)
		pMarkers->DeleteMarker(MarkerKey);
	else
		pMarkers->SetMarker(MarkerKey, m_searched.c_str(), GetFlags(), COLORINDEX_MARKERBKGND0, false);
	pMarkers->UpdateViews();
}

void CSearchBar::ShowCount()
{
	String text;
	if (m_searched.empty())
		text = _T("");
	else if (m_bInvalid)
		text = _("Invalid expression");
	else if (m_matches.empty())
		text = _("Not found");
	else if (m_nCurrent >= 0)
		text = strutils::format_string2(_("%1 of %2"), strutils::to_str(m_nCurrent + 1), strutils::to_str(m_matches.size())) + (m_bTooMany ? _T("+") : _T(""));
	else
		text = strutils::format_string1(_("%1 found"), strutils::to_str(m_matches.size()) + (m_bTooMany ? _T("+") : _T("")));
	m_bError = m_matches.empty() && !m_searched.empty();
	m_count.SetWindowText(text.c_str());
	m_count.Invalidate();
}

void CSearchBar::UpdateMatches()
{
	if (m_hWnd == nullptr || !IsWindowVisible() || m_searched.empty())
		return;
	// Wait until the typing stops, because a search in large files takes time
	const uint64_t nRevision = GetRevision(m_pDoc);
	if (nRevision != m_nRevision && nRevision != m_nWaitingRevision)
	{
		m_nWaitingRevision = nRevision;
		SetTimer(TIMER_SEARCH, 200, nullptr);
	}
}

void CSearchBar::ShowMatch(int nMatch)
{
	m_nCurrent = nMatch;
	const Match& match = m_matches[nMatch];
	CMergeEditView* pView = m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, match.pane);
	const HWND hFocus = ::GetFocus();
	const bool bFocusHere = hFocus != nullptr && ::IsChild(m_hWnd, hFocus);
	m_pDoc->SetLastActivePane(match.pane);
	if (bFocusHere)
		pView->SetActivePane();
	else
		pView->SetFocus();
	const CEPoint ptStart(match.begin, match.line), ptEnd(match.begin + match.length, match.line);
	pView->GoToChar(match.line, match.begin);
	pView->SetCursorPos(ptEnd);
	pView->SetSelection(ptStart, ptEnd);
	pView->EnsureVisible(ptStart, ptEnd);
	// The change to another side takes the keyboard away from this bar
	if (bFocusHere && ::GetFocus() != hFocus)
		::SetFocus(hFocus);
	ShowCount();
}

bool CSearchBar::GoTo(bool bNext)
{
	if (m_hWnd == nullptr || !IsWindowVisible())
		return false;
	CString text;
	m_text.GetWindowText(text);
	KillTimer(TIMER_SEARCH);
	if (m_searched != static_cast<LPCTSTR>(text) || GetRevision(m_pDoc) != m_nRevision)
		Search();
	if (m_searched.empty())
		return false;
	if (m_matches.empty())
	{
		MessageBeep(MB_ICONASTERISK);
		return true;
	}
	SaveHistory();
	// Start at the cursor of the side in use
	const int pane = m_pDoc->GetLastActivePane();
	CMergeEditView* pView = m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, pane);
	auto [ptStart, ptEnd] = pView->GetSelection();
	const int nCount = static_cast<int>(m_matches.size());
	auto isBefore = [&](const Match& match, const CEPoint& pt, bool bOrEqual) {
		if (match.line != pt.y)
			return match.line < pt.y;
		if (match.pane != pane)
			return match.pane < pane;
		return bOrEqual ? match.begin <= pt.x : match.begin < pt.x;
	};
	int nMatch;
	if (bNext)
	{
		const bool bSelected = ptStart != ptEnd;
		nMatch = static_cast<int>(std::partition_point(m_matches.begin(), m_matches.end(),
			[&](const Match& match) { return isBefore(match, ptStart, bSelected); }) - m_matches.begin());
		if (nMatch >= nCount)
			nMatch = 0;
	}
	else
	{
		nMatch = static_cast<int>(std::partition_point(m_matches.begin(), m_matches.end(),
			[&](const Match& match) { return isBefore(match, ptStart, false); }) - m_matches.begin()) - 1;
		if (nMatch < 0)
			nMatch = nCount - 1;
	}
	ShowMatch(nMatch);
	return true;
}

/** @brief Replace one match. The caller keeps the undo group. */
bool CSearchBar::ReplaceMatch(const Match& match, CString& error, int& nEndLine, int& nEndChar)
{
	CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[match.pane].get();
	CMergeEditView* pView = m_pDoc->GetView(0, match.pane);
	CString replacement;
	m_replace.GetWindowText(replacement);
	String text = replacement;
	if (m_regex.GetCheck())
	{
		// Insert the groups of the match, such as \\1
		const String line(pBuf->GetLineChars(match.line), pBuf->GetLineLength(match.line));
		RxNode* pNode = nullptr;
		RxMatchRes matches;
		int nLength = 0;
		const ptrdiff_t nFound = FindStringHelper(line.c_str(), line.length(), line.c_str() + match.begin, m_searched.c_str(), GetFlags(), nLength, pNode, &matches);
		RxFree(pNode);
		if (nFound != match.begin)
			return false;
		tchar_t* pszNew = nullptr;
		int nNewLength = 0;
		if (RxReplace(replacement, line.c_str(), static_cast<int>(line.length()), matches, &pszNew, &nNewLength) != 0)
		{
			error = _("The replacement text is not valid.").c_str();
			return false;
		}
		text = pszNew != nullptr ? String(pszNew, nNewLength) : String();
		free(pszNew);
	}
	nEndLine = match.line;
	nEndChar = match.begin;
	pBuf->DeleteText(pView, match.line, match.begin, match.line, match.begin + match.length, CE_ACTION_REPLACE);
	if (!text.empty())
		pBuf->InsertText(pView, match.line, match.begin, text.c_str(), text.length(), nEndLine, nEndChar, CE_ACTION_REPLACE);
	// The end of the searched lines moves with the text
	if (match.pane == m_selPane && match.line <= m_selEnd.y)
	{
		if (match.line == m_selEnd.y)
			m_selEnd.x += nEndChar - match.begin - match.length;
		m_selEnd.y += nEndLine - match.line;
	}
	return true;
}

void CSearchBar::OnReplace()
{
	CString searched;
	m_text.GetWindowText(searched);
	KillTimer(TIMER_SEARCH);
	if (m_searched != static_cast<LPCTSTR>(searched) || GetRevision(m_pDoc) != m_nRevision)
		Search();
	if (m_nCurrent < 0 || m_nCurrent >= static_cast<int>(m_matches.size()))
	{
		GoTo(true);
		return;
	}
	const Match match = m_matches[m_nCurrent];
	CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[match.pane].get();
	if (pBuf->GetReadOnly())
	{
		MessageBeep(MB_ICONEXCLAMATION);
		return;
	}
	CString error;
	int nEndLine = 0, nEndChar = 0;
	pBuf->BeginUndoGroup();
	const bool bReplaced = ReplaceMatch(match, error, nEndLine, nEndChar);
	pBuf->FlushUndoGroup(bReplaced ? m_pDoc->GetView(0, match.pane) : nullptr);
	if (!error.IsEmpty())
		AfxMessageBox(error, MB_ICONEXCLAMATION);
	if (!bReplaced)
		return;
	// Go on after the new text, which can contain the searched text again
	m_pDoc->SetLastActivePane(match.pane);
	m_pDoc->GetView(m_pDoc->GetActiveMergeView()->m_nThisGroup, match.pane)->GoToChar(nEndLine, nEndChar);
	m_pDoc->UpdateHeaderPath(match.pane);
	m_pDoc->FlushAndRescan(true);
	Search();
	if (!m_matches.empty())
		GoTo(true);
}

void CSearchBar::OnReplaceAll()
{
	Search();
	if (m_matches.empty())
		return;
	SaveHistory();
	CWaitCursor wait;
	CString error;
	int nReplaced = 0;
	bool bReadOnly = false;
	const auto matches = m_matches;
	const bool bTooMany = m_bTooMany;
	for (int pane = 0; pane < m_pDoc->m_nBuffers; ++pane)
	{
		CDiffTextBuffer* pBuf = m_pDoc->m_ptBuf[pane].get();
		if (std::none_of(matches.begin(), matches.end(), [pane](const Match& match) { return match.pane == pane; }))
			continue;
		if (pBuf->GetReadOnly())
		{
			bReadOnly = true;
			continue;
		}
		const int nBefore = nReplaced;
		int nEndLine = 0, nEndChar = 0;
		pBuf->BeginUndoGroup();
		// From the end so that the earlier positions stay valid
		for (auto it = matches.rbegin(); it != matches.rend() && error.IsEmpty(); ++it)
			if (it->pane == pane && ReplaceMatch(*it, error, nEndLine, nEndChar))
				++nReplaced;
		pBuf->FlushUndoGroup(nReplaced > nBefore ? m_pDoc->GetView(0, pane) : nullptr);
		m_pDoc->UpdateHeaderPath(pane);
	}
	if (nReplaced > 0)
		m_pDoc->FlushAndRescan(true);
	Search();
	if (!error.IsEmpty())
		AfxMessageBox(error, MB_ICONEXCLAMATION);
	String text = strutils::format_string1(_("%1 replaced"), strutils::to_str(nReplaced));
	if (bReadOnly)
		text += _T(" (") + _("Read-Only") + _T(")");
	if (bTooMany && !m_matches.empty())
		text += _T(", ") + strutils::format_string1(_("%1 found"), strutils::to_str(m_matches.size()) + (m_bTooMany ? _T("+") : _T("")));
	m_bError = nReplaced == 0;
	m_count.SetWindowText(text.c_str());
	m_count.Invalidate();
}

bool CSearchBar::IsActiveControlEdit() const
{
	const HWND hFocus = ::GetFocus();
	tchar_t name[16]{};
	return hFocus != nullptr && ::IsChild(m_hWnd, hFocus) && ::GetClassName(hFocus, name, 16) > 0 && _tcsicmp(name, _T("EDIT")) == 0;
}

BOOL CSearchBar::PreTranslateMessage(MSG* pMsg)
{
	if (m_tips.m_hWnd != nullptr)
		m_tips.RelayEvent(pMsg);
	if (pMsg->message == WM_KEYDOWN)
	{
		// AltGr is Ctrl+Alt and writes letters
		const bool bControl = (GetKeyState(VK_CONTROL) & 0x8000) != 0 && (GetKeyState(VK_MENU) & 0x8000) == 0;
		const bool bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
		switch (pMsg->wParam)
		{
		case VK_ESCAPE:
			if (m_text.GetDroppedState())
				break;
			Hide();
			return TRUE;
		case VK_RETURN:
			if (pMsg->hwnd == m_replace.m_hWnd)
			{
				OnReplace();
				return TRUE;
			}
			if (IsActiveControlEdit() && !m_text.GetDroppedState())
			{
				GoTo(!bShift);
				return TRUE;
			}
			break;
		case VK_TAB:
			if (!bControl)
			{
				if (CWnd* pNext = GetNextDlgTabItem(GetFocus(), bShift))
					pNext->SetFocus();
				return TRUE;
			}
			break;
		}
		// The usual editing keys belong to the text box, not to the compared text
		if (IsActiveControlEdit())
		{
			UINT nMessage = 0;
			if (bControl && !bShift)
			{
				switch (pMsg->wParam)
				{
				case 'A': ::SendMessage(pMsg->hwnd, EM_SETSEL, 0, -1); return TRUE;
				case 'C': case VK_INSERT: nMessage = WM_COPY; break;
				case 'X': nMessage = WM_CUT; break;
				case 'V': nMessage = WM_PASTE; break;
				case 'Z': nMessage = WM_UNDO; break;
				case 'Y': return TRUE; // would change the compared text
				}
			}
			else if (bControl && pMsg->wParam == 'Z')
			{
				return TRUE;
			}
			else if (bShift && !bControl)
			{
				if (pMsg->wParam == VK_DELETE)
					nMessage = WM_CUT;
				else if (pMsg->wParam == VK_INSERT)
					nMessage = WM_PASTE;
			}
			if (nMessage != 0)
			{
				::SendMessage(pMsg->hwnd, nMessage, 0, 0);
				return TRUE;
			}
		}
	}
	return __super::PreTranslateMessage(pMsg);
}
