/**
 * @file  SessionStore.cpp
 *
 * @brief Saved sessions and workspaces.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "SessionStore.h"
#include "Constants.h"
#include "Environment.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "ProjectFile.h"
#include "TrDialogs.h"
#include "paths.h"
#include "unicoder.h"
#include "resource.h"
#include <Poco/Exception.h>
#include <algorithm>
#include <filesystem>
#include <set>
#include <shellapi.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{

/** @brief Small window that asks for a name. */
class CNameDlg : public CTrDialog
{
public:
	CNameDlg(CWnd* pParent, const String& title, const String& prompt, const String& name, bool bCheck)
		: CTrDialog(IDD_INPUTBOX, pParent), m_title(title), m_prompt(prompt), m_name(name), m_bCheck(bCheck) {}
	const String& GetName() const { return m_name; }

protected:
	BOOL OnInitDialog() override
	{
		CTrDialog::OnInitDialog();
		SetWindowText(m_title.c_str());
		SetDlgItemText(IDC_INPUTBOX_PROMPT, m_prompt);
		SetDlgItemText(IDC_INPUTBOX_EDIT, m_name);
		CEdit* pEdit = static_cast<CEdit*>(GetDlgItem(IDC_INPUTBOX_EDIT));
		pEdit->SetFocus();
		pEdit->SetSel(0, -1);
		return FALSE;
	}
	void OnOK() override
	{
		GetDlgItemText(IDC_INPUTBOX_EDIT, m_name);
		m_name = strutils::trim_ws(m_name);
		const String error = m_bCheck ? SessionStore::CheckName(m_name) : _T("");
		if (!error.empty())
		{
			AfxMessageBox(error.c_str(), MB_ICONEXCLAMATION);
			return;
		}
		CTrDialog::OnOK();
	}

private:
	String m_title, m_prompt, m_name;
	bool m_bCheck;
};

std::vector<String> GetPinned()
{
	const String text = GetOptionsMgr()->GetString(OPT_PINNED_SESSIONS);
	std::vector<String> pinned;
	for (const auto& item : strutils::split(text, '|'))
		if (!item.empty())
			pinned.emplace_back(item.data(), item.length());
	return pinned;
}

bool SamePath(const String& a, const String& b)
{
	return strutils::compare_nocase(a, b) == 0;
}

/** @brief Read what a session compares. */
void ReadDetails(SessionStore::Entry& entry)
{
	ProjectFile project;
	try
	{
		project.Read(entry.path);
	}
	catch (Poco::Exception&)
	{
		entry.location = _("This file cannot be read.");
		return;
	}
	if (entry.kind == SessionStore::Kind::Workspace)
	{
		entry.location = project.Items().size() == 1 ? _("1 comparison") : strutils::format_string1(_("%1 comparisons"), strutils::to_str(project.Items().size()));
		return;
	}
	if (project.Items().empty())
		return;
	PathContext files;
	bool bRecurse = false;
	project.Items().front().GetPaths(files, bRecurse);
	for (int i = 0; i < files.GetSize(); ++i)
		entry.location += (i > 0 ? _T("  |  ") : _T("")) + files[i];
	entry.bFolder = files.GetSize() > 0 && paths::EndsWithSlash(files[0]);
}

}

