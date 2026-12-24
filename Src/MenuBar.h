/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file  MenuBar.h
 *
 * @brief Declaration file for CMenuBar
 *
 */
#pragma once

#include <afxwin.h>
#include <afxext.h>
#include <vector>

class CMenuBar : public CToolBar
{
	DECLARE_DYNAMIC(CMenuBar)
public:
	constexpr static int FIRST_MENUID = 10000;
	constexpr static UINT UWM_SHOWPOPUPMENU = WM_APP + 1;
	constexpr static UINT MENUBAR_TIMER_ID = 100;

	CMenuBar();

	virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_ALIGN_TOP, UINT nID = AFX_IDW_MENUBAR);
	bool AttachMenu(CMenu* pMenu);
	HMENU GetMenuHandle() const { return m_hMenu; }
	void OnMenuBarMenuItem(UINT nID);
	void OnUpdateMenuBarMenuItem(CCmdUI* pCmdUI);
	BOOL PreTranslateMessage(MSG* pMsg);
	void SetAlwaysVisible(bool visible) { m_bAlwaysVisible = visible; }

protected:
	//{{AFX_MSG(CMenuBar)
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg LRESULT OnShowPopupMenu(WPARAM wParam, LPARAM lParam);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

	static LRESULT CALLBACK MsgFilterProc(int code, WPARAM wp, LPARAM lp);
	void ShowKeyboardCues(bool show);
	void LoseFocus();
	void Show(bool visible);

	HMENU m_hMenu;
	bool m_bActive;
	bool m_bAlwaysVisible;
	bool m_bShowKeyboardCues;
	bool m_bAltUsedWithMouse;
	bool m_bAltKeyDown;
	HWND m_hwndOldFocus;
	int m_nCurrentHotItem;
	UINT m_nCurrentMenuItemFlags;
	HMENU m_hCurrentPopupMenu;
	CPoint m_ptCurrentCursor;
	static HHOOK m_hHook;
	static CMenuBar* m_pThis;
};