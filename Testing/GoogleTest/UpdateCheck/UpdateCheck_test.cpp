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
	EXPECT_EQ((Version{ 1, 2, 3 }), ParseVersion("1.2.3").value());
	EXPECT_LT(ParseVersion("1.9.9").value(), ParseVersion("1.10.0").value());
	EXPECT_LT(ParseVersion("1.0.0").value(), ParseVersion("1.0.1").value());
	EXPECT_EQ("10.0.12", ToString({ 10, 0, 12 }));
	for (const char* text : { "", "1", "1.2", "1.2.", "1.2.3.4", "1.2.3-beta", "v1.2.3", " 1.2.3", "1..3", "-1.2.3", "1.2.3/../x", "123456.0.0" })
		EXPECT_FALSE(ParseVersion(text).has_value()) << text;
}

TEST(UpdateCheckRules, Release)
{
	EXPECT_EQ((Version{ 1, 0, 1 }), ParseRelease(R"({"id":5,"tag_name":"eazy-v1.0.1","name":"Eazy Compare 1.0.1"})").value());
	EXPECT_EQ((Version{ 2, 0, 0 }), ParseRelease("{\n  \"tag_name\" : \"eazy-v2.0.0\"\n}").value());
	for (const char* json : { "", "{}", R"({"tag_name":"v2.16.60.2"})", R"({"tag_name":"eazy-v1.0.0/../../x"})", R"({"tag_name":"eazy-v1.0)", R"({"tag_name":null})" })
		EXPECT_FALSE(ParseRelease(json).has_value()) << json;
}

TEST(UpdateCheckRules, Checksums)
{
	const std::string a(64, 'a'), B(64, 'B');
	std::string sums = a + "  EazyCompare-1.0.1-x64-Portable.zip\r\n";
	for (const std::string platform : { "arm64", "x64", "x86" })
	{
		const std::string name = "EazyCompare-1.0.1-" + platform + "-Setup.exe";
		sums += (name == GetInstallerName({ 1, 0, 1 }) ? B : a) + "  " + name + "\r\n";
	}
	EXPECT_EQ(std::string(64, 'b'), FindHash(sums, GetInstallerName({ 1, 0, 1 })));
	EXPECT_EQ("", FindHash(sums, GetInstallerName({ 1, 0, 2 })));
	EXPECT_EQ("", FindHash("abc  x.exe\n", "x.exe"));
	EXPECT_EQ("", FindHash(std::string(64, 'g') + "  x.exe\n", "x.exe"));
	EXPECT_EQ("", FindHash(a + "  x.exe more\n", "x.exe"));
}