namespace SessionStore
{

String GetFolder(Kind kind)
{
	const String parent = GetOptionsMgr()->GetInt(OPT_USERDATA_LOCATION) == 0 ? env::GetAppDataPath() : env::GetMyDocuments();
	return paths::ConcatPath(paths::ConcatPath(parent, EazyCompareUserDataFolder), kind == Kind::Session ? _T("Sessions") : _T("Workspaces"));
}

String GetPath(Kind kind, const String& name)
{
	const String path = paths::ConcatPath(GetFolder(kind), name);
	// A session saved before the new file type keeps its file
	const String oldPath = path + _T(".WinMerge");
	return paths::DoesPathExist(oldPath) == paths::IS_EXISTING_FILE ? oldPath : path + _T(".eazy");
}

String GetName(Kind kind, const String& path)
{
	const String folder = paths::AddTrailingSlash(GetFolder(kind));
	if (path.length() <= folder.length() || !SamePath(path.substr(0, folder.length()), folder))
		return _T("");
	return paths::RemoveExtension(path.substr(folder.length()));
}

bool IsStored(const String& path)
{
	return !GetName(Kind::Session, path).empty() || !GetName(Kind::Workspace, path).empty();
}

String CheckName(const String& name)
{
	if (name.empty())
		return _("Enter a name.");
	if (name.length() > 120)
		return _("The name is too long.");
	if (name.find_first_of(_T("/:*?\"<>|")) != String::npos || name.find(_T("..")) != String::npos ||
		name.find(_T("\\\\")) != String::npos || name.front() == '\\' || name.back() == '\\' || name.back() == '.')
		return _("The name cannot contain / : * ? \" < > | or two dots. Use \\ to put it in a folder.");
	// Windows sends files with these names to a device, so nothing would be saved
	for (const auto& item : strutils::split(name, '\\'))
	{
		const String part = strutils::trim_ws(String(item.data(), item.length()));
		const String stem = strutils::trim_ws(part.substr(0, part.find('.')));
		for (const tchar_t* device : { _T("CON"), _T("PRN"), _T("AUX"), _T("NUL") })
			if (strutils::compare_nocase(stem, device) == 0)
				return _("Windows does not allow this name. Choose another name.");
		if (stem.length() == 4 && stem[3] >= '1' && stem[3] <= '9' &&
			(strutils::compare_nocase(stem.substr(0, 3), _T("COM")) == 0 || strutils::compare_nocase(stem.substr(0, 3), _T("LPT")) == 0))
			return _("Windows does not allow this name. Choose another name.");
	}
	return _T("");
}

std::vector<Entry> List(Kind kind)
{
	std::vector<Entry> entries;
	std::error_code ec;
	const auto pinned = GetPinned();
	std::filesystem::recursive_directory_iterator it(GetFolder(kind), std::filesystem::directory_options::skip_permission_denied, ec), end;
	for (; !ec && it != end; it.increment(ec))
	{
		std::error_code ecFile; // one bad file does not hide the others
		if (!it->is_regular_file(ecFile) || !ProjectFile::IsProjectExtension(it->path().extension().wstring()))
			continue;
		Entry entry;
		entry.kind = kind;
		entry.path = it->path().wstring();
		entry.name = GetName(kind, entry.path);
		WIN32_FILE_ATTRIBUTE_DATA data{};
		if (GetFileAttributesEx(entry.path.c_str(), GetFileExInfoStandard, &data))
		{
			entry.time = data.ftLastWriteTime;
			entry.bLocked = (data.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0;
		}
		entry.bPinned = std::any_of(pinned.begin(), pinned.end(), [&](const String& path) { return SamePath(path, entry.path); });
		ReadDetails(entry);
		entries.push_back(std::move(entry));
	}
	std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return strutils::compare_nocase(a.name, b.name) < 0; });
	return entries;
}

bool Rename(const Entry& entry, const String& newName, String& error)
{
	const String path = GetPath(entry.kind, newName);
	if (path == entry.path)
		return true;
	if (!SamePath(path, entry.path) && paths::DoesPathExist(path) != paths::DOES_NOT_EXIST)
	{
		error = _("This name is already used.");
		return false;
	}
	paths::CreateIfNeeded(paths::GetParentPath(path));
	if (!MoveFile(entry.path.c_str(), path.c_str()))
	{
		error = GetSysError();
		return false;
	}
	if (entry.bPinned)
	{
		SetPinned(entry.path, false);
		SetPinned(path, true);
	}
	return true;
}

bool Delete(HWND hWnd, const Entry& entry)
{
	std::vector<tchar_t> from(entry.path.begin(), entry.path.end());
	from.resize(from.size() + 2);
	SHFILEOPSTRUCT op{ hWnd, FO_DELETE, from.data() };
	op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING;
	if (SHFileOperation(&op) != 0 || op.fAnyOperationsAborted)
		return false;
	SetPinned(entry.path, false);
	return true;
}

