/**
 * @file  SearchBar.h
 *
 * @brief Slim search and replace bar above the compared text.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include "FindTextHelper.h"
#include <vector>

class CMergeDoc;

class CSearchBar : public CControlBar
{
public:
	/** @brief One place where the text was found. */
	struct Match
	{
		int pane, line, begin, length;
	};

	BOOL Create(CWnd* pParentWnd, CMergeDoc* pDoc, UINT nID);
	/** @brief Show the bar and take the selected text as search text. */
	void Activate(bool bReplace);
	void Hide();
	/** @brief Go to the next or previous match. @return false if the bar is not in use. */
	bool GoTo(bool bNext);
	/** @brief Search again when the text of the files was changed. */
	void UpdateMatches();
	const std::vector<Match>& GetMatches() const { return m_matches; }

	virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz) override;
	virtual void OnUpdateCmdUI(CFrameWnd*, BOOL) override {}
	virtual BOOL PreTranslateMessage(MSG* pMsg) override;

protected:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	afx_msg void OnTextChanged();
	afx_msg void OnTextSelected();
	afx_msg void OnOption();
	afx_msg void OnNext() { GoTo(true); }
	afx_msg void OnPrev() { GoTo(false); }
	afx_msg void OnCloseBar() { Hide(); }
	afx_msg void OnReplace();
	afx_msg void OnReplaceAll();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	DECLARE_MESSAGE_MAP()

private:
	enum Scope { ScopeBoth, ScopeSide, ScopeDiffs, ScopeSelection };
	int Scale(int n) const { return MulDiv(n, m_dpi, 96); }
	unsigned GetFlags() const;
	void Search();
	void SearchLine(int pane, int line, int from, int to, unsigned nFlags, RxNode* pNode);
	void ShowMatch(int nMatch);
	void ShowCount();
	int GetTextWidth(CDC& dc, const CWnd& wnd) const;
	int GetOneRowWidth(int nWidth);
	void Layout();
	void SaveHistory();
	void SetMarker();
	bool ReplaceMatch(const Match& match, CString& error, int& nEndLine, int& nEndChar);
	bool IsActiveControlEdit() const;

	CMergeDoc* m_pDoc = nullptr;
	CComboBox m_text;
	CEdit m_replace;
	CButton m_case, m_word, m_regex, m_prev, m_next, m_close, m_replaceOne, m_replaceAll;
	CComboBox m_scope;
	CStatic m_count, m_labelFind, m_labelReplace;
	CFont m_font;
	CToolTipCtrl m_tips;
	std::vector<Match> m_matches;
	String m_searched;
	int m_nCurrent = -1;
	int m_dpi = 96;
	bool m_bReplace = false;
	bool m_bTooMany = false;
	bool m_bError = false; /**< The text beside the arrows is red */
	bool m_bInvalid = false; /**< The regular expression has a mistake */
	bool m_bWrapOptions = false; /**< The options are in a row of their own */
	CPoint m_selStart{ 0, 0 }, m_selEnd{ 0, 0 };
	int m_selPane = -1;
	uint64_t m_nRevision = 0;
	uint64_t m_nWaitingRevision = 0;
};
