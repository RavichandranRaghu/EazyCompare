/**
 * @file  StateIcons.cpp
 *
 * @brief Icons that show the type of a file and the result of its comparison.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "StateIcons.h"
#include "EazyIcons.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace StateIcons
{

static std::unique_ptr<Gdiplus::Bitmap> LoadStrip(int id)
{
	const HINSTANCE hInstance = AfxGetResourceHandle();
	const HRSRC hResource = FindResource(hInstance, MAKEINTRESOURCE(id), _T("IMAGE"));
	if (hResource == nullptr)
		return nullptr;
	const void* pData = LockResource(LoadResource(hInstance, hResource));
	CComPtr<IStream> pStream;
	pStream.Attach(SHCreateMemStream(static_cast<const BYTE*>(pData), SizeofResource(hInstance, hResource)));
	if (pStream == nullptr)
		return nullptr;
	const std::unique_ptr<Gdiplus::Bitmap> pImage(Gdiplus::Bitmap::FromStream(pStream));
	if (pImage == nullptr || pImage->GetLastStatus() != Gdiplus::Ok)
		return nullptr;
	// A copy does not need the stream any more
	return std::unique_ptr<Gdiplus::Bitmap>(pImage->Clone(0, 0, pImage->GetWidth(), pImage->GetHeight(), PixelFormat32bppARGB));
}

HICON Create(int icon, Badge badge, int size)
{
	const std::unique_ptr<Gdiplus::Bitmap> pStrip = LoadStrip(EazyIcons::GetStripResource(size));
	if (pStrip == nullptr)
		return nullptr;
	const int cell = static_cast<int>(pStrip->GetHeight());
	Gdiplus::Bitmap bitmap(size, size, PixelFormat32bppARGB);
	{
		Gdiplus::Graphics graphics(&bitmap);
		graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		Gdiplus::ImageAttributes attributes;
		if (badge == Badge::Faded)
		{
			Gdiplus::ColorMatrix matrix = { {
				{ 1, 0, 0, 0, 0 }, { 0, 1, 0, 0, 0 }, { 0, 0, 1, 0, 0 }, { 0, 0, 0, 0.45f, 0 }, { 0, 0, 0, 0, 1 } } };
			attributes.SetColorMatrix(&matrix);
		}
		graphics.DrawImage(pStrip.get(), Gdiplus::Rect(0, 0, size, size), icon * cell, 0, cell, cell, Gdiplus::UnitPixel, &attributes);
		if (badge == Badge::Different || badge == Badge::OneSide || badge == Badge::Missing)
		{
			const Gdiplus::Color color = badge == Badge::Different ? Gdiplus::Color(255, 214, 40, 40) :
				badge == Badge::OneSide ? Gdiplus::Color(255, 33, 112, 214) : Gdiplus::Color(255, 226, 138, 20);
			const float d = size * 0.42f, ring = size / 16.0f;
			// Clear a ring around the dot, so that it stands out on every background
			graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
			Gdiplus::SolidBrush clear(Gdiplus::Color(0, 0, 0, 0));
			graphics.FillEllipse(&clear, size - d - 2 * ring, size - d - 2 * ring, d + 2 * ring, d + 2 * ring);
			graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
			Gdiplus::SolidBrush brush(color);
			graphics.FillEllipse(&brush, size - d - ring / 2, size - d - ring / 2, d, d);
		}
	}
	HICON hIcon = nullptr;
	bitmap.GetHICON(&hIcon);
	return hIcon;
}

}
