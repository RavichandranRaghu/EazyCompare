/**
 * @file  UpdateCheck_test.cpp
 *
 * @brief Tests of reading the newest release and its checksums.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#include "UpdateCheck.h"

using namespace UpdateCheck;

TEST(UpdateCheckRules, Versions)
{
	EXPECT_EQ((Version{ 1, 2, 3, NoBeta }), ParseVersion("1.2.3").value());
	EXPECT_LT(ParseVersion("1.9.9").value(), ParseVersion("1.10.0").value());
	EXPECT_LT(ParseVersion("1.0.0").value(), ParseVersion("1.0.1").value());
	EXPECT_EQ("10.0.12", ToString({ 10, 0, 12, NoBeta }));
	for (const char* text : { "", "1", "1.2", "1.2.", "1.2.3.4", "1.2.3-beta", "v1.2.3", " 1.2.3", "1..3", "-1.2.3", "1.2.3/../x", "123456.0.0",
		"1.2.3-beta.", "1.2.3-beta.0", "1.2.3-beta.01", "1.2.3-beta.1/x", "1.2.3-beta.1.2", "1.2.3-rc.1", "1.2.3beta.1", "1.2.3-Beta.1", "1.2.3-beta.123456" })
		EXPECT_FALSE(ParseVersion(text).has_value()) << text;
}

TEST(UpdateCheckRules, Betas)
{
	EXPECT_EQ((Version{ 1, 1, 0, 2 }), ParseVersion("1.1.0-beta.2").value());
	EXPECT_EQ("1.1.0-beta.12", ToString({ 1, 1, 0, 12 }));
	// The order of the versions: 1.0.9, 1.1.0-beta.1, 1.1.0-beta.2, 1.1.0-beta.10, 1.1.0, 1.1.1-beta.1
	const char* order[] = { "1.0.9", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-beta.10", "1.1.0", "1.1.1-beta.1" };
	for (size_t i = 1; i < std::size(order); ++i)
		EXPECT_LT(ParseVersion(order[i - 1]).value(), ParseVersion(order[i]).value()) << order[i];
	const std::string list = R"([{"tag_name":"eazy-v1.1.0-beta.2","prerelease":true,"body":"\"tag_name\":\"eazy-v9.0.0\""},{"tag_name":"v2.16.60.2"},{"tag_name":"eazy-v1.0.1"},{"tag_name":"eazy-v1.1.0-beta.1"}])";
	EXPECT_EQ("1.1.0-beta.2", ToString(ParseRelease(list, true).value()));
	EXPECT_EQ("1.0.1", ToString(ParseRelease(list).value()));
	// A finished version is newer than its betas
	EXPECT_EQ("1.1.0", ToString(ParseRelease(R"([{"tag_name":"eazy-v1.1.0-beta.3"},{"tag_name":"eazy-v1.1.0"}])", true).value()));
	EXPECT_FALSE(ParseRelease(R"({"tag_name":"eazy-v1.1.0-beta.1"})").has_value());
	EXPECT_FALSE(ParseRelease("[]", true).has_value());
	EXPECT_NE(std::string::npos, GetInstallerName({ 1, 1, 0, 1 }).find("EazyCompare-1.1.0-beta.1-"));
}

TEST(UpdateCheckRules, Release)
{
	EXPECT_EQ((Version{ 1, 0, 1, NoBeta }), ParseRelease(R"({"id":5,"tag_name":"eazy-v1.0.1","name":"Eazy Compare 1.0.1"})").value());
	EXPECT_EQ((Version{ 2, 0, 0, NoBeta }), ParseRelease("{\n  \"tag_name\" : \"eazy-v2.0.0\"\n}").value());
	for (const char* json : { "", "{}", R"({"tag_name":"v2.16.60.2"})", R"({"tag_name":"eazy-v1.0.0/../../x"})", R"({"tag_name":"eazy-v1.0)", R"({"tag_name":null})" })
		EXPECT_FALSE(ParseRelease(json).has_value()) << json;
}

TEST(UpdateCheckRules, BetaFindsTheNextBeta)
{
	EXPECT_TRUE(WantsBeta("1.1.0-beta.3", false));
	EXPECT_TRUE(WantsBeta("1.1.0-beta.3", true));
	EXPECT_FALSE(WantsBeta("1.0.3", false));
	EXPECT_TRUE(WantsBeta("1.0.3", true));
	EXPECT_FALSE(WantsBeta("", false));
	// The finished version is newer than the beta, so a beta gets it too
	const std::string releases = R"([{"tag_name":"eazy-v1.1.0-beta.4"},{"tag_name":"eazy-v1.0.3"}])";
	EXPECT_EQ("1.1.0-beta.4", ToString(ParseRelease(releases, WantsBeta("1.1.0-beta.3", false)).value()));
	EXPECT_EQ("1.0.3", ToString(ParseRelease(releases, WantsBeta("1.0.2", false)).value()));
}

TEST(UpdateCheckRules, DownloadsTheNewestVersion)
{
	const Result offered{ Status::Found, { 1, 1, 0, 5 }, "a/old" }, newer{ Status::Found, { 1, 1, 0, 6 }, "a/new" };
	const Result finished{ Status::Found, { 1, 1, 0, NoBeta }, "a/new" }, older{ Status::Found, { 1, 0, 3, NoBeta }, "a/new" };
	EXPECT_EQ(newer.version, ChooseRelease(offered, newer).version);
	EXPECT_EQ("a/new", ChooseRelease(offered, newer).repository);
	EXPECT_EQ(finished.version, ChooseRelease(offered, finished).version);
	// Never an older one
	EXPECT_EQ(offered.version, ChooseRelease(offered, older).version);
	// GitHub does not answer more than 60 questions an hour: then everything comes from the first answer
	EXPECT_EQ(offered.version, ChooseRelease(offered, {}).version);
	EXPECT_EQ("a/old", ChooseRelease(offered, {}).repository);
	EXPECT_EQ(offered.version, ChooseRelease(offered, { Status::NoRelease }).version);
}

TEST(UpdateCheckRules, Repository)
{
	const Version version{ 1, 0, 2, NoBeta };
	EXPECT_EQ("storiesopen/EazyCompare", ParseRepository(R"({"url":"https://api.github.com/x","html_url":"https://github.com/storiesopen/EazyCompare/releases/tag/eazy-v1.0.2","author":{"html_url":"https://github.com/apps/github-actions"}})", version));
	EXPECT_EQ("new-owner/New.Name_2", ParseRepository("{\n \"author\": {\"html_url\": \"https://github.com/somebody\"},\n \"html_url\" : \"https://github.com/new-owner/New.Name_2/releases/tag/eazy-v1.0.2\"\n}", version));
	EXPECT_EQ("a/b", ParseRepository(R"({"html_url":"https://github.com/a/b/releases/tag/eazy-v1.1.0-beta.2"})", { 1, 1, 0, 2 }));
	// Another version, another server, text of the notes, or something that is not "owner/name"
	for (const char* json : { "", "{}", R"({"html_url":"https://github.com/a/b/releases/tag/eazy-v1.0.1"})", R"({"html_url":"https://github.com/a/b/releases/tag/eazy-v1.0.21"})",
		R"({"html_url":"https://github.com.example.org/a/b/releases/tag/eazy-v1.0.2"})", R"({"html_url":"http://github.com/a/b/releases/tag/eazy-v1.0.2"})",
		R"({"body":"\"html_url\":\"https://github.com/a/b/releases/tag/eazy-v1.0.2\""})", R"({"html_url":"https://github.com/a/releases/tag/eazy-v1.0.2"})",
		R"({"html_url":"https://github.com//b/releases/tag/eazy-v1.0.2"})", R"({"html_url":"https://github.com/a/b/c/releases/tag/eazy-v1.0.2"})",
		R"({"html_url":"https://github.com/a/../releases/tag/eazy-v1.0.2"})", R"({"html_url":"https://github.com/a/b?x=/releases/tag/eazy-v1.0.2"})", R"({"html_url":"https://github.com/a/b/releases/tag/eazy-v1.0.2)" })
		EXPECT_EQ("", ParseRepository(json, version)) << json;
}

TEST(UpdateCheckRules, Checksums)
{
	const std::string a(64, 'a'), B(64, 'B');
	std::string sums = a + "  EazyCompare-1.0.1-x64-Portable.zip\r\n";
	for (const std::string platform : { "arm64", "x64", "x86" })
	{
		const std::string name = "EazyCompare-1.0.1-" + platform + "-Setup.exe";
		sums += (name == GetInstallerName({ 1, 0, 1, NoBeta }) ? B : a) + "  " + name + "\r\n";
	}
	EXPECT_EQ(std::string(64, 'b'), FindHash(sums, GetInstallerName({ 1, 0, 1, NoBeta })));
	EXPECT_EQ("", FindHash(sums, GetInstallerName({ 1, 0, 2, NoBeta })));
	EXPECT_EQ("", FindHash("abc  x.exe\n", "x.exe"));
	EXPECT_EQ("", FindHash(std::string(64, 'g') + "  x.exe\n", "x.exe"));
	EXPECT_EQ("", FindHash(a + "  x.exe more\n", "x.exe"));
}
