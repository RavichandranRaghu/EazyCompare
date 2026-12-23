/**
 * @file  DerivedText.h
 *
 * @brief Text in a normal form, so that only differences in meaning are left.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include "UnicodeString.h"

namespace DerivedText
{
	/** @brief Sort the keys of an INI or properties file. Comments are left out. */
	String SortIni(const String& text);
	/** @brief Sort the keys of JSON. @return false if the text is not valid JSON. */
	bool SortJson(const String& text, String& result);
	/** @brief Sort attributes and elements of XML. @return false if the text is not well-formed. */
	bool SortXml(const String& text, String& result);
	/** @brief Sort by the kind of text, found from the extension and the content. */
	bool SortKeys(const String& text, const String& ext, String& result);
	/** @brief Java code without comments and formatting, with sorted imports. */
	String PlainJava(const String& text);
	/** @brief Log text without times, IDs and numbers. */
	String PlainLog(const String& text);
	/** @brief Hide the values of passwords, tokens and keys. */
	String HideSecrets(const String& text);
}
