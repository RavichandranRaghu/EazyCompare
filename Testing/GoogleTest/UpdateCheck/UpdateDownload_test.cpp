/**
 * @file  UpdateDownload_test.cpp
 *
 * @brief Tests of downloading an update, with a small server on this computer instead of GitHub.
 *
 * UnitTests.vcxproj compiles UpdateCheck.cpp with EAZY_UPDATE_TEST, so that it asks this server.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#ifndef _WINSOCKAPI_
#include <winsock2.h>
#endif
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include "UpdateCheck.h"

#pragma comment(lib, "ws2_32.lib")

using namespace UpdateCheck;

namespace
{
struct Answer
{
	int status = 200;
	std::string body;
	size_t missing = 0; /**< So many bytes are promised, but not sent */
};

/** @brief Answers like GitHub. */
class Server
{
public:
	Server()
	{
		WSADATA data{};
		WSAStartup(MAKEWORD(2, 2), &data);
		m_listener = socket(AF_INET, SOCK_STREAM, 0);
		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_port = htons(8899); // As in UpdateCheck.cpp
		address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		m_ok = bind(m_listener, reinterpret_cast<sockaddr*>(&address), sizeof address) == 0 && listen(m_listener, 10) == 0;
		if (m_ok)
			m_thread = std::thread([this]() { Run(); });
	}
	~Server()
	{
		closesocket(m_listener);
		if (m_thread.joinable())
			m_thread.join();
		WSACleanup();
	}
	/** @brief Put a release online. It replaces the one before. */
	void Publish(const std::string& version, const std::string& installer, const std::string& hash)
	{
		const std::string name = GetInstallerName(*ParseVersion(version)), folder = "/a/b/releases/download/eazy-v" + version + "/";
		std::lock_guard lock(m_mutex);
		m_releases = R"([{"html_url":"https://github.com/a/b/releases/tag/eazy-v)" + version + R"(","tag_name":"eazy-v)" + version + "\"}]";
		m_files.clear();
		m_files[folder + "SHA256.txt"] = { { 200, hash + "  " + name + "\n" } };
		m_files[folder + name] = { { 200, installer } };
		m_installer = folder + name;
	}
	/** @brief The next answer for the installer. After it, the normal one follows. */
	void FailOnce(const Answer& answer)
	{
		std::lock_guard lock(m_mutex);
		auto& answers = m_files[m_installer];
		answers.insert(answers.begin(), answer);
	}
	void FailAlways(const Answer& answer)
	{
		std::lock_guard lock(m_mutex);
		m_files[m_installer] = { answer };
	}
	void RefuseQuestions()
	{
		std::lock_guard lock(m_mutex);
		m_refuse = true;
	}
	bool IsOk() const { return m_ok; }

private:
	Answer GetAnswer(const std::string& path)
	{
		std::lock_guard lock(m_mutex);
		if (path.compare(0, 14, "/repositories/") == 0)
		{
			if (m_refuse)
				return { 403, "{}" };
			if (path.find("/releases?") != std::string::npos)
				return { 200, m_releases };
			return { 404, "{}" };
		}
		const auto it = m_files.find(path);
		if (it == m_files.end())
			return { 404, "" };
		const Answer answer = it->second.front();
		if (it->second.size() > 1)
			it->second.erase(it->second.begin());
		return answer;
	}
	void Run()
	{
		for (;;)
		{
			const SOCKET s = accept(m_listener, nullptr, nullptr);
			if (s == INVALID_SOCKET)
				return;
			std::string request;
			char buffer[4096];
			while (request.find("\r\n\r\n") == std::string::npos)
			{
				const int n = recv(s, buffer, sizeof buffer, 0);
				if (n <= 0)
					break;
				request.append(buffer, n);
			}
			const size_t start = request.find(' ') + 1;
			const Answer answer = GetAnswer(request.substr(start, request.find(' ', start) - start));
			const std::string text = "HTTP/1.1 " + std::to_string(answer.status) + " x\r\nConnection: close\r\nContent-Length: " +
				std::to_string(answer.body.length() + answer.missing) + "\r\n\r\n" + answer.body;
			send(s, text.c_str(), static_cast<int>(text.length()), 0);
			shutdown(s, 1 /* no more data to send */);
			while (recv(s, buffer, sizeof buffer, 0) > 0)
				;
			closesocket(s);
		}
	}

