/**
 * @file  SessionListPopup.h
 *
 * @brief List under the Sessions button: new, saved and recent comparisons.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include <vector>

class CMainFrame;

/** @brief Small window with a tree. It closes itself when an item is opened or another window gets the focus. */
class CSessionListPopup : public CWnd
{
public:
	/** @brief Show the list below a toolbar button. @param [in] rcButton Button in screen coordinates. */
	static void Show(CMainFrame* pMainFrame, const CRect& rcButton);

private:
	struct Item
	{
		UINT command = 0;  /**< Menu command of a new comparison */
		String session;    /**< Project file of a saved session */
		String location;
		String recent;     /**< Parameters of a recent comparison */
	};

	explicit CSessionListPopup(CMainFrame* pMainFrame) : m_pMainFrame(pMainFrame) {}
	bool CreateAt(const CRect& rcButton);
	HTREEITEM Add(HTREEITEM hParent, int icon, const String& text, const Item& item);
	HTREEITEM AddGroup(HTREEITEM hParent, int icon, const String& text);
	void Fill();
	void Open(HTREEITEM hItem);
	int Scale(int n) const { return MulDiv(n, m_dpi, 96); }

	BOOL PreTranslateMessage(MSG* pMsg) override;
	void PostNcDestroy() override { delete this; }
	afx_msg void OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized);
	afx_msg void OnTreeClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTreeInfoTip(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()

	CMainFrame* m_pMainFrame;
	CTreeCtrl m_tree;
	CImageList m_icons;
	CFont m_font;
	std::vector<Item> m_items;
	int m_dpi = 96;
	bool m_bClosing = false;
};
