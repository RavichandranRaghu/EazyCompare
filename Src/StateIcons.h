/**
 * @file  StateIcons.h
 *
 * @brief Icons that show the type of a file and the result of its comparison.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

namespace StateIcons
{

enum class Badge
{
	None,
	Different,
	OneSide,
	Missing,
	Faded,
	Disabled,
};

/**
 * @brief Draw an icon with a small dot for the result.
 * @param [in] icon Position in EazyIcons.
 * @param [in] badge Result to show.
 * @param [in] size Width and height in pixels.
 * @return New icon. The caller destroys it.
 */
HICON Create(int icon, Badge badge, int size);

/** @brief The same as a bitmap. */
std::unique_ptr<Gdiplus::Bitmap> CreateBitmap(int icon, Badge badge, int size);

}
