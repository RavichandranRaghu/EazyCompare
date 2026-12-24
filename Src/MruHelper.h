/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file  MruHelper.h
 *
 * @brief Helper functions for MRU (Most Recently Used) items in IHeaderBar
 */
#pragma once

#include "UnicodeString.h"
#include <vector>

namespace MruHelper
{
	enum class RecentItemType { All, FilesOnly, FoldersOnly };

	// Helper functions for history items
	void addToMru(int pane, const String& sItem, unsigned nMaxItems = 20);
	std::vector<String> getMruList(int pane, unsigned nMaxItems);
	std::vector<String> GetRecentFiles(int pane, unsigned maxCount, RecentItemType type);

	/** @brief One entry of the recent comparison list */
	struct RecentCompare
	{
		String title;  /**< Display name, e.g. "a.txt - b.txt" */
		String params; /**< Command line parameters without the program name (paths, flags, options); identifies the entry */
		long long time = 0; /**< Last opened, FILETIME in 100 ns units, 0 if not known */
	};

	// Recent comparisons (file or folder pairs/triples), newest first, from a list Eazy Compare keeps in its own settings.
	// AddRecentCompare also adds the entry to the Windows jump list where Windows keeps its history.
	std::vector<RecentCompare> GetRecentCompares(unsigned nMaxItems);
	void AddRecentCompare(const RecentCompare& item, unsigned nMaxItems);
	void ClearRecentCompares();

	/**
	 * @brief Paths of a recent comparison for a list. The files are not accessed, because a network drive can be missing.
	 * @param [in] params Command line parameters of the entry.
	 * @param [out] bFolder Is it a folder comparison?
	 */
	String GetLocation(const String& params, bool& bFolder);
}
