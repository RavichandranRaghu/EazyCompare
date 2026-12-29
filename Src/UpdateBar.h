/**
 * @file  UpdateBar.h
 *
 * @brief Line at the right of the menu that finds, downloads and installs a newer version.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <atomic>
#include <memory>
#include "UnicodeString.h"
#include "UpdateCheck.h"

class CUpdateBar : public CWnd
{
public:
	/** @brief Look for a newer version now. The line offers it, and the user decides about the download. */
	void Check(CReBar& rebar);
	/** @brief Look for a newer version once a day while the program is open. It only shows a line if there is one. */
	void CheckDaily(CReBar& rebar);
	/** @brief Tell the user how the last update ended. Call it once when the program has started. */
	void ShowLastUpdate(CReBar& rebar);
	/** @brief The user kept the program open, for example to save text. The installer must not start later. */
	void KeptOpen();
	/** @brief Remove the line. A finished download is kept for the next check. */
	void Hide();

protected:
	enum class State { Hidden, Checking, Message, Problem, Page, Available, Downloading, Ready };
	/** @brief Work in another thread. A canceled job ends by itself, and its result is ignored. */
	struct Job
	{
		HWND hWnd = nullptr;
		UpdateCheck::Version version{}; /**< Version that was downloaded */
		unsigned id = 0;
		std::atomic<bool> canceled = false;
		std::atomic<unsigned long long> received = 0, total = 0;
		UpdateCheck::Result result;
		String path, error;
	};
	using JobPtr = std::shared_ptr<Job>;

	void Show(State state, const String& text, const String& button = _T(""), int seconds = 0);
	void CreateLine();
	void CheckQuietly();
	void Offer(const UpdateCheck::Version& version);
	void StartDownload();
	void Restart();
	void Layout();
	JobPtr StartJob();
	void CancelJob();

	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnButton();
	afx_msg void OnCloseButton();
	afx_msg LRESULT OnChecked(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnDownloaded(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()

private:
	CReBar* m_pReBar = nullptr;
	CButton m_button, m_close;
	State m_state = State::Hidden;
	String m_text;
	JobPtr m_pJob;
	unsigned m_nLastJob = 0;
	bool m_bQuiet = false; /**< The current check was not started by the user */
	UpdateCheck::Version m_version{}; /**< Version that is offered or downloaded */
	String m_installer; /**< Checked installer of m_version */
};
