/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ /**
 * @file  DiffImageListUtils.cpp
 *
 * @brief Utilities for initializing list control image lists.
 */

#include "StdAfx.h"
#include "DiffImageListUtils.h"
#include "IMergeDoc.h"
#include "DirActions.h"
#include "resource.h"
#include "EazyIcons.h"
#include "StateIcons.h"

namespace DiffImageListUtils
{
	void InitializeDiffImageList(CImageList& imageList)
	{
		if (imageList.GetSafeHandle() != nullptr)
			imageList.DeleteImageList();

		const int iconCX = []() {
			const int cx = GetSystemMetrics(SM_CXSMICON);
			if (cx < 24)
				return 16;
			if (cx < 32)
				return 24;
			if (cx < 48)
				return 32;
			return 48;
		}();
		imageList.Create(iconCX, iconCX, ILC_COLOR32 | ILC_MASK, 15, 1);

		using StateIcons::Badge;
		// In the order of DIFFIMG_LUNIQUE and the following
		const struct { int icon; Badge badge; } states[] = {
			{ EazyIcons::TypeText, Badge::OneSide }, { EazyIcons::TypeText, Badge::OneSide }, { EazyIcons::TypeText, Badge::OneSide },
			{ EazyIcons::TypeText, Badge::Missing }, { EazyIcons::TypeText, Badge::Missing }, { EazyIcons::TypeText, Badge::Missing },
			{ EazyIcons::TypeText, Badge::Different }, { EazyIcons::TypeText, Badge::None }, { EazyIcons::TypeText, Badge::Faded },
			{ EazyIcons::TypeHex, Badge::None }, { EazyIcons::TypeHex, Badge::Different },
			{ EazyIcons::TypeFolder, Badge::OneSide }, { EazyIcons::TypeFolder, Badge::OneSide }, { EazyIcons::TypeFolder, Badge::OneSide },
			{ EazyIcons::TypeFolder, Badge::Missing }, { EazyIcons::TypeFolder, Badge::Missing }, { EazyIcons::TypeFolder, Badge::Missing },
			{ EazyIcons::TypeText, Badge::Faded }, { EazyIcons::TypeFolder, Badge::Faded },
			{ EazyIcons::TypeFolder, Badge::Different }, { EazyIcons::TypeFolder, Badge::None }, { EazyIcons::TypeFolder, Badge::Faded },
			{ EazyIcons::StateError, Badge::None },
			{ EazyIcons::PrevSection, Badge::None }, { EazyIcons::PrevSection, Badge::Faded },
			{ EazyIcons::StateError, Badge::Faded },
			{ EazyIcons::TypeText, Badge::Different }, { EazyIcons::TypeText, Badge::None },
			{ EazyIcons::TypePicture, Badge::Different }, { EazyIcons::TypePicture, Badge::None },
			{ EazyIcons::TypeWebpage, Badge::Different }, { EazyIcons::TypeWebpage, Badge::None },
		};
		for (const auto& state : states)
		{
			const HICON icon = StateIcons::Create(state.icon, state.badge, iconCX);
			if (icon != nullptr)
			{
				imageList.Add(icon);
				::DestroyIcon(icon);
			}
		}
	}

	int GetDiffImageIndex(IMergeDoc* pDoc)
	{
		const bool identical = (pDoc->GetDiffCount() == 0);
		switch (pDoc->GetDocumentType())
		{
		case IMergeDoc::DocumentType::Text:
		case IMergeDoc::DocumentType::Table:
			return identical ? DIFFIMG_TEXTSAME : DIFFIMG_TEXTDIFF;
		case IMergeDoc::DocumentType::Binary:
			return identical ? DIFFIMG_BINSAME : DIFFIMG_BINDIFF;
		case IMergeDoc::DocumentType::Image:
			return identical ? DIFFIMG_IMAGESAME : DIFFIMG_IMAGEDIFF;
		case IMergeDoc::DocumentType::WebPage:
			return identical ? DIFFIMG_WEBPAGESAME : DIFFIMG_WEBPAGEDIFF;
		default:
			return identical ? DIFFIMG_SAME : DIFFIMG_DIFF;
		}
	}
}