	SOCKET m_listener = INVALID_SOCKET;
	std::thread m_thread;
	std::mutex m_mutex;
	std::string m_releases = "[]", m_installer;
	std::map<std::string, std::vector<Answer>> m_files;
	bool m_ok = false, m_refuse = false;
};

// SHA-256 of the text "installer"
const char Hash[] = "9c0d294c05fc1d88d698034609bb81c0c69196327594e4c69d2915c80fd9850c";

class UpdateDownload : public testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(m_server.IsOk()) << "Another program uses port 8899";
		// Not the real temporary folder: the program could have a finished download there
		GetEnvironmentVariableW(L"TMP", m_oldTemp, MAX_PATH);
		m_temp = std::filesystem::temp_directory_path() / ("EazyCompareTest" + std::to_string(GetCurrentProcessId()));
		std::filesystem::create_directories(m_temp);
		SetEnvironmentVariableW(L"TMP", m_temp.c_str());
	}
	void TearDown() override
	{
		if (!m_temp.empty())
			SetEnvironmentVariableW(L"TMP", m_oldTemp);
	}
	String Get(const Result& release)
	{
		return Download(release, [](unsigned long long, unsigned long long) { return true; }, m_error);
	}
	static std::string Read(const String& path)
	{
		std::ifstream file(path.c_str(), std::ios::binary);
		return { std::istreambuf_iterator<char>(file), {} };
	}

	Server m_server;
	String m_error;
	std::filesystem::path m_temp;
	wchar_t m_oldTemp[MAX_PATH]{};
};
}

TEST_F(UpdateDownload, Works)
{
	m_server.Publish("1.1.0-beta.8", "installer", Hash);
	const Result found = FindNewest(true);
	ASSERT_EQ(Status::Found, found.status);
	EXPECT_EQ("a/b", found.repository);
	EXPECT_EQ("installer", Read(Get(found)));
	EXPECT_TRUE(m_error.empty());
}

TEST_F(UpdateDownload, OfferedVersionWasDeleted)
{
	m_server.Publish("1.1.0-beta.8", "old", Hash);
	const Result offered = FindNewest(true);
	m_server.Publish("1.1.0-beta.9", "installer", Hash);
	const Result chosen = ChooseRelease(offered, FindNewest(true));
	EXPECT_EQ("1.1.0-beta.9", ToString(chosen.version));
	EXPECT_EQ("installer", Read(Get(chosen)));
}

TEST_F(UpdateDownload, GitHubAnswersNoMoreQuestions)
{
	m_server.Publish("1.1.0-beta.8", "installer", Hash);
	const Result offered = FindNewest(true);
	m_server.RefuseQuestions();
	EXPECT_EQ("installer", Read(Get(ChooseRelease(offered, FindNewest(true)))));
}

TEST_F(UpdateDownload, BrokenConnectionIsTriedAgain)
{
	m_server.Publish("1.1.0-beta.8", "installer", Hash);
	m_server.FailOnce({ 200, "inst", 5 });
	EXPECT_EQ("installer", Read(Get(FindNewest(true))));
}

TEST_F(UpdateDownload, DamagedFileIsNeverUsed)
{
	m_server.Publish("1.1.0-beta.8", "installer", Hash);
	m_server.FailAlways({ 200, "INSTALLER" });
	EXPECT_TRUE(Get(FindNewest(true)).empty());
	EXPECT_FALSE(m_error.empty());
}

TEST_F(UpdateDownload, NoChecksumNoDownload)
{
	m_server.Publish("1.1.0-beta.8", "installer", "");
	EXPECT_TRUE(Get(FindNewest(true)).empty());
	EXPECT_FALSE(m_error.empty());
}
