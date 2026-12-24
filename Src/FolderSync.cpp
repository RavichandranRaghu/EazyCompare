/**
 * @file  FolderSync.cpp
 *
 * @brief Rules and file operations of Folder Sync, without any window.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include "FolderSync.h"
#include "I18n.h"
#include "paths.h"
#include <algorithm>
#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <wrl/implements.h>

using Microsoft::WRL::ComPtr;

namespace FolderSync
{

namespace
{
/** @brief The Recycle Bin is slow, so files are put there together. */
constexpr size_t BatchSize = 50;

/** @brief Times on some drives are kept in steps of two seconds. */
constexpr long long TimeTolerance = 2LL * 10000000;

/** @brief Does a name end with a dot or a space? Without the long form of the path, Windows uses the file "a" for "a.". */
bool HasTrailingDotOrSpace(const String& path)
{
	for (size_t start = 0; start < path.length(); )
	{
		const size_t end = (std::min)(path.find_first_of(_T("\\/"), start), path.length());
		const String name = path.substr(start, end - start);
		if (!name.empty() && (name.back() == '.' || name.back() == ' ') && name != _T(".") && name != _T(".."))
			return true;
		start = end + 1;
	}
	return false;
}

/** @brief Path that can be longer than 260 characters, or have names that end with a dot or a space. */
String LongPath(const String& path)
{
	if (path.compare(0, 4, _T("\\\\?\\")) == 0 || (path.length() < 240 && !HasTrailingDotOrSpace(path)))
		return path;
	return path.compare(0, 2, _T("\\\\")) == 0 ? _T("\\\\?\\UNC") + path.substr(1) : _T("\\\\?\\") + path;
}

String GetErrorText(DWORD error)
{
	tchar_t* text = nullptr;
	FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0,
		reinterpret_cast<LPTSTR>(&text), 0, nullptr);
	const String result = text != nullptr ? strutils::trim_ws(text) : strutils::format(_T("%u"), error);
	LocalFree(text);
	return result;
}

bool IsUnchanged(const Item& before, const Item& now)
{
	return !before.bUnknown && !now.bUnknown && before.bExists == now.bExists && (!now.bExists || (before.bFolder == now.bFolder && before.bLink == now.bLink &&
		(now.bFolder || (before.size == now.size && before.time == now.time))));
}

/** @brief Stops the shell when a file would be deleted for good instead of going to the Recycle Bin. */
class RecycleOnlySink : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IFileOperationProgressSink>
{
public:
	STDMETHOD(StartOperations)() override { return S_OK; }
	STDMETHOD(FinishOperations)(HRESULT) override { return S_OK; }
	STDMETHOD(PreRenameItem)(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
	STDMETHOD(PostRenameItem)(DWORD, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK; }
	STDMETHOD(PreMoveItem)(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
	STDMETHOD(PostMoveItem)(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK; }
	STDMETHOD(PreCopyItem)(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
	STDMETHOD(PostCopyItem)(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK; }
	STDMETHOD(PreDeleteItem)(DWORD dwFlags, IShellItem*) override { return (dwFlags & TSF_DELETE_RECYCLE_IF_POSSIBLE) != 0 ? S_OK : E_ABORT; }
	STDMETHOD(PostDeleteItem)(DWORD, IShellItem*, HRESULT, IShellItem*) override { return S_OK; }
	STDMETHOD(PreNewItem)(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
	STDMETHOD(PostNewItem)(DWORD, IShellItem*, LPCWSTR, LPCWSTR, DWORD, HRESULT, IShellItem*) override { return S_OK; }
	STDMETHOD(UpdateProgress)(UINT, UINT) override { return S_OK; }
	STDMETHOD(ResetTimer)() override { return S_OK; }
	STDMETHOD(PauseTimer)() override { return S_OK; }
	STDMETHOD(ResumeTimer)() override { return S_OK; }
};

/**
 * @brief Put files in the Recycle Bin.
 * @return an error text for each file, empty if it is gone.
 */
std::vector<String> RecycleFiles(const std::vector<String>& files)
{
	ComPtr<IFileOperation> operation;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&operation))) &&
		SUCCEEDED(operation->SetOperationFlags(FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_ALLOWUNDO | FOF_NO_CONNECTED_ELEMENTS | FOFX_RECYCLEONDELETE)))
	{
		const auto sink = Microsoft::WRL::Make<RecycleOnlySink>();
		int nCount = 0;
		for (const String& file : files)
		{
			ComPtr<IShellItem> item;
			// The shell would take the file "a" for "a."
			if (!HasTrailingDotOrSpace(file) && SUCCEEDED(SHCreateItemFromParsingName(file.c_str(), nullptr, IID_PPV_ARGS(&item))) && SUCCEEDED(operation->DeleteItem(item.Get(), sink.Get())))
				++nCount;
		}
		if (nCount > 0)
			operation->PerformOperations();
	}
	// What counts is whether the files are gone. The sink stops everything that would not go to the Recycle Bin.
	std::vector<String> errors;
	for (const String& file : files)
	{
		const Item item = ReadItem(file);
		errors.push_back(item.bExists || item.bUnknown ? _("It cannot be put in the Recycle Bin, so nothing was changed.") : String());
	}
	return errors;
}

