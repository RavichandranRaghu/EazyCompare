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
#include <climits>
#include <functional>
#include <optional>
#include <string>
#include "UnicodeString.h"

namespace UpdateCheck
{
	/** @brief The fourth number is the one of a beta version. A finished version has NoBeta there, so it is newer than its betas. */
	using Version = std::array<int, 4>;
	constexpr int NoBeta = INT_MAX;

	/** @brief Read "1.2.3" or "1.2.3-beta.1". Nothing else is accepted, because the text becomes part of an address and a file name. */
	std::optional<Version> ParseVersion(const std::string& text);
	std::string ToString(const Version& version);
	/** @brief Are betas looked for? A beta always finds the next one. Otherwise it would call itself the newest version. */
	bool WantsBeta(const std::string& current, bool bOption);
	/** @brief The highest version in an answer of GitHub with one or more releases, from tags such as eazy-v1.2.3. */
	std::optional<Version> ParseRelease(const std::string& json, bool bBeta = false);
	/** @brief The current "owner/name" of the project in an answer of GitHub with this release. Empty if it is not there. */
	std::string ParseRepository(const std::string& json, const Version& version);
	/** @brief SHA-256 of a file in the text of SHA256.txt, in lower case. Empty if it is not listed. */
	std::string FindHash(const std::string& sums, const std::string& fileName);
	std::string GetInstallerName(const Version& version);
	String GetReleaseURL(const Version& version);

	enum class Status { Found, NoRelease, Failed };
	struct Result
	{
		Status status = Status::Failed;
		Version version{};
		std::string repository; /**< Current "owner/name" of the project on GitHub */
	};
	/**
	 * @brief Ask GitHub for the newest release. Call it in another thread, it can take some seconds.
	 * @param [in] bBeta Beta versions are wanted too.
	 */
	Result FindNewest(bool bBeta);
	/** @brief The release to download. The offered one can be hours old, and a newer one can have replaced it on GitHub. */
	Result ChooseRelease(const Result& offered, const Result& newest);

	/** @brief Delete the installers that earlier updates left in the temporary folder. One that is ready to start is kept. */
	void RemoveOldInstallers();

	/**
	 * @brief Download the installer of a release that was found, and check it against the SHA-256 of the release.
	 *
	 * It does not ask the API of GitHub, which answers only 60 times an hour for everybody behind one internet address.
	 * @param [in] onProgress Gets the received and the total bytes. The total is 0 if it is not known.
	 * @param [out] error Text for the user. Empty if the user stopped the download.
	 * @return Path of the installer, empty if it failed.
	 */
	String Download(const Result& release, const std::function<bool(unsigned long long, unsigned long long)>& onProgress, String& error);
}
