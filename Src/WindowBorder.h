/**
 * @file  WindowBorder.h
 *
 * @brief Visible edge around every window of the program.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

namespace WindowBorder
{

/** @brief Give each window of this thread an edge when it is activated. Needed where Windows shows no shadows. */
void Install();
/** @brief Set the edge of a window again, after the theme was changed. */
void Update(HWND hWnd);
void Uninstall();

/** @brief Color of the thin lines between areas: just visible in each theme. */
COLORREF GetLineColor();
/** @brief Use soft borders for buttons and fields in the dark theme. Call after the dark colors were set. */
void SoftenDarkEdges();

/**
 * @brief Move a control inside its window. Use this instead of MoveWindow when several controls move together.
 * MoveWindow copies the old pixels along, also those of a neighbor that is already in the way.
 */
inline void MoveControl(CWnd& wnd, int x, int y, int width, int height)
{
	wnd.SetWindowPos(nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
}

}
