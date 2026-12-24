/**
 * @file  DerivedText_test.cpp
 *
 * @brief Tests for the normal forms of text.
 *
 * Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pch.h"
#include <gtest/gtest.h>
#include "DerivedText.h"

using namespace DerivedText;

TEST(DerivedText, SortIni)
{
	EXPECT_EQ(String(_T("a=1\nb=2\n")), SortIni(_T("# comment\r\nb = 2\r\n\r\na: 1\r\n")));
	EXPECT_EQ(String(_T("[x]\nk=1\n[y]\nk=2\n")), SortIni(_T("[y]\nk=2\n[x]\nk=1")));
	EXPECT_EQ(String(_T("list=a,b\n")), SortIni(_T("list=a,\\\n   b\n")));
	EXPECT_EQ(String(_T("url=http://x?y=1\n")), SortIni(_T("url=http://x?y=1")));
	EXPECT_EQ(String(_T("")), SortIni(_T("")));
	EXPECT_EQ(String(_T("k=\\\n")), SortIni(_T("k=\\")));
}

TEST(DerivedText, SortJson)
{
	String a, b;
	EXPECT_TRUE(SortJson(_T("{\"b\":[1,2,{}],\"a\":{\"y\":null,\"x\":\"q\\\"}\"}}"), a));
	EXPECT_TRUE(SortJson(_T("{ \"a\": { \"x\": \"q\\\"}\", \"y\": null },\n \"b\": [1, 2, {}] }\n"), b));
	EXPECT_EQ(a, b);
	EXPECT_TRUE(SortJson(_T("[1,2]"), a));
	EXPECT_TRUE(SortJson(_T("[2,1]"), b));
	EXPECT_NE(a, b); // the order of a list matters
	for (const tchar_t* bad : { _T(""), _T("{"), _T("{\"a\"}"), _T("{\"a\":1,}"), _T("[1 2]"), _T("{\"a\":1} x"), _T("\"abc"), _T("\"abc\\") })
		EXPECT_FALSE(SortJson(bad, a));
	EXPECT_FALSE(SortJson(String(100000, '['), a));
}

TEST(DerivedText, SortXml)
{
	String a, b;
	EXPECT_TRUE(SortXml(_T("<?xml version=\"1.0\"?><r b='2' a=\"1\"><y/><x>t</x><!-- c --></r>"), a));
	EXPECT_TRUE(SortXml(_T("<r a='1' b=\"2\">\n  <x>\n t </x>\n  <y></y>\n</r>\n"), b));
	EXPECT_EQ(a, b);
	EXPECT_EQ(String(_T("<r a=\"1\" b=\"2\">\n  <x>t</x>\n  <y/>\n</r>\n")), a);
	EXPECT_TRUE(SortXml(_T("<!DOCTYPE r [\n<!ENTITY e \"v\">\n]>\n<r a='1' b='2'><x>t</x><y/></r>"), b));
	EXPECT_EQ(a, b);
	for (const tchar_t* bad : { _T(""), _T("<r>"), _T("<r></q>"), _T("<r a=1/>"), _T("text"), _T("<r/>x"), _T("<r a='1"), _T("<!-- ") })
		EXPECT_FALSE(SortXml(bad, a));
}

TEST(DerivedText, SortKeysByContent)
{
	String result;
	EXPECT_TRUE(SortKeys(_T(" {\"b\":1,\"a\":2}"), _T(".txt"), result));
	EXPECT_EQ(0u, result.find(_T("{\n  \"a\": 2")));
	EXPECT_TRUE(SortKeys(_T("[s]\nb=1\na=2"), _T(".ini"), result));
	EXPECT_EQ(String(_T("[s]\na=2\nb=1\n")), result);
}

TEST(DerivedText, PlainJava)
{
	const String a = PlainJava(_T("package p;\nimport java.util.List;\nimport java.io.File;\n/* c */ class A {\n  // x\n  int f( int a ) { for (int i=0;i<a;i++) { g(\"//no\"); } return a+1; }\n}"));
	const String b = PlainJava(_T("package p; import java.io.File; import java.util.List;\nclass A\n{\n\tint f(int a)\n\t{\n\t\tfor (int i = 0; i < a; i++)\n\t\t{\n\t\t\tg(\"//no\");\n\t\t}\n\t\treturn a + 1;\n\t}\n}\n"));
	EXPECT_EQ(a, b);
	EXPECT_NE(String::npos, a.find(_T("\"//no\"")));
	EXPECT_LT(a.find(_T("java.io")), a.find(_T("java.util")));
	EXPECT_NE(PlainJava(_T("int a = 1;")), PlainJava(_T("int a = 2;")));
	PlainJava(_T("\"open"));
	PlainJava(_T("/* open"));
	PlainJava(_T("'\\"));
	PlainJava(_T("}}}}"));
}

TEST(DerivedText, PlainLog)
{
	EXPECT_EQ(PlainLog(_T("2026-12-23 10:15:30,123 [exec-5] took 42 ms")), PlainLog(_T("2025-01-02 03:04:05,999 [exec-17] took 7 ms")));
	EXPECT_EQ(String(_T("<time> id=<id> n=#\n")), PlainLog(_T("2026-12-23T10:15:30Z id=9f8b7c6d-1a2b-4c3d-8e9f-0a1b2c3d4e5f n=12\n")));
	EXPECT_NE(PlainLog(_T("10:15:30 started")), PlainLog(_T("10:15:30 stopped")));
	EXPECT_EQ(String(_T("deadbeef face")), PlainLog(_T("deadbeef face")));
}

TEST(DerivedText, HideSecrets)
{
	EXPECT_EQ(String(_T("db.password=******\nuser=bob\n")), HideSecrets(_T("db.password=abc12\nuser=bob\n")));
	EXPECT_EQ(String(_T("\"apiKey\": \"******\", \"n\": 1")), HideSecrets(_T("\"apiKey\": \"abcd\", \"n\": 1")));
	EXPECT_EQ(String(_T("<Token>******</Token>")), HideSecrets(_T("<Token>xyz</Token>")));
	EXPECT_EQ(HideSecrets(_T("pwd=a")), HideSecrets(_T("pwd=a much longer one")));
	// Everything after a secret inside a secret is hidden too, with its quote
	EXPECT_EQ(String(_T("token=\"******\" secret=\"******")), HideSecrets(_T("token=\"a\" secret=\"password=1\"")));
	EXPECT_EQ(String(_T("the password policy")), HideSecrets(_T("the password policy")));
	EXPECT_EQ(String(_T("password=")), HideSecrets(_T("password=")));
	EXPECT_EQ(String(_T("\"password\": \"******\", \"n\": 1")), HideSecrets(_T("\"password\": \"ab\\\"cd\", \"n\": 1")));
}