bool IsLocked(const String& path)
{
	const DWORD attributes = GetFileAttributes(path.c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) != 0;
}

bool SetLocked(const String& path, bool bLocked)
{
	const DWORD attributes = GetFileAttributes(path.c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && SetFileAttributes(path.c_str(),
		bLocked ? attributes | FILE_ATTRIBUTE_READONLY : attributes & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
}

void SetPinned(const String& path, bool bPinned)
{
	String text;
	for (const auto& item : GetPinned())
		if (!SamePath(item, path))
			text += item + _T("|");
	if (bPinned)
		text += path;
	GetOptionsMgr()->SaveOption(OPT_PINNED_SESSIONS, text);
}

String GetLastTabsPath()
{
	return paths::ConcatPath(paths::GetParentPath(GetFolder(Kind::Workspace)), _T("LastTabs.eazy"));
}

String GetUnsavedFolder()
{
	return paths::ConcatPath(paths::GetParentPath(GetLastTabsPath()), _T("Unsaved"));
}

bool OwnLastTabs(bool bTry /*= false*/)
{
	// Windows closes it at the end of the program, also after a crash
	static HANDLE s_hMutex = nullptr;
	if (s_hMutex == nullptr && bTry)
	{
		const HANDLE hMutex = CreateMutex(nullptr, FALSE, strutils::format(_T("Local\\EazyCompareTabs-%zx"), std::hash<String>{}(strutils::makelower(GetLastTabsPath()))).c_str());
		if (hMutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS)
			CloseHandle(hMutex);
		else
			s_hMutex = hMutex;
	}
	return s_hMutex != nullptr;
}

/** @brief Names of the copies that the file of the last tabs needs. @return false if the file cannot be read. */
static bool GetUsedText(std::set<std::string>& used)
{
	const String path = GetLastTabsPath();
	if (paths::DoesPathExist(path) != paths::IS_EXISTING_FILE)
		return true;
	try
	{
		ProjectFile project;
		if (!project.Read(path))
			return false;
		for (const auto& item : project.Items())
			for (const auto& text : item.GetUnsaved().texts)
				used.insert(text.copy);
		return true;
	}
	catch (const Poco::Exception&)
	{
		return false;
	}
}

bool HasUnsavedText()
{
	std::set<std::string> used;
	GetUsedText(used);
	return std::any_of(used.begin(), used.end(), [](const std::string& name) {
		return paths::DoesPathExist(paths::ConcatPath(GetUnsavedFolder(), ucr::toTString(name))) == paths::IS_EXISTING_FILE; });
}

void RemoveUnusedText()
{
	std::set<std::string> used;
	if (!GetUsedText(used))
		return;
	std::error_code ec;
	for (const auto& file : std::filesystem::directory_iterator(GetUnsavedFolder(), ec))
		if (used.count(ucr::toUTF8(file.path().filename().wstring())) == 0)
			DeleteFile(file.path().c_str());
}

String PutLastTabsAside()
{
	const String ending = COleDateTime::GetCurrentTime().Format(_T(" %Y-%m-%d %H%M%S")).GetString();
	const String path = GetLastTabsPath(), folder = GetUnsavedFolder();
	MoveFile(path.c_str(), (path + ending).c_str());
	std::error_code ec;
	if (!std::filesystem::exists(folder, ec) || std::filesystem::is_empty(folder, ec))
		return _T("");
	return MoveFile(folder.c_str(), (folder + ending).c_str()) ? folder + ending : folder;
}

void RemoveLastTabs()
{
	DeleteFile(GetLastTabsPath().c_str());
	RemoveUnusedText();
}

bool AskName(CWnd* pParent, const String& title, const String& prompt, String& name, bool bCheck /*= true*/)
{
	CNameDlg dlg(pParent, title, prompt, name, bCheck);
	if (dlg.DoModal() != IDOK)
		return false;
	name = dlg.GetName();
	return true;
}

}
