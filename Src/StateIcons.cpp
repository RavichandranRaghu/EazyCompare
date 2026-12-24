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

std::unique_ptr<Gdiplus::Bitmap> CreateBitmap(int icon, Badge badge, int size)
{
	// The strips live as long as the program, because GDI+ is closed before static objects are destroyed
	static std::map<int, Gdiplus::Bitmap*> strips;
	Gdiplus::Bitmap*& pStrip = strips[EazyIcons::GetStripResource(size)];
	if (pStrip == nullptr)
		pStrip = LoadStrip(EazyIcons::GetStripResource(size)).release();
	if (pStrip == nullptr)
		return nullptr;
	const int cell = static_cast<int>(pStrip->GetHeight());
	auto pBitmap = std::make_unique<Gdiplus::Bitmap>(size, size, PixelFormat32bppARGB);
	{
		Gdiplus::Graphics graphics(pBitmap.get());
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
		else if (badge == Badge::Disabled)
		{
			// Gray and light
			const float alpha = EazyIcons::g_bDark ? 0.6f : 0.45f;
			Gdiplus::ColorMatrix matrix = { {
				{ 0.3f, 0.3f, 0.3f, 0, 0 }, { 0.59f, 0.59f, 0.59f, 0, 0 }, { 0.11f, 0.11f, 0.11f, 0, 0 }, { 0, 0, 0, alpha, 0 }, { 0, 0, 0, 0, 1 } } };
			attributes.SetColorMatrix(&matrix);
		}
		graphics.DrawImage(pStrip, Gdiplus::Rect(0, 0, size, size), icon * cell, 0, cell, cell, Gdiplus::UnitPixel, &attributes);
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
	return pBitmap;
}

HICON Create(int icon, Badge badge, int size)
{
	HICON hIcon = nullptr;
	if (const auto pBitmap = CreateBitmap(icon, badge, size))
		pBitmap->GetHICON(&hIcon);
	return hIcon;
}

}
