/**
 * @file  UpdateCheck.cpp
 *
 * @brief Looks for a newer version on GitHub and downloads its installer.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include "UpdateCheck.h"
#include <windows.h>
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <memory>
#include <sstream>
#include <vector>
#include "HashCalc.h"
#include "I18n.h"
#include "paths.h"
#include "unicoder.h"

#pragma comment(lib, "winhttp.lib")

// The same names as in Installer/EazyCompare/MakePackage.ps1
#if defined(_M_ARM64)
#define EAZY_PLATFORM "arm64"
#elif defined(_M_IX86)
#define EAZY_PLATFORM "x86"
#else
#define EAZY_PLATFORM "x64"
#endif

namespace UpdateCheck
{
namespace
{
const char TagPrefix[] = "eazy-v";
// The number of the project on GitHub. Unlike its name, it never changes.
const char RepositoryPath[] = "/repositories/1508761797";
// Only for opening a page in the browser
const char Repository[] = "storiesopen/EazyCompare";
constexpr unsigned long long MaxInstallerSize = 500ULL * 1024 * 1024;

struct InternetCloser { void operator()(HINTERNET h) const { WinHttpCloseHandle(h); } };
using InternetHandle = std::unique_ptr<void, InternetCloser>;

/**
 * @brief Get a file with HTTPS.
 * @param [in] onData Gets each part and the total size, 0 if it is not known. It returns false to stop.
 * @return HTTP status, 0 if there was no complete answer.
 */
