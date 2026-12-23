/**
 * @file  Recovery.cpp
 *
 * @brief Keeps copies of unsaved text so that a crash does not lose it.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "Recovery.h"
#include "MergeDoc.h"
#include "MergeLineFlags.h"
#include "SessionStore.h"
#include "UniFile.h"
#include "paths.h"
#include <filesystem>
#include <map>
#include <set>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace Recovery
{

static std::map<String, uint32_t> s_saved; /**< Copies of this program with the revision of their text */

static String GetFolder()
{
	return paths::ConcatPath(paths::GetParentPath(SessionStore::GetFolder(SessionStore::Kind::Session)), _T("Recovery"));
}

static void RemoveCopy(const String& copy)
{
	DeleteFile(copy.c_str());
	DeleteFile((copy + _T(".path")).c_str());
}

void SaveCopies(const std::vector<CMergeDoc*>& docs)
{
	std::set<String> used;
	for (CMergeDoc* pDoc : docs)
	{
		for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
		{
			CDiffTextBuffer* pBuf = pDoc->m_ptBuf[pane].get();
			if (!pBuf->IsInitialized() || !pBuf->IsModified() || pBuf->GetReadOnly())
				continue;
			const String copy = paths::ConcatPath(GetFolder(), strutils::format(_T("%lu-%p-%d.txt"), GetCurrentProcessId(), static_cast<void*>(pDoc), pane));
			used.insert(copy);
			const auto it = s_saved.find(copy);
			if (it != s_saved.end() && it->second == pBuf->m_dwCurrentRevisionNumber)
				continue;
			paths::CreateIfNeeded(GetFolder());
			UniStdioFile file, pathFile;
			if (!file.OpenCreateUtf8(copy) || !pathFile.OpenCreateUtf8(copy + _T(".path")))
				continue;
			for (int nLine = 0; nLine < pBuf->GetLineCount(); ++nLine)
				if ((pBuf->GetLineFlags(nLine) & LF_GHOST) == 0 && pBuf->GetFullLineLength(nLine) > 0)
					file.WriteString(String(pBuf->GetLineChars(nLine), pBuf->GetFullLineLength(nLine)));
			pathFile.WriteString(pDoc->m_filePaths[pane]);
			file.Close();
			pathFile.Close();
			s_saved[copy] = pBuf->m_dwCurrentRevisionNumber;
		}
	}
	for (auto it = s_saved.begin(); it != s_saved.end(); )
	{
		if (used.count(it->first) == 0)
		{
			RemoveCopy(it->first);
			it = s_saved.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void RemoveOwnCopies()
{
	for (const auto& item : s_saved)
		RemoveCopy(item.first);
	s_saved.clear();
}

static bool IsRunning(DWORD nProcess)
{
	const HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, nProcess);
	if (hProcess == nullptr)
		return false;
	tchar_t name[MAX_PATH]{};
	DWORD nLength = MAX_PATH;
	const bool bRunning = WaitForSingleObject(hProcess, 0) == WAIT_TIMEOUT && QueryFullProcessImageName(hProcess, 0, name, &nLength) &&
		strutils::compare_nocase(paths::FindFileName(name), _T("EazyCompare.exe")) == 0;
	CloseHandle(hProcess);
	return bRunning;
}

std::vector<Entry> FindLost()
{
	std::vector<Entry> entries;
	std::error_code ec;
	for (const auto& item : std::filesystem::directory_iterator(GetFolder(), ec))
	{
		const String copy = item.path().wstring();
		if (item.path().extension() != _T(".txt") || IsRunning(_tcstoul(item.path().stem().c_str(), nullptr, 10)))
			continue;
		Entry entry;
		entry.copy = copy;
		UniMemFile file;
		if (file.OpenReadOnly(copy + _T(".path")))
		{
			bool bLossy = false;
			file.ReadBom();
			file.SetUnicoding(ucr::UTF8);
			file.ReadString(entry.original, &bLossy);
			file.Close();
		}
		entries.push_back(entry);
	}
	return entries;
}

void Remove(const std::vector<Entry>& entries)
{
	for (const auto& entry : entries)
		RemoveCopy(entry.copy);
}

}
