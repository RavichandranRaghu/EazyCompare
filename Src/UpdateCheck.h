/**
 * @file  UpdateCheck.h
 *
 * @brief Looks for a newer version on GitHub and downloads its installer.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <array>
#include <atomic>
#include <functional>
#include <optional>
#include <string>
#include "UnicodeString.h"

namespace UpdateCheck
{
	using Version = std::array<int, 3>;

	/** @brief Read "1.2.3". Nothing else is accepted, because the text becomes part of an address and a file name. */
	std::optional<Version> ParseVersion(const std::string& text);
	std::string ToString(const Version& version);
	/** @brief Version of the newest release in the answer of GitHub, from its tag such as eazy-v1.2.3. */
	std::optional<Version> ParseRelease(const std::string& json);
	/** @brief SHA-256 of a file in the text of SHA256.txt, in lower case. Empty if it is not listed. */
	std::string FindHash(const std::string& sums, const std::string& fileName);
	std::string GetInstallerName(const Version& version);
	String GetReleaseURL(const Version& version);

	enum class Status { Found, NoRelease, Failed };
	struct Result
	{
		Status status = Status::Failed;
		Version version{};
	};
	/** @brief Ask GitHub for the newest release. Call it in another thread, it can take some seconds. */
	Result FindNewest();

	/** @brief Delete the installers that earlier updates left in the temporary folder. One that is ready to start is kept. */
	void RemoveOldInstallers();

	/**
	 * @brief Download the installer of a version and check it against the SHA-256 of the release.
	 * @param [in] onProgress Gets the received and the total bytes. The total is 0 if it is not known.
	 * @param [out] error Text for the user. Empty if the user stopped the download.
	 * @return Path of the installer, empty if it failed.
	 */
	String Download(const Version& version, const std::function<bool(unsigned long long, unsigned long long)>& onProgress, String& error);
}
