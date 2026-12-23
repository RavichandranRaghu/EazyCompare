/**
 * @file  CommandSearchDlg.h
 *
 * @brief Find and run a menu command by its name.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "TrDialogs.h"
#include <vector>

class CCommandSearchDlg : public CTrDialog
{
public:
	CCommandSearchDlg(HMENU hMenu, CWnd* pParent = nullptr);
	UINT GetCommand() const { return m_nCommand; }

protected:
	virtual BOOL OnInitDialog() override;
	virtual void OnOK() override;
	virtual BOOL PreTranslateMessage(MSG* pMsg) override;
	afx_msg void OnTextChanged();
	DECLARE_MESSAGE_MAP()

private:
	struct Command
	{
		UINT id;
		String text, search;
	};
	void Collect(HMENU hMenu, const String& parent);
	void Fill();
	std::vector<Command> m_commands;
	UINT m_nCommand = 0;
};
