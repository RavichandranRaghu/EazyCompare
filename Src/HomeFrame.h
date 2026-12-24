/**
 * @file  HomeFrame.h
 *
 * @brief Home page with new comparisons, saved sessions and recent comparisons.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "MergeFrameCommon.h"
#include "MruHelper.h"
#include "SessionStore.h"
#include <vector>

class CHomeFrame : public CMergeFrameCommon
{
	DECLARE_DYNCREATE(CHomeFrame)
public:
	/** @brief Show the home page, or bring the open one to the front. */
	static CHomeFrame* Show(CMDIFrameWnd* pMainFrame, HMENU hMenu);
	/** @brief Read the lists again on every open home page. */
	static void RefreshAll();

	virtual BOOL PreTranslateMessage(MSG* pMsg) override;

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT pDraw);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg void OnMDIActivate(BOOL bActivate, CWnd* pActivateWnd, CWnd* pDeactivateWnd);
	afx_msg void OnTile(UINT nID);
	afx_msg void OnFilterChanged();
	afx_msg void OnListActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnGetEmptyMarkup(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTileFocus(UINT nID);
	afx_msg void OnFilterFocus();
	afx_msg void OnListFocus(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	virtual ~CHomeFrame() {}
	DECLARE_MESSAGE_MAP()

private:
	struct Row
	{
		int entry = -1;  /**< Index in m_entries */
		int recent = -1; /**< Index in m_recent */
		String key;      /**< Path of the session, or parameters of the recent comparison */
	};
	int Scale(int n) const { return MulDiv(n, m_dpi, 96); }
	bool CreateControls();
	void UpdateColors();
	void Layout();
	void ReadLists();
	void FillList();
	void OpenRow(Row row);
	void ScrollTo(int y);
	void FocusControl(CWnd* pWnd);
	void RenameEntry(const SessionStore::Entry& entry);
	void DeleteEntry(const SessionStore::Entry& entry);
	int GetSelectedItem() const { return m_list.GetNextItem(-1, LVNI_SELECTED); }

	CButton m_tiles[9];
	void DrawWelcome(CDC& dc);
	bool m_bEmpty = false; /**< Nothing was compared or saved yet */
	CEdit m_filter;
	CListCtrl m_list;
	CFont m_font, m_fontTitle;
	CBrush m_brush;
	CImageList m_icons, m_smallIcons;
	std::vector<SessionStore::Entry> m_entries;
	std::vector<MruHelper::RecentCompare> m_recent;
	std::vector<Row> m_rows;
	int m_dpi = 96;
	int m_yListTitle = 0;
	int m_yScroll = 0;          /**< Height of the part above the window */
	bool m_bInLayout = false;
	UINT m_nFocusID = 0;        /**< Control that had the focus last */
};
