/**
 * @file  DiffListBar.h
 *
 * @brief List of all differences with review marks and notes.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include <map>
#include <vector>

class CMergeDoc;

class CDiffListBar : public CControlBar
{
public:
	BOOL Create(CWnd* pParentWnd, CMergeDoc* pDoc, UINT nID);
	/** @brief Fill the list again when the comparison was changed. */
	void UpdateList();
	/** @brief Write the differences, marks and notes as a web page. */
	void SaveReport();

	virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz) override;
	virtual void OnUpdateCmdUI(CFrameWnd*, BOOL) override {}

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	DECLARE_MESSAGE_MAP()

private:
	struct Item
	{
		int diff;
		String key; /**< Made from the text, so marks stay when lines move */
		String lines[3], kind, text;
	};
	struct Review
	{
		bool bDone = false;
		String note;
	};
	String GetStorePath() const;
	void LoadReviews();
	void SaveReviews();
	void EditNote(int nItem);

	CMergeDoc* m_pDoc = nullptr;
	CListCtrl m_list;
	CFont m_font;
	std::vector<Item> m_items;
	std::map<String, Review> m_reviews;
	uint64_t m_nState = 0;
	bool m_bFilling = false;
	String m_sStorePath; /**< File of the reviews that were read */
	int m_nDark = -1;
	void UpdateColors();
};
