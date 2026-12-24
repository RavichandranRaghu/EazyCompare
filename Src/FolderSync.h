/**
 * @file  FolderSync.h
 *
 * @brief Rules and file operations of Folder Sync, without any window.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include <atomic>
#include <functional>
#include <vector>

namespace FolderSync
{
	enum class Mode
	{
		UpdateRight, /**< Copy new and newer files to the right */
		UpdateLeft,
		UpdateBoth,  /**< Copy new and newer files in both directions */
		MirrorRight, /**< Make the right side the same as the left side */
		MirrorLeft,
	};

	enum class Action { None, CopyRight, CopyLeft, DeleteLeft, DeleteRight };

	/** @brief Why an action was chosen, or why nothing is done. */
	enum class Reason
	{
		Same, OnlyLeft, OnlyRight, NewerLeft, NewerRight, Different,
		SameTime,    /**< Different, but none is newer */
		TargetNewer, /**< The file that would be replaced is newer */
		NotCompared, /**< Error, folder contents not listed, or a file against a folder */
		Hidden, Link, ReadOnlySide, Chosen,
	};

	enum class Result { Waiting, Done, Failed, Kept };

	/** @brief One file or folder on one side. Times are FILETIME in 100 ns units. */
	struct Item
	{
		bool bExists = false;
		bool bFolder = false;
		bool bLink = false;
		bool bUnknown = false; /**< It could not be read, so it may exist */
		long long time = 0;
		long long size = 0;
	};

	struct Entry
	{
		String path; /**< Relative to both folders */
		Item left, right;
		bool bSame = false;     /**< The comparison found no difference */
		bool bBlocked = false;  /**< Nothing may be done with this item */
		Action action = Action::None;
		Reason reason = Reason::Same;
		Result result = Result::Waiting;
		String error;
		bool IsFolder() const { return left.bExists ? left.bFolder : right.bFolder; }
	};

	struct Summary
	{
		int copyRight = 0, copyLeft = 0;     /**< Files that are copied */
		int replaceRight = 0, replaceLeft = 0; /**< Of these, files that replace another one */
		int deleteLeft = 0, deleteRight = 0;
		long long bytes = 0;
		int GetTotal() const { return copyRight + copyLeft + deleteLeft + deleteRight; }
	};

	struct Options
	{
		bool bRecycleBin = true; /**< Put replaced and deleted files in the Recycle Bin */
	};

	/** @brief Read the current state of a file or folder. */
	Item ReadItem(const String& path);
	/** @brief Choose the action for an entry. Does nothing for a blocked entry. */
	void Decide(Entry& entry, Mode mode);
	/** @brief Can this action be chosen for the entry? */
	bool IsPossible(const Entry& entry, Action action);
	Summary Summarize(const std::vector<Entry>& entries);
	/** @brief Is one folder inside the other, or are they the same? */
	bool Overlap(const String& left, const String& right);
	/** @brief Is the path this folder, or something inside it? */
	bool IsInside(const String& path, const String& folder);
	/**
	 * @brief Run all actions: folders, copies, deletes. Deletes are not done if a copy failed.
	 * @param [in] onEntry Called after each entry with its index.
	 * @return false if it was cancelled or an action failed.
	 */
	bool Run(const String& left, const String& right, std::vector<Entry>& entries, const Options& options,
		std::atomic<bool>& bCancel, const std::function<void(size_t)>& onEntry);
}
