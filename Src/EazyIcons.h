/**
 * @file  EazyIcons.h
 *
 * @brief Eazy Compare icons, drawn from Artwork/icons.js.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "resource.h"

namespace EazyIcons
{

/** @brief Position of each icon in the image strips. Keep in the order of Artwork/icon-order.txt. */
enum Icon
{
	Home,
	Sessions,
	ShowAll,
	Diffs,
	Same,
	Context,
	Minor,
	Rules,
	Format,
	CopyRight,
	CopyLeft,
	NextSection,
	PrevSection,
	Swap,
	Reload,
	Open,
	Save,
	New,
	Undo,
	Redo,
	SelectDiff,
	NextConflict,
	PrevConflict,
	FirstSection,
	CurrentSection,
	LastSection,
	CopyRightNext,
	CopyLeftNext,
	AllRight,
	AllLeft,
	AutoMerge,
	FirstFile,
	PrevFile,
	NextFile,
	LastFile,
	Options,
	Recompare,
	Choose1,
	Choose2,
	Choose3,
	Cut,
	CopyText,
	Paste,
	Delete,
	SelectAll,
	Find,
	Replace,
	Goto,
	Bookmark,
	NextBookmark,
	PrevBookmark,
	ClearBookmarks,
	ZoomIn,
	ZoomOut,
	Print,
	Report,
	Info,
	Help,
	Exit,
	Explorer,
	OpenWith,
	SaveAs,
	Align,
	Isolate,
	IndentMore,
	IndentLess,
	LineRight,
	LineLeft,
	SessionSave,
	Lock,
	Workspace,
	Close,
	TypeText,
	TypeFolder,
	TypeTable,
	TypeHex,
	TypePicture,
	TypeWebpage,
	TypeArchive,
	TypeRegistry,
	TypeVersion,
	TypeMedia,
	Merge,
	Patch,
	Filters,
	Columns,
	Plugins,
	Font,
	StateDiff,
	StateSame,
	StateLeft,
	StateRight,
	StateMinor,
	StateError,
	Cascade,
	TileHorizontal,
	TileVertical,
	NextPane,
	ChooseBoth,
	ChooseAll,
	CompareLeft,
	CompareRight,
	CompareDown,
	CompareUp,
	MoveRight,
	MoveLeft,
	Collapsed,
	Expanded,
	FolderUp,
	FileFilter,
	LineFilter,
	TextFilter,
	Update,
	FolderSync,
	Count
};

/** @brief Use the lighter icons that can be seen on a dark window. */
inline bool g_bDark = false;

/** @brief Strip that is drawn for the size, or the next larger one. */
inline int GetStripResource(int size)
{
	if (g_bDark)
		return size <= 16 ? IDR_EAZY_DARK16_PNG : size <= 20 ? IDR_EAZY_DARK20_PNG :
			size <= 24 ? IDR_EAZY_DARK24_PNG : size <= 32 ? IDR_EAZY_DARK32_PNG : IDR_EAZY_DARK48_PNG;
	return size <= 16 ? IDR_EAZY_ICONS16_PNG : size <= 20 ? IDR_EAZY_ICONS20_PNG :
		size <= 24 ? IDR_EAZY_ICONS24_PNG : size <= 32 ? IDR_EAZY_ICONS32_PNG : IDR_EAZY_ICONS48_PNG;
}

}
