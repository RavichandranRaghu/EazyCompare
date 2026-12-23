/**
 * @file  RulesPage.h
 *
 * @brief Page of the Compare Rules window that says which differences matter.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "CompareOptions.h"
#include "TrDialogs.h"

class CRulesPage : public CTrPropertyPage
{
public:
	/** @param [in] bCanBeOwn A text comparison is open that can have rules of its own. */
	CRulesPage(const DIFFOPTIONS& options, bool bMovedBlocks, bool bAlignSimilar, bool bCodepage, bool bOwn, bool bCanBeOwn);

	DIFFOPTIONS m_options;
	BOOL m_bMovedBlocks;
	BOOL m_bAlignSimilar;
	BOOL m_bCodepage;
	bool m_bOwn;

protected:
	enum { IDD = IDD_EAZY_RULES };
	virtual BOOL OnInitDialog() override;
	virtual void DoDataExchange(CDataExchange* pDX) override;
	afx_msg void OnDefaults();
	DECLARE_MESSAGE_MAP()

private:
	bool m_bCanBeOwn;
	int m_nScope;
};
