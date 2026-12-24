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

static LRESULT CALLBACK CbtProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	if (nCode == HCBT_ACTIVATE)
		Update(reinterpret_cast<HWND>(wParam));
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
