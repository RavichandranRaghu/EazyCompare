/**
 * @file  TextFormats.cpp
 *
 * @brief Settings of each text format: tabs, encoding, saving and extra words.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "TextFormats.h"
#include "OptionsMgr.h"
#include "SyntaxColors.h"
#include "TextDefinition.h"
#include "codepage_detect.h"
#include "paths.h"
#include "unicoder.h"
#include <fstream>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace TextFormats
{

static std::map<String, std::map<String, int>> s_wordColors;
static const tchar_t* const WordKeys[WordKindCount] = { _T("keywords"), _T("names"), _T("directives") };
static const int WordColors[WordKindCount] = { COLORINDEX_KEYWORD, COLORINDEX_FUNCNAME, COLORINDEX_PREPROCESSOR };

static String GetKey(const LangServices::TextDefinition& def, const tchar_t* name)
{
	return strutils::format(_T("Formats/%s.%s"), def.name, name);
}

static String GetMaskKey(const LangServices::TextDefinition& def)
{
	return strutils::format(_T("FileTypes/%s.exts"), def.name);
}

template <typename Function>
static void ForEachFormat(Function func)
{
	for (int i = LangServices::LanguageId::SRC_ABAP; i < LangServices::LanguageId::SRC_MAX_ENTRY; ++i)
		if (LangServices::TextDefinition* def = LangServices::GetTextType(i))
			func(*def);
}

void Init(COptionsMgr* pOptionsMgr)
{
	ForEachFormat([pOptionsMgr](const LangServices::TextDefinition& def) {
		pOptionsMgr->InitOption(GetKey(def, _T("tabsize")), 0, 0, 64);
		pOptionsMgr->InitOption(GetKey(def, _T("tabtype")), -1, -1, 1);
		pOptionsMgr->InitOption(GetKey(def, _T("codepage")), 0);
		pOptionsMgr->InitOption(GetKey(def, _T("trim")), false);
		pOptionsMgr->InitOption(GetKey(def, _T("leadingtabs")), false);
		for (const tchar_t* key : WordKeys)
			pOptionsMgr->InitOption(GetKey(def, key), _T(""));
	});
}

Settings Load(const LangServices::TextDefinition& def)
{
	const COptionsMgr* pOptions = GetOptionsMgr();
	Settings settings;
	settings.masks = pOptions->GetString(GetMaskKey(def));
	settings.nTabSize = pOptions->GetInt(GetKey(def, _T("tabsize")));
	settings.nTabType = pOptions->GetInt(GetKey(def, _T("tabtype")));
	settings.nCodepage = pOptions->GetInt(GetKey(def, _T("codepage")));
	settings.bTrimOnSave = pOptions->GetBool(GetKey(def, _T("trim")));
	settings.bLeadingTabsOnSave = pOptions->GetBool(GetKey(def, _T("leadingtabs")));
	for (int i = 0; i < WordKindCount; ++i)
		settings.words[i] = pOptions->GetString(GetKey(def, WordKeys[i]));
	return settings;
}

Settings LoadDefault(const LangServices::TextDefinition& def)
{
	Settings settings;
	settings.masks = GetOptionsMgr()->GetDefault<String>(GetMaskKey(def));
	return settings;
}

void Save(const LangServices::TextDefinition& def, const Settings& settings)
{
	COptionsMgr* pOptions = GetOptionsMgr();
	pOptions->SaveOption(GetMaskKey(def), settings.masks);
	pOptions->SaveOption(GetKey(def, _T("tabsize")), std::clamp(settings.nTabSize, 0, 64));
	pOptions->SaveOption(GetKey(def, _T("tabtype")), std::clamp(settings.nTabType, -1, 1));
	pOptions->SaveOption(GetKey(def, _T("codepage")), settings.nCodepage);
	pOptions->SaveOption(GetKey(def, _T("trim")), settings.bTrimOnSave);
	pOptions->SaveOption(GetKey(def, _T("leadingtabs")), settings.bLeadingTabsOnSave);
	for (int i = 0; i < WordKindCount; ++i)
		pOptions->SaveOption(GetKey(def, WordKeys[i]), settings.words[i]);
	LangServices::SetExtension(static_cast<int>(def.type), settings.masks.c_str());
	s_wordColors.erase(def.name);
}

Settings LoadForFile(const String& path)
{
	String ext = paths::FindExtension(path);
	if (!ext.empty() && ext[0] == '.')
		ext.erase(0, 1);
	const auto* def = LangServices::GetTextType(ext.c_str());
	return def != nullptr ? Load(*def) : Settings();
}

FileTextEncoding GuessEncoding(const String& path, int nGuessType)
{
	FileTextEncoding encoding = codepage_detect::Guess(path, nGuessType);
	if (encoding.m_unicoding == ucr::NONE && !encoding.m_bom)
		if (const int nCodepage = LoadForFile(path).nCodepage)
			encoding.SetCodepage(nCodepage);
	return encoding;
}

const std::map<String, int>& GetWordColors(const LangServices::TextDefinition& def)
{
	const auto it = s_wordColors.find(def.name);
	if (it != s_wordColors.end())
		return it->second;
	auto& colors = s_wordColors[def.name];
	const Settings settings = Load(def);
	for (int i = 0; i < WordKindCount; ++i)
	{
		const String& text = settings.words[i];
		for (size_t pos = 0; pos < text.length(); )
		{
			const size_t begin = text.find_first_not_of(_T(" \t\r\n,;"), pos);
			if (begin == String::npos)
				break;
			const size_t end = (std::min)(text.find_first_of(_T(" \t\r\n,;"), begin), text.length());
			colors[text.substr(begin, end - begin)] = WordColors[i];
			pos = end;
		}
	}
	return colors;
}

int Export(const String& path)
{
	// The profile functions keep all characters only in a file that starts as UTF-16
	{
		std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
		if (!file)
			return -1;
		file.write("\xFF\xFE", 2);
	}
	int nCount = 0;
	bool bOk = true;
	ForEachFormat([&](const LangServices::TextDefinition& def) {
		const Settings settings = Load(def);
		if (settings == LoadDefault(def))
			return;
		auto put = [&](const tchar_t* key, const String& value) {
			bOk = bOk && WritePrivateProfileString(def.name, key, (_T("\"") + value + _T("\"")).c_str(), path.c_str());
		};
		put(_T("masks"), settings.masks);
		put(_T("tabsize"), strutils::to_str(settings.nTabSize));
		put(_T("tabtype"), strutils::to_str(settings.nTabType));
		put(_T("codepage"), strutils::to_str(settings.nCodepage));
		put(_T("trim"), settings.bTrimOnSave ? _T("1") : _T("0"));
		put(_T("leadingtabs"), settings.bLeadingTabsOnSave ? _T("1") : _T("0"));
		for (int i = 0; i < WordKindCount; ++i)
			put(WordKeys[i], settings.words[i]);
		++nCount;
	});
	return bOk ? nCount : -1;
}

int Import(const String& path)
{
	int nCount = 0;
	ForEachFormat([&](const LangServices::TextDefinition& def) {
		std::vector<tchar_t> buffer(32767);
		auto get = [&](const tchar_t* key, const String& value) {
			GetPrivateProfileString(def.name, key, value.c_str(), buffer.data(), static_cast<DWORD>(buffer.size()), path.c_str());
			return String(buffer.data());
		};
		if (GetPrivateProfileSection(def.name, buffer.data(), static_cast<DWORD>(buffer.size()), path.c_str()) == 0)
			return;
		Settings settings = Load(def);
		settings.masks = get(_T("masks"), settings.masks);
		settings.nTabSize = _ttoi(get(_T("tabsize"), _T("0")).c_str());
		settings.nTabType = _ttoi(get(_T("tabtype"), _T("-1")).c_str());
		settings.nCodepage = _ttoi(get(_T("codepage"), _T("0")).c_str());
		settings.bTrimOnSave = get(_T("trim"), _T("0")) == _T("1");
		settings.bLeadingTabsOnSave = get(_T("leadingtabs"), _T("0")) == _T("1");
		for (int i = 0; i < WordKindCount; ++i)
			settings.words[i] = get(WordKeys[i], _T(""));
		Save(def, settings);
		++nCount;
	});
	return nCount;
}

}
