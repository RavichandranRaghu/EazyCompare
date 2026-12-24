/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file  SplitterWndEx.h
 *
 * @brief Declaration of CSplitterWndEx class
 */
#pragma once

#include <vector>

class CSplitterWndEx : public CSplitterWnd  
{
	DECLARE_DYNCREATE(CSplitterWndEx)

public:
	CSplitterWndEx();
	virtual ~CSplitterWndEx();
	void LockBar(bool bState=true){m_bBarLocked=bState;};
	void ResizablePanes(bool bState=true){m_bResizePanes=bState;};
	void AutoResizePanes(bool bState=true){m_bAutoResizePanes=bState;};
	void HideBorders(bool bHide)
	{
		m_cxBorder = m_cyBorder = bHide ? 0 : 2;
		m_bHideBorders = bHide;
	}
	void FlipSplit();

	int HitTest(CPoint pt) const;

	void EqualizeRows(); 
	void EqualizeCols(); 

	// Splitter ratio methods for persistence
	double GetSplitterRatio(int index, bool horizontal) const;
	void SetSplitterRatios(const double* ratios, int count, bool horizontal);
	void ResetSplitterRatios(bool horizontal);

	virtual void RecalcLayout() override;
	virtual void TrackRowSize(int y, int row) override;
	virtual void TrackColumnSize(int x, int col) override;
	virtual CWnd* GetActivePane(int* pRow = NULL, int* pCol = NULL) override;

	CScrollBar* GetScrollBarCtrl(CWnd* pWnd, int nBar) const;
	/** @brief Show a small window below the last vertical scroll bar. */
	void SetScrollBarFooter(CWnd* pFooter, int nHeight);
	/**
	 * @brief Show only the scroll bars that are needed.
	 * @param [in] bKeepFooter Keep the window below the vertical scroll bar when the bar is hidden.
	 */
	void ShowScrollBars(bool bHorz, bool bVert, bool bKeepFooter);
	bool IsVertScrollBarShown() const { return m_bHasVScroll && !m_bOnlyFooter; }

private:
	bool m_bBarLocked;
	bool m_bResizePanes;
	bool m_bAutoResizePanes;
	bool m_bHideBorders;
	CWnd* m_pFooter = nullptr;
	int m_nFooterHeight = 0;
	bool m_bScrollBarsOnDemand = false;
	bool m_bOnlyFooter = false; /**< The footer has the place of the hidden vertical scroll bar */
	void LayoutFooter();
	void ResizePanes();
	std::vector<int> m_rowRatios;
	std::vector<int> m_colRatios;

	BOOL CreateScrollBarCtrl(DWORD dwStyle, UINT nID) override;

protected:
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
	virtual void OnDrawSplitter(CDC* pDC, ESplitType nType, const CRect& rect);
	DECLARE_MESSAGE_MAP()
};
