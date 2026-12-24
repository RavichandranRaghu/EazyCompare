/**
 * @file  NavigateButtons.h
 *
 * @brief Small buttons below the vertical scroll bar: previous, what to go to, next.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"

class CNavigateButtons : public CWnd
{
public:
	BOOL Create(CWnd* pParentWnd);
	/** @brief Height of all buttons together. */
	int GetHeight() const;

private:
	enum Button { Previous, Target, Next, ButtonCount };

	int HitTest(CPoint point) const;
	CRect GetButtonRect(int nButton) const;
	void Run(int nButton);
	void ShowTargetMenu();
	static String GetTargetName(int nTarget);
	String GetTipText(int nButton) const;

	BOOL PreTranslateMessage(MSG* pMsg) override;
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
	afx_msg BOOL OnTipText(UINT nID, NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()

	CToolTipCtrl m_tip;
	int m_nHot = -1;
};
