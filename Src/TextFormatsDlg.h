/**
 * @file  TextFormatsDlg.h
 *
 * @brief Text Formats window.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "TextFormats.h"
#include "TrDialogs.h"
#include <functional>
#include <map>

class CTextFormatsDlg : public CTrDialog
{
public:
	/**
	 * @param [in] nFormat Format that is selected first.
	 * @param [in] onApply Called after the settings were saved.
	 */
	CTextFormatsDlg(int nFormat, std::function<void()> onApply, CWnd* pParent = nullptr);

protected:
	virtual BOOL OnInitDialog() override;
	virtual void OnOK() override;
	afx_msg void OnSelectFormat();
	afx_msg void OnApply();
	afx_msg void OnDefaults();
	afx_msg void OnImport();
	afx_msg void OnExport();
	afx_msg void OnConverters();
	DECLARE_MESSAGE_MAP()

private:
	void ReadControls();
	void ShowFormat();
	bool SaveAll();

	int m_nFormat;
	std::map<int, TextFormats::Settings> m_settings;
	std::function<void()> m_onApply;
};
