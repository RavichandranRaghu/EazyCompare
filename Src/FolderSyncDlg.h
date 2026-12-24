/**
 * @file  FolderSyncDlg.h
 *
 * @brief Folder Sync window: choose the direction, look at the plan, run it.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "CMoveConstraint.h"
#include "FolderSync.h"
#include "TrDialogs.h"
#include <atomic>
#include <thread>

class CDirDoc;

class CFolderSyncDlg : public CTrDialog
{
public:
	explicit CFolderSyncDlg(const CDirDoc& doc, CWnd* pParent = nullptr);
	~CFolderSyncDlg();
	/** @brief Why this folder comparison cannot be synchronized, empty if it can. */
	static String GetProblem(const CDirDoc& doc);
	/** @brief Were files changed, so that the folders must be compared again? */
	bool IsChanged() const { return m_bChanged; }

protected:
	virtual BOOL OnInitDialog() override;
	virtual void OnOK() override;
	virtual void OnCancel() override;
	afx_msg void OnModeChanged();
	afx_msg void OnShowSame();
	afx_msg void OnSync();
	afx_msg void OnGetDispInfo(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg LRESULT OnEntryDone(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnFinished(WPARAM wParam, LPARAM lParam);
	DECLARE_MESSAGE_MAP()

private:
	struct Progress { size_t index; FolderSync::Result result; String error; };

	void ReadPlan(const CDirDoc& doc);
	void ApplyMode();
	void UpdateList();
	void UpdateSummary();
	String GetActionText(const FolderSync::Entry& entry) const;
	String GetReasonText(const FolderSync::Entry& entry) const;

	String m_left, m_right;
	bool m_bReadOnly[2]{};
	std::vector<FolderSync::Entry> m_entries;
	std::vector<size_t> m_shown;
	std::vector<FolderSync::Entry> m_work; /**< Copy that only the worker thread uses */
	std::thread m_worker;
	std::atomic<bool> m_bCancel{ false };
	bool m_bRunning = false;
	bool m_bFinished = false;
	bool m_bChanged = false;
	int m_nDone = 0;
	CImageList m_icons;
	CFont m_fontBold;
	prdlg::CMoveConstraint m_constraint;
};
