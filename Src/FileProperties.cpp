/**
 * @file  FileProperties.cpp
 *
 * @brief Properties of a file as text, such as version, length and size.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "FileProperties.h"
#include <map>
#include <propsys.h>
#include <propvarutil.h>
#include <shobjidl.h>
#pragma comment(lib, "propsys.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace FileProperties
{

String GetText(const String& path)
{
	CComPtr<IPropertyStore> pStore;
	if (FAILED(SHGetPropertyStoreFromParsingName(path.c_str(), nullptr, GPS_BESTEFFORT, IID_PPV_ARGS(&pStore))))
		return _("Windows has no properties for this file.") + _T("\n");
	// Names and places are different on every side and say nothing about the content
	static const tchar_t* const ignored[] = { _T("System.ItemPath"), _T("System.ItemFolder"), _T("System.ItemUrl"), _T("System.ParsingPath"), _T("System.ParsingName"),
		_T("System.DateAccessed"), _T("System.DateCreated"), _T("System.DateModified"), _T("System.DateImported"), _T("System.ItemDate"), _T("System.ItemName"), _T("System.FileName"),
		_T("System.Computer"), _T("System.FileOwner"), _T("System.Thumbnail"), _T("System.Link"), _T("System.IsShared"), _T("System.Shar"),
		_T("System.NetworkLocation"), _T("System.VolumeId"), _T("System.NamespaceCLSID"), _T("System.OfflineAvail"), _T("System.OfflineStatus"), _T("System.SFGAOFlags"),
		_T("System.Security.EncryptionOwners"), _T("System.FilePlaceholderStatus"), _T("System.StorageProvider"), _T("System.PerceivedType"), _T("System.NotUser") };
	std::map<String, String> lines;
	DWORD nCount = 0;
	pStore->GetCount(&nCount);
	for (DWORD i = 0; i < nCount; ++i)
	{
		PROPERTYKEY key;
		PROPVARIANT value;
		PropVariantInit(&value);
		CComPtr<IPropertyDescription> pDescription;
		if (FAILED(pStore->GetAt(i, &key)) || FAILED(PSGetPropertyDescription(key, IID_PPV_ARGS(&pDescription))))
			continue;
		LPWSTR pszName = nullptr, pszLabel = nullptr, pszValue = nullptr;
		pDescription->GetCanonicalName(&pszName);
		const String name = pszName != nullptr ? pszName : _T("");
		CoTaskMemFree(pszName);
		if (name.empty() || std::any_of(std::begin(ignored), std::end(ignored), [&](const tchar_t* prefix) { return name.compare(0, _tcslen(prefix), prefix) == 0; }))
			continue;
		if (SUCCEEDED(pStore->GetValue(key, &value)) && value.vt != VT_EMPTY &&
			SUCCEEDED(PSFormatForDisplayAlloc(key, value, PDFF_DEFAULT, &pszValue)) && pszValue != nullptr && pszValue[0] != 0)
		{
			String label = SUCCEEDED(pDescription->GetDisplayName(&pszLabel)) && pszLabel != nullptr ? pszLabel : name;
			String text = pszValue;
			if (label.compare(0, 7, _T("System.")) == 0)
				label.clear(); // not meant for people
			for (auto& ch : text)
				if (ch == '\r' || ch == '\n')
					ch = ' ';
			if (!label.empty())
				lines[name] = label + _T(": ") + text;
		}
		CoTaskMemFree(pszLabel);
		CoTaskMemFree(pszValue);
		PropVariantClear(&value);
	}
	String result;
	for (const auto& [name, line] : lines)
		result += line + _T("\n");
	return result;
}

}
