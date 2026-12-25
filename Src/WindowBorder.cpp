/**
 * @file  WindowBorder.cpp
 *
 * @brief Visible edge around every window of the program.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "WindowBorder.h"
#include "EazyIcons.h"
#include "cecolor.h"
#include "DarkModeLib.h"
#include <commctrl.h>
#include <dwmapi.h>
#include <utility>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#pragma comment(lib, "dwmapi.lib")

namespace WindowBorder
{

static HHOOK s_hHook = nullptr;

static bool IsHighContrast()
{
	HIGHCONTRAST hc{ sizeof hc };
	return SystemParametersInfo(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON) != 0;
}

COLORREF GetLineColor()
{
	if (IsHighContrast())
		return GetSysColor(COLOR_WINDOWTEXT);
	return CEColor::GetIntermediateColor(GetSysColor(COLOR_BTNTEXT), GetSysColor(COLOR_3DFACE), 0.12f);
}

void SoftenDarkEdges()
{
	if (!DarkMode::isEnabled() || !DarkMode::setEdgeColor || !DarkMode::setHotEdgeColor || !DarkMode::setDisabledEdgeColor || !DarkMode::updateThemeBrushesAndPens)
		return;
	DarkMode::setEdgeColor(RGB(70, 75, 80));
	DarkMode::setHotEdgeColor(RGB(104, 112, 120));
	DarkMode::setDisabledEdgeColor(RGB(54, 58, 62));
	DarkMode::updateThemeBrushesAndPens();
}

void Update(HWND hWnd)
{
	if ((GetWindowLongPtr(hWnd, GWL_STYLE) & WS_CHILD) != 0)
		return;
	if (IsHighContrast())
		return;
	constexpr DWORD BorderColor = 34; // DWMWA_BORDER_COLOR, Windows 11
	const COLORREF color = EazyIcons::g_bDark ? RGB(84, 88, 92) : RGB(188, 188, 188);
	DwmSetWindowAttribute(hWnd, BorderColor, &color, sizeof color);
}

/** @brief Paint a separator of a window as one thin line. */
static LRESULT CALLBACK SeparatorProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR nId, DWORD_PTR)
{
	if (message == WM_PAINT)
	{
		PAINTSTRUCT ps;
		const HDC hDC = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		rc.bottom = rc.top + 1;
		SetBkColor(hDC, GetLineColor());
		ExtTextOut(hDC, 0, 0, ETO_OPAQUE, &rc, nullptr, 0, nullptr);
		EndPaint(hWnd, &ps);
		return 0;
	}
	if (message == WM_NCDESTROY)
		RemoveWindowSubclass(hWnd, SeparatorProc, nId);
	return DefSubclassProc(hWnd, message, wParam, lParam);
}

static BOOL CALLBACK ThinSeparator(HWND hWnd, LPARAM)
{
	tchar_t name[32]{};
	GetClassName(hWnd, name, 32);
	if (_tcsicmp(name, _T("Static")) == 0 && (GetWindowLongPtr(hWnd, GWL_STYLE) & SS_TYPEMASK) == SS_ETCHEDHORZ)
	{
		SetWindowSubclass(hWnd, SeparatorProc, 1, 0);
		InvalidateRect(hWnd, nullptr, TRUE);
	}
	return TRUE;
}

static LRESULT CALLBACK CbtProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	if (nCode == HCBT_ACTIVATE)
	{
		const HWND hWnd = reinterpret_cast<HWND>(wParam);
		Update(hWnd);
		tchar_t name[32]{};
		GetClassName(hWnd, name, 32);
		if (_tcscmp(name, _T("#32770")) == 0)
			EnumChildWindows(hWnd, ThinSeparator, 0);
	}
	return CallNextHookEx(s_hHook, nCode, wParam, lParam);
}

void Install()
{
	if (s_hHook == nullptr)
		s_hHook = SetWindowsHookEx(WH_CBT, CbtProc, nullptr, GetCurrentThreadId());
}

void Uninstall()
{
	if (s_hHook != nullptr)
		UnhookWindowsHookEx(std::exchange(s_hHook, nullptr));
}

}