DWORD Get(const std::wstring& host, const std::wstring& path, const std::function<bool(const char*, DWORD, unsigned long long)>& onData)
{
	const InternetHandle session(WinHttpOpen(L"EazyCompare", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
	if (session == nullptr)
		return 0;
	WinHttpSetTimeouts(session.get(), 10000, 10000, 15000, 15000);
#ifdef EAZY_UPDATE_TEST
	// Only for a test build: a server on this computer
	const InternetHandle connection(WinHttpConnect(session.get(), L"127.0.0.1", 8899, 0));
	const DWORD flags = 0;
#else
	const InternetHandle connection(WinHttpConnect(session.get(), host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
	const DWORD flags = WINHTTP_FLAG_SECURE;
#endif
	if (connection == nullptr)
		return 0;
	const InternetHandle request(WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
	if (request == nullptr)
		return 0;
	// GitHub sends downloads to another of its servers, but never to one without HTTPS
	DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
	WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy);
	if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(request.get(), nullptr))
		return 0;
	DWORD status = 0, size = sizeof status;
	if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
		return 0;
	if (status != 200)
		return status;
	wchar_t length[32]{};
	size = sizeof length;
	unsigned long long total = 0;
	if (WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, length, &size, WINHTTP_NO_HEADER_INDEX))
		total = _wcstoui64(length, nullptr, 10);
	std::vector<char> buffer(64 * 1024);
	unsigned long long received = 0;
	for (;;)
	{
		DWORD read = 0;
		if (!WinHttpReadData(request.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &read))
			return 0;
		if (read == 0)
			return total == 0 || received == total ? status : 0;
		received += read;
		if (!onData(buffer.data(), read, total))
			return 0;
	}
}

DWORD GetText(const std::wstring& host, const std::wstring& path, std::string& text)
{
	return Get(host, path, [&](const char* data, DWORD size, unsigned long long) {
		text.append(data, size);
		return text.size() < 4 * 1024 * 1024;
	});
}

std::wstring GetDownloadPath(const std::string& repository, const Version& version, const std::string& fileName)
{
	return ucr::toUTF16(ucr::toTString("/" + repository + "/releases/download/" + TagPrefix + ToString(version) + "/" + fileName));
}

/** @brief SHA-256 of an open file, in lower case. */
std::string GetHash(HANDLE hFile)
{
	const LARGE_INTEGER zero{};
	std::vector<uint8_t> hash;
	std::string text;
	if (SetFilePointerEx(hFile, zero, nullptr, FILE_BEGIN) && CalculateHashValue(hFile, L"SHA256", hash) >= 0)
	{
		for (const uint8_t byte : hash)
		{
			char hex[3];
			sprintf_s(hex, "%02x", byte);
			text += hex;
		}
	}
	return text;
}

/** @brief The checked installer stays open for reading, so that no other program can change it before it starts. */
std::atomic<HANDLE> s_hInstaller = nullptr;
}

void RemoveOldInstallers()
{
	tchar_t temp[MAX_PATH + 1]{};
	if (GetTempPath(MAX_PATH + 1, temp) == 0)
		return;
	auto forEach = [](const String& pattern, const std::function<void(const String&)>& action) {
		WIN32_FIND_DATA data{};
		const HANDLE h = FindFirstFile(pattern.c_str(), &data);
		if (h == INVALID_HANDLE_VALUE)
			return;
		do
		{
			action(data.cFileName);
		} while (FindNextFile(h, &data));
		FindClose(h);
	};
	forEach(paths::ConcatPath(temp, _T("EazyCompare_Update_*")), [&](const String& name) {
		const String folder = paths::ConcatPath(temp, name);
		forEach(paths::ConcatPath(folder, _T("EazyCompare-*-Setup.exe")), [&](const String& file) { DeleteFile(paths::ConcatPath(folder, file).c_str()); });
		RemoveDirectory(folder.c_str());
	});
}

std::optional<Version> ParseVersion(const std::string& text)
{
	Version version{ 0, 0, 0, NoBeta };
	size_t pos = 0;
	auto readNumber = [&](int& number) {
		const size_t start = pos;
		while (pos < text.length() && text[pos] >= '0' && text[pos] <= '9')
			++pos;
		number = atoi(text.substr(start, pos - start).c_str());
		return pos > start && pos - start <= 5;
	};
	for (size_t part = 0; part < 3; ++part)
	{
		if (part > 0 && (pos >= text.length() || text[pos++] != '.'))
			return std::nullopt;
		if (!readNumber(version[part]))
			return std::nullopt;
	}
	if (pos == text.length())
		return version;
	const std::string beta = "-beta.";
	if (text.compare(pos, beta.length(), beta) != 0)
		return std::nullopt;
	pos += beta.length();
	// Betas start at 1. The text must be the same again when it is written, because it is part of a file name.
	if (!readNumber(version[3]) || pos != text.length() || ToString(version) != text || version[3] == 0)
		return std::nullopt;
	return version;
}

std::string ToString(const Version& version)
{
	return std::to_string(version[0]) + "." + std::to_string(version[1]) + "." + std::to_string(version[2]) +
		(version[3] == NoBeta ? "" : "-beta." + std::to_string(version[3]));
}

bool WantsBeta(const std::string& current, bool bOption)
{
	const auto version = ParseVersion(current);
	return bOption || (version && (*version)[3] != NoBeta);
}

std::optional<Version> ParseRelease(const std::string& json, bool bBeta /*= false*/)
{
	const std::string key = "\"tag_name\"", start = std::string("\"") + TagPrefix;
	std::optional<Version> newest;
	for (size_t pos = json.find(key); pos != std::string::npos; pos = json.find(key, pos))
	{
		pos += key.length();
		while (pos < json.length() && (isspace(static_cast<unsigned char>(json[pos])) || json[pos] == ':'))
			++pos;
		if (json.compare(pos, start.length(), start) != 0)
			continue;
		pos += start.length();
		const size_t end = json.find('"', pos);
		if (end == std::string::npos)
			break;
		const auto version = ParseVersion(json.substr(pos, end - pos));
		// A beta is never offered to people who did not ask for it, also if it was published as a normal release by mistake
		if (version && (bBeta || (*version)[3] == NoBeta) && (!newest || *newest < *version))
			newest = version;
	}
	return newest;
}

std::string ParseRepository(const std::string& json, const Version& version)
{
	const std::string key = "\"html_url\"", start = "\"https://github.com/", end = std::string("/releases/tag/") + TagPrefix + ToString(version) + "\"";
	for (size_t pos = json.find(key); pos != std::string::npos; pos = json.find(key, pos))
	{
		pos += key.length();
		while (pos < json.length() && (isspace(static_cast<unsigned char>(json[pos])) || json[pos] == ':'))
			++pos;
		if (json.compare(pos, start.length(), start) != 0)
			continue;
		pos += start.length();
		// The owner and the name of the project, with the characters that GitHub allows
		const size_t last = json.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_./", pos);
		if (last == std::string::npos || last + 1 < pos + end.length() || json.compare(last + 1 - end.length(), end.length(), end) != 0)
			continue;
		const std::string repository = json.substr(pos, last + 1 - end.length() - pos);
		const size_t slash = repository.find('/');
		if (slash != std::string::npos && slash > 0 && slash + 1 < repository.length() && repository.find('/', slash + 1) == std::string::npos && repository.find("..") == std::string::npos)
			return repository;
	}
	return "";
}

std::string FindHash(const std::string& sums, const std::string& fileName)
{
	std::istringstream stream(sums);
	std::string line;
	while (std::getline(stream, line))
	{
		std::istringstream words(line);
		std::string hash, name, more;
		words >> hash >> name;
		if (name != fileName || words >> more || hash.length() != 64)
			continue;
		std::transform(hash.begin(), hash.end(), hash.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
		if (hash.find_first_not_of("0123456789abcdef") == std::string::npos)
			return hash;
	}
	return "";
}

std::string GetInstallerName(const Version& version)
{
	return "EazyCompare-" + ToString(version) + "-" EAZY_PLATFORM "-Setup.exe";
}

String GetReleaseURL(const Version& version)
{
	return ucr::toTString("https://github.com/" + std::string(Repository) + "/releases/tag/" + TagPrefix + ToString(version));
}

Result FindNewest(bool bBeta)
{
	std::string json;
	const DWORD status = GetText(L"api.github.com", ucr::toUTF16(ucr::toTString(std::string(RepositoryPath) + (bBeta ? "/releases?per_page=30" : "/releases/latest"))), json);
	Result result;
	if (status == 404)
	{
		result.status = Status::NoRelease;
	}
	else if (status == 200)
	{
		if (const auto version = ParseRelease(json, bBeta))
		{
			result.status = Status::Found;
			result.version = *version;
		}
	}
	return result;
}

Version ChooseVersion(const Version& offered, const Result& newest)
{
	return newest.status == Status::Found && newest.version > offered ? newest.version : offered;
}

String Download(const Version& version, const std::function<bool(unsigned long long, unsigned long long)>& onProgress, String& error)
{
	error = _("The update could not be downloaded");
	const std::string name = GetInstallerName(version);
	std::string json, sums;
	if (GetText(L"api.github.com", ucr::toUTF16(ucr::toTString(std::string(RepositoryPath) + "/releases/tags/" + TagPrefix + ToString(version))), json) != 200)
		return _T("");
	const std::string repository = ParseRepository(json, version);
	if (repository.empty() || GetText(L"github.com", GetDownloadPath(repository, version, "SHA256.txt"), sums) != 200)
		return _T("");
	const std::string expected = FindHash(sums, name);
	if (expected.empty())
	{
		error = _("The update has no checksum, so it was not downloaded");
		return _T("");
	}
	tchar_t temp[MAX_PATH + 1]{};
	if (GetTempPath(MAX_PATH + 1, temp) == 0)
		return _T("");
	if (const HANDLE hOld = s_hInstaller.exchange(nullptr))
		CloseHandle(hOld);
	RemoveOldInstallers();
	// A new folder that nobody else can have prepared. The own temporary folder is not used, because it is emptied when the program ends.
	GUID guid{};
	if (FAILED(CoCreateGuid(&guid)))
		return _T("");
	const String folder = paths::ConcatPath(temp, strutils::format(_T("EazyCompare_Update_%08lx%04x%04x"), guid.Data1, guid.Data2, guid.Data3));
	if (!CreateDirectory(folder.c_str(), nullptr))
		return _T("");
	const String path = paths::ConcatPath(folder, ucr::toTString(name));
	// It stays open for reading until the check is done, so that no other program can change it
	const HANDLE hFile = CreateFile(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		RemoveDirectory(folder.c_str());
		return _T("");
	}
	bool bStopped = false, bWritten = true, bOk = false;
	// A broken connection or a damaged file gets another chance
	for (int attempt = 1; attempt <= 3 && !bOk && !bStopped && bWritten; ++attempt)
	{
		const LARGE_INTEGER zero{};
		if (attempt > 1)
			Sleep(2000);
		if (!SetFilePointerEx(hFile, zero, nullptr, FILE_BEGIN) || !SetEndOfFile(hFile))
			break;
		unsigned long long received = 0;
		const DWORD status = Get(L"github.com", GetDownloadPath(repository, version, name), [&](const char* data, DWORD size, unsigned long long total) {
			DWORD written = 0;
			bWritten = WriteFile(hFile, data, size, &written, nullptr) && written == size;
			received += size;
			bStopped = !onProgress(received, total);
			return bWritten && !bStopped && received <= MaxInstallerSize && total <= MaxInstallerSize;
		});
		if (status == 200)
		{
			bOk = GetHash(hFile) == expected;
			if (!bOk)
				error = _("The downloaded file was damaged and has been deleted");
		}
		else if (bStopped)
		{
			error.clear();
		}
		else if (!bWritten)
		{
			error = _("The update could not be saved. Is the disk full?");
		}
		else
		{
			error = _("The download was interrupted");
		}
	}
	CloseHandle(hFile);
	if (bOk)
	{
		// Windows cannot start a file that is open for writing
		const HANDLE hInstaller = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		bOk = hInstaller != INVALID_HANDLE_VALUE && GetHash(hInstaller) == expected;
		if (bOk)
			s_hInstaller = hInstaller;
		else if (hInstaller != INVALID_HANDLE_VALUE)
			CloseHandle(hInstaller);
	}
	if (!bOk)
	{
		DeleteFile(path.c_str());
		RemoveDirectory(folder.c_str());
		return _T("");
	}
	error.clear();
	return path;
}

}
