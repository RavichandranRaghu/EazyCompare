/**
 * @file  TextFormats.h
 *
 * @brief Settings of each text format: tabs, encoding, saving and extra words.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"
#include "FileTextEncoding.h"
#include <map>

class COptionsMgr;
namespace LangServices { struct TextDefinition; }

namespace TextFormats
{
	enum WordKind { Keywords, Names, Directives, WordKindCount };

	struct Settings
	{
		String masks;           /**< File extensions, separated by semicolons */
		int nTabSize = 0;       /**< 0 to use the general option */
		int nTabType = -1;      /**< 0 tabs, 1 spaces, -1 to use the general option */
		int nCodepage = 0;      /**< Encoding of files without a Unicode mark, 0 to detect it */
		bool bTrimOnSave = false;        /**< Remove spaces at the end of lines */
		bool bLeadingTabsOnSave = false; /**< Change spaces at the start of lines to tabs */
		String words[WordKindCount];
		bool operator==(const Settings& other) const
		{
			return masks == other.masks && nTabSize == other.nTabSize && nTabType == other.nTabType &&
				nCodepage == other.nCodepage && bTrimOnSave == other.bTrimOnSave && bLeadingTabsOnSave == other.bLeadingTabsOnSave &&
				std::equal(std::begin(words), std::end(words), std::begin(other.words));
		}
	};

	void Init(COptionsMgr* pOptionsMgr);
	Settings Load(const LangServices::TextDefinition& def);
	Settings LoadDefault(const LangServices::TextDefinition& def);
	void Save(const LangServices::TextDefinition& def, const Settings& settings);
	/** @brief Settings for the type of a file. */
	Settings LoadForFile(const String& path);
	/** @brief Detect the encoding of a file, or use the one that was set for its format. */
	FileTextEncoding GuessEncoding(const String& path, int nGuessType);
	/** @brief Extra words of a format with their color. */
	const std::map<String, int>& GetWordColors(const LangServices::TextDefinition& def);
	/** @brief Write the formats that were changed to a file. @return number of formats, -1 on error. */
	int Export(const String& path);
	int Import(const String& path);
}