String CreateFolder(const String& path)
{
	// ReadItem does not find the root of a drive
	const DWORD attributes = GetFileAttributes(LongPath(path).c_str());
	if (attributes != INVALID_FILE_ATTRIBUTES)
		return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0 ? String() : _("There is a file with the name of the folder.");
	const String parent = paths::GetParentPath(path);
	if (!parent.empty() && parent.length() < path.length())
	{
		const String error = CreateFolder(parent);
		if (!error.empty())
			return error;
	}
	return CreateDirectory(LongPath(path).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS ? String() : GetErrorText(GetLastError());
}

DWORD CALLBACK OnCopyProgress(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD, HANDLE, HANDLE, LPVOID pCancel)
{
	return *static_cast<std::atomic<bool>*>(pCancel) ? PROGRESS_CANCEL : PROGRESS_CONTINUE;
}

/** @brief A file that is copied beside its target, but does not have the final name yet. */
String GetTempName(const String& path) { return path + _T(".eazysync"); }

void RemoveTemp(const String& path)
{
	SetFileAttributes(LongPath(GetTempName(path)).c_str(), FILE_ATTRIBUTE_NORMAL);
	DeleteFile(LongPath(GetTempName(path)).c_str());
}

/** @brief Copy a file beside its target. The new file is complete before the old one is touched. */
String PrepareCopy(const String& from, const String& to, const Item& source, const Item& target, std::atomic<bool>& bCancel)
{
	if (!IsUnchanged(source, ReadItem(from)) || !IsUnchanged(target, ReadItem(to)))
		return _("The file was changed after the comparison. Compare again.");
	if (target.bExists && (GetFileAttributes(LongPath(to).c_str()) & FILE_ATTRIBUTE_READONLY) != 0)
		return _("The file that would be replaced is read-only.");
	const String error = CreateFolder(paths::GetParentPath(to));
	if (!error.empty())
		return error;
	// It can be the only copy of the new file, so it is never removed here
	if (ReadItem(GetTempName(to)).bExists)
		return strutils::format_string1(_("Left from an earlier synchronization. Check this file, then delete it: %1"), GetTempName(to));
	if (!CopyFileEx(LongPath(from).c_str(), LongPath(GetTempName(to)).c_str(), OnCopyProgress, &bCancel, nullptr, COPY_FILE_FAIL_IF_EXISTS))
	{
		const DWORD code = GetLastError();
		if (code != ERROR_FILE_EXISTS)
			RemoveTemp(to);
		return code == ERROR_REQUEST_ABORTED ? _("Cancelled") : GetErrorText(code);
	}
	if (IsUnchanged(source, ReadItem(from)) && ReadItem(GetTempName(to)).size == source.size)
		return String();
	RemoveTemp(to);
	return _("The file was changed while it was copied.");
}

/** @brief Give a prepared copy its final name. */
String FinishCopy(const String& to, bool bReplace, bool bRecycled)
{
	if (MoveFileEx(LongPath(GetTempName(to)).c_str(), LongPath(to).c_str(), MOVEFILE_WRITE_THROUGH | (bReplace ? MOVEFILE_REPLACE_EXISTING : 0)))
		return String();
	const String error = GetErrorText(GetLastError());
	if (bRecycled)
		return error + _T(" ") + strutils::format_string1(_("The new file is %1, the old one is in the Recycle Bin."), GetTempName(to));
	RemoveTemp(to);
	return error;
}

void SetFailed(Entry& entry, const String& error)
{
	entry.result = error.empty() ? Result::Done : Result::Failed;
	entry.error = error;
}

bool IsDelete(Action action) { return action == Action::DeleteLeft || action == Action::DeleteRight; }
bool IsCopy(Action action) { return action == Action::CopyLeft || action == Action::CopyRight; }

/** @brief Can the folder be reached? False after a drive or network connection is lost. */
bool IsFolder(const String& path)
{
	const DWORD attributes = GetFileAttributes(LongPath(path).c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

/** @brief The real folder in lower case, also if the path goes through a link or a mapped name. */
String GetRealPath(const String& path)
{
	tchar_t buffer[4096]{};
	String full = path;
	const DWORD length = GetFullPathName(path.c_str(), static_cast<DWORD>(std::size(buffer)), buffer, nullptr);
	if (length > 0 && length < std::size(buffer))
		full = buffer;
	const HANDLE h = CreateFile(LongPath(full).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
	if (h != INVALID_HANDLE_VALUE)
	{
		const DWORD final = GetFinalPathNameByHandle(h, buffer, static_cast<DWORD>(std::size(buffer)), 0);
		if (final > 0 && final < std::size(buffer))
			full = buffer;
		CloseHandle(h);
	}
	while (!full.empty() && (full.back() == '\\' || full.back() == '/'))
		full.pop_back();
	return strutils::makelower(full) + _T("\\");
}
}

Item ReadItem(const String& path)
{
	Item item;
	WIN32_FIND_DATA data{};
	const HANDLE h = FindFirstFile(LongPath(path).c_str(), &data);
	if (h == INVALID_HANDLE_VALUE)
	{
		// For example access denied, or the network is gone
		const DWORD error = GetLastError();
		item.bUnknown = error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND;
		return item;
	}
	FindClose(h);
	item.bExists = true;
	item.bFolder = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
	item.bLink = (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 && IsReparseTagNameSurrogate(data.dwReserved0);
	item.time = (static_cast<long long>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
	item.size = item.bFolder ? 0 : (static_cast<long long>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
	return item;
}

void Decide(Entry& entry, Mode mode)
{
	entry.action = Action::None;
	if (entry.bBlocked)
		return;
	if (entry.left.bExists && entry.right.bExists)
	{
		if (entry.left.bFolder != entry.right.bFolder)
		{
			entry.reason = Reason::NotCompared;
			return;
		}
		if (entry.bSame || entry.left.bFolder)
		{
			entry.reason = Reason::Same;
			return;
		}
		const long long difference = entry.left.time - entry.right.time;
		const int newer = difference > TimeTolerance ? -1 : difference < -TimeTolerance ? 1 : 0; // -1 left, 1 right
		if (mode == Mode::MirrorRight || mode == Mode::MirrorLeft)
		{
			entry.action = mode == Mode::MirrorRight ? Action::CopyRight : Action::CopyLeft;
			entry.reason = newer == 0 ? Reason::Different : newer < 0 ? Reason::NewerLeft : Reason::NewerRight;
			return;
		}
		if (newer == 0)
		{
			entry.reason = Reason::SameTime;
			return;
		}
		entry.reason = newer < 0 ? Reason::NewerLeft : Reason::NewerRight;
		if (newer < 0 ? mode == Mode::UpdateLeft : mode == Mode::UpdateRight)
			entry.reason = Reason::TargetNewer;
		else
			entry.action = newer < 0 ? Action::CopyRight : Action::CopyLeft;
		return;
	}
	const bool bLeft = entry.left.bExists;
	entry.reason = bLeft ? Reason::OnlyLeft : Reason::OnlyRight;
	switch (mode)
	{
	case Mode::UpdateRight: entry.action = bLeft ? Action::CopyRight : Action::None; break;
	case Mode::UpdateLeft:  entry.action = bLeft ? Action::None : Action::CopyLeft; break;
	case Mode::UpdateBoth:  entry.action = bLeft ? Action::CopyRight : Action::CopyLeft; break;
	case Mode::MirrorRight: entry.action = bLeft ? Action::CopyRight : Action::DeleteRight; break;
	case Mode::MirrorLeft:  entry.action = bLeft ? Action::DeleteLeft : Action::CopyLeft; break;
	}
}

bool IsPossible(const Entry& entry, Action action)
{
	if (action == Action::None)
		return true;
	if (entry.bBlocked || (entry.left.bExists && entry.right.bExists && (entry.left.bFolder || entry.right.bFolder)))
		return false;
	switch (action)
	{
	case Action::CopyRight:
	case Action::DeleteLeft:  return entry.left.bExists;
	case Action::CopyLeft:
	case Action::DeleteRight: return entry.right.bExists;
	default: return false;
	}
}

Summary Summarize(const std::vector<Entry>& entries)
{
	Summary summary;
	for (const Entry& entry : entries)
	{
		if (entry.action == Action::None || entry.IsFolder())
			continue;
		switch (entry.action)
		{
		case Action::CopyRight:
			++summary.copyRight;
			summary.replaceRight += entry.right.bExists ? 1 : 0;
			summary.bytes += entry.left.size;
			break;
		case Action::CopyLeft:
			++summary.copyLeft;
			summary.replaceLeft += entry.left.bExists ? 1 : 0;
			summary.bytes += entry.right.size;
			break;
		case Action::DeleteLeft:  ++summary.deleteLeft; break;
		case Action::DeleteRight: ++summary.deleteRight; break;
		default: break;
		}
	}
	return summary;
}

bool Overlap(const String& left, const String& right)
{
	const String a = GetRealPath(left), b = GetRealPath(right);
	return a.compare(0, b.length(), b) == 0 || b.compare(0, a.length(), a) == 0;
}

bool IsInside(const String& path, const String& folder)
{
	const String real = GetRealPath(folder);
	return GetRealPath(path).compare(0, real.length(), real) == 0;
}

bool Run(const String& left, const String& right, std::vector<Entry>& entries, const Options& options,
	std::atomic<bool>& bCancel, const std::function<void(size_t)>& onEntry)
{
	bool bOk = true;
	auto finish = [&](size_t i, const String& error) {
		SetFailed(entries[i], error);
		bOk = bOk && error.empty();
		onEntry(i);
	};
	// New folders and copies. Files that are replaced wait until the old ones are in the Recycle Bin.
	std::vector<std::pair<size_t, String>> waiting;
	auto replaceWaiting = [&]() {
		std::vector<String> old;
		std::vector<size_t> ready;
		for (size_t k = 0; k < waiting.size(); ++k)
		{
			const auto& [i, to] = waiting[k];
			const Entry& entry = entries[i];
			if (bCancel)
			{
				RemoveTemp(to);
			}
			else if (IsUnchanged(entry.action == Action::CopyRight ? entry.right : entry.left, ReadItem(to)))
			{
				old.push_back(to);
				ready.push_back(k);
			}
			else
			{
				RemoveTemp(to);
				finish(i, _("The file was changed after the comparison. Compare again."));
			}
		}
		const std::vector<String> errors = RecycleFiles(old);
		for (size_t n = 0; n < old.size(); ++n)
		{
			if (!errors[n].empty())
				RemoveTemp(old[n]);
			finish(waiting[ready[n]].first, errors[n].empty() ? FinishCopy(old[n], false, true) : errors[n]);
		}
		waiting.clear();
	};
	for (size_t i = 0; i < entries.size() && !bCancel; ++i)
	{
		Entry& entry = entries[i];
		if (!IsCopy(entry.action))
			continue;
		const bool bToRight = entry.action == Action::CopyRight;
		const String from = paths::ConcatPath(bToRight ? left : right, entry.path), to = paths::ConcatPath(bToRight ? right : left, entry.path);
		if (entry.IsFolder())
		{
			finish(i, CreateFolder(to));
			continue;
		}
		const Item& target = bToRight ? entry.right : entry.left;
		const String error = PrepareCopy(from, to, bToRight ? entry.left : entry.right, target, bCancel);
		if (!error.empty())
		{
			finish(i, error);
		}
		else if (target.bExists && !options.bRecycleBin && !IsUnchanged(target, ReadItem(to)))
		{
			RemoveTemp(to);
			finish(i, _("The file was changed after the comparison. Compare again."));
		}
		else if (!target.bExists || !options.bRecycleBin)
		{
			finish(i, FinishCopy(to, target.bExists, false));
		}
		else
		{
			waiting.emplace_back(i, to);
		}
		if (waiting.size() >= BatchSize)
			replaceWaiting();
	}
	replaceWaiting();
	// Files that are deleted, then the empty folders, the inner ones first
	std::vector<size_t> deletes;
	for (size_t i = 0; i < entries.size(); ++i)
		if (IsDelete(entries[i].action))
			deletes.push_back(i);
	std::stable_sort(deletes.begin(), deletes.end(), [&](size_t a, size_t b) {
		const bool bFolderA = entries[a].IsFolder(), bFolderB = entries[b].IsFolder();
		return bFolderA != bFolderB ? !bFolderA : bFolderA && entries[a].path.length() > entries[b].path.length();
	});
	const bool bCopied = bOk;
	std::vector<size_t> files;
	auto deleteFiles = [&]() {
		std::vector<String> names;
		for (size_t i : files)
			names.push_back(paths::ConcatPath(entries[i].action == Action::DeleteLeft ? left : right, entries[i].path));
		const std::vector<String> errors = RecycleFiles(names);
		for (size_t n = 0; n < files.size(); ++n)
			finish(files[n], errors[n]);
		files.clear();
	};
	for (size_t i : deletes)
	{
		if (bCancel)
			break;
		// The folders come after all files
		if (files.size() >= BatchSize || (!files.empty() && entries[i].IsFolder()))
			deleteFiles();
		Entry& entry = entries[i];
		if (!bCopied)
		{
			finish(i, _("Not deleted, because a file could not be copied."));
			continue;
		}
		const bool bLeft = entry.action == Action::DeleteLeft;
		const String path = paths::ConcatPath(bLeft ? left : right, entry.path);
		const Item& before = bLeft ? entry.left : entry.right;
		const Item now = ReadItem(path);
		// A file is only deleted while the other side is still as it was compared. A folder that cannot be read is not empty.
		const String otherRoot = bLeft ? right : left;
		if (now.bLink || !IsUnchanged(before, now) ||
			!IsFolder(otherRoot) || !IsUnchanged(bLeft ? entry.right : entry.left, ReadItem(paths::ConcatPath(otherRoot, entry.path))))
		{
			finish(i, _("The file was changed after the comparison. Compare again."));
		}
		else if (!entry.IsFolder())
		{
			if (options.bRecycleBin)
				files.push_back(i);
			else
				finish(i, DeleteFile(LongPath(path).c_str()) ? String() : GetErrorText(GetLastError()));
		}
		else if (RemoveDirectory(LongPath(path).c_str()))
		{
			finish(i, String());
		}
		else if (GetLastError() == ERROR_DIR_NOT_EMPTY)
		{
			// Files that were not compared are never deleted
			entry.result = Result::Kept;
			entry.error = _("Kept, because it is not empty.");
			onEntry(i);
		}
		else
		{
			finish(i, GetErrorText(GetLastError()));
		}
	}
	if (!files.empty() && !bCancel)
		deleteFiles();
	return bOk && !bCancel;
}

}
