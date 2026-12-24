/**
 * @file  GitFile.cpp
 *
 * @brief Read an older version of a file from Git.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "StdAfx.h"
#include "GitFile.h"
#include "paths.h"
#include "unicoder.h"
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace GitFile
{

bool IsValidRevision(const String& revision)
{
	return !revision.empty() && revision.length() < 200 && revision[0] != '-' && std::all_of(revision.begin(), revision.end(), [](tchar_t ch) {
		return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || _tcschr(_T("._/~^@{}-"), ch) != nullptr; });
}

/** @brief Find git.exe in PATH only, never in the folder of the compared file. */
static String FindGit()
{
	std::vector<tchar_t> buffer(32767);
	GetEnvironmentVariable(_T("PATH"), buffer.data(), static_cast<DWORD>(buffer.size()));
	for (const auto& item : strutils::split(StringView(buffer.data()), ';'))
	{
		String folder = strutils::trim_ws(String(item.data(), item.length()));
		strutils::replace(folder, _T("\""), _T(""));
		if (!paths::IsPathAbsolute(folder))
			continue;
		const String path = paths::ConcatPath(folder, _T("git.exe"));
		if (paths::DoesPathExist(path) == paths::IS_EXISTING_FILE)
			return path;
	}
	return _T("");
}

String Export(const String& path, const String& revision, const String& target)
{
	const String git = FindGit();
	if (git.empty())
		return _("Git was not found. Install Git and start Eazy Compare again.");
	if (!IsValidRevision(revision) || path.find('"') != String::npos)
		return _("This revision name cannot be used.");
	SECURITY_ATTRIBUTES sa{ sizeof sa, nullptr, TRUE };
	const HANDLE hOut = CreateFile(target.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
	HANDLE hErrRead = nullptr, hErrWrite = nullptr;
	if (hOut == INVALID_HANDLE_VALUE)
		return GetSysError();
	if (!CreatePipe(&hErrRead, &hErrWrite, &sa, 0))
	{
		const String pipeError = GetSysError();
		CloseHandle(hOut);
		return pipeError;
	}
	SetHandleInformation(hErrRead, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFO si{ sizeof si };
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdOutput = hOut;
	si.hStdError = hErrWrite;
	PROCESS_INFORMATION pi{};
	const String folder = paths::GetParentPath(path);
	// The filters give the same line endings as the file in the folder
	String command = _T("\"") + git + _T("\" --no-pager cat-file --filters \"") + revision + _T(":./") + paths::FindFileName(path) + _T("\"");
	// git.exe starts other programs, which are stopped together with it
	const HANDLE hJob = CreateJobObject(nullptr, nullptr);
	const BOOL bStarted = CreateProcess(git.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, folder.c_str(), &si, &pi);
	const String startError = bStarted ? String() : GetSysError();
	CloseHandle(hOut);
	CloseHandle(hErrWrite);
	std::string error;
	DWORD nExit = 1;
	bool bTimeout = false;
	if (bStarted)
	{
		const bool bInJob = hJob != nullptr && AssignProcessToJobObject(hJob, pi.hProcess);
		ResumeThread(pi.hThread);
		const ULONGLONG nStart = GetTickCount64();
		for (bool bEnded = false; !bEnded && !bTimeout; )
		{
			bEnded = WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0;
			char buffer[1024];
			DWORD nRead = 0, nAvailable = 0;
			while (PeekNamedPipe(hErrRead, nullptr, 0, nullptr, &nAvailable, nullptr) && nAvailable > 0 &&
				ReadFile(hErrRead, buffer, sizeof buffer, &nRead, nullptr) && nRead > 0)
				error.append(buffer, nRead);
			bTimeout = !bEnded && GetTickCount64() - nStart > 30000;
		}
		if (bTimeout)
		{
			if (!bInJob || !TerminateJobObject(hJob, 1))
				TerminateProcess(pi.hProcess, 1);
			WaitForSingleObject(pi.hProcess, 5000);
		}
		GetExitCodeProcess(pi.hProcess, &nExit);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
	CloseHandle(hErrRead);
	if (hJob != nullptr)
		CloseHandle(hJob);
	if (!bStarted)
		return startError;
	if (bTimeout)
		return _("Git did not answer in 30 seconds.");
	return nExit == 0 ? String() : _("Git cannot read this version:") + _T("\n") + ucr::toTString(error);
}

}
