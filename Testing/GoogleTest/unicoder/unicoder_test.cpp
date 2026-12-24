#include "pch.h"
#include <gtest/gtest.h>
#include "unicoder.h"

namespace
{
	// The fixture for testing paths functions.
	class UnicoderTest : public testing::Test
	{
	protected:
		// You can remove any or all of the following functions if its body
		// is	empty.

		UnicoderTest()
		{
			// You can do set-up work for each test	here.
		}

		virtual ~UnicoderTest()
		{
			// You can do clean-up work	that doesn't throw exceptions here.
		}

		// If	the	constructor	and	destructor are not enough for setting up
		// and cleaning up each test, you can define the following methods:

		virtual void SetUp()
		{
			// Code	here will be called	immediately	after the constructor (right
			// before each test).
		}

		virtual void TearDown()
		{
			// Code	here will be called	immediately	after each test	(right
			// before the destructor).
		}

		// Objects declared here can be used by all tests in the test case for Foo.
	};

	TEST_F(UnicoderTest, toUTF8)
	{
#ifdef _UNICODE
		wchar_t str[] = {'A','B','C', 0xd867, 0xde3d, 0};
		std::string utf8 = ucr::toUTF8(str);
		EXPECT_STREQ("ABC\xf0\xa9\xb8\xbd", utf8.c_str());

		EXPECT_EQ(false, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
#endif
	}

	TEST_F(UnicoderTest, CheckForInvalidUtf8)
	{
		std::string utf8 = ucr::toUTF8(L"\u00a0");
		EXPECT_EQ(false, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
		utf8 = ucr::toUTF8(L"\u263a");
		EXPECT_EQ(false, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
		utf8 = ucr::toUTF8(L"\u263a|\u00a0");
		EXPECT_EQ(false, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));

		EXPECT_EQ(true, ucr::CheckForInvalidUtf8("", 0));
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(" ", 1));
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8("ab", 2));
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8("abc", 3));

		utf8 = ucr::toUTF8(L"\u00a0");
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length() - 1));
		utf8 = ucr::toUTF8(L"\u263a");
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length() - 1));

		utf8 = ucr::toUTF8(L"\u00a0");
		utf8[utf8.length() - 1] &= 0x7f;
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
		utf8 = ucr::toUTF8(L"\u263a");
		utf8[utf8.length() - 2] &= 0x7f;
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
		utf8 = ucr::toUTF8(L"\u263a");
		utf8[utf8.length() - 1] &= 0x7f;
		EXPECT_EQ(true, ucr::CheckForInvalidUtf8(utf8.c_str(), utf8.length()));
	}

	TEST_F(UnicoderTest, CrossConvert)
	{
		wchar_t wbuf[256];
		char buf[256];
		wchar_t str_ucs2[] = {'A','B','C', 0xd867, 0xde3d, 0};
		wchar_t str_ucs2be[256];
		const char *str_utf8 = "ABC\xf0\xa9\xb8\xbd";
		bool lossy;
		int n;

		// UTF8->UCS2LE
		n = ucr::CrossConvert(str_utf8, static_cast<unsigned>(strlen(str_utf8)), (char *)wbuf, sizeof(wbuf), ucr::CP_UTF_8, 1200, &lossy);
		EXPECT_STREQ(str_ucs2, wbuf);
		EXPECT_EQ(wcslen(str_ucs2) * sizeof(wchar_t), n);

		// UCS2BE->UCS2LE
		_swab((char *)str_ucs2, (char *)str_ucs2be, static_cast<int>((wcslen(str_ucs2) + 1) * sizeof(wchar_t)));
		n = ucr::CrossConvert((char *)str_ucs2be, static_cast<unsigned>(wcslen(str_ucs2) * sizeof(wchar_t)), (char *)wbuf, sizeof(wbuf), 1201, 1200, &lossy);
		EXPECT_STREQ(str_ucs2, wbuf);
		EXPECT_EQ(wcslen(str_ucs2) * sizeof(wchar_t), n);

		// UCS2LE->UCS2LE
		n = ucr::CrossConvert((char *)str_ucs2, static_cast<unsigned>(wcslen(str_ucs2) * sizeof(wchar_t)), (char *)wbuf, sizeof(wbuf), 1200, 1200, &lossy);
		EXPECT_STREQ(str_ucs2, wbuf);
		EXPECT_EQ(wcslen(str_ucs2) * sizeof(wchar_t), n);

		// UTF8->UCS2BE
		n = ucr::CrossConvert(str_utf8, static_cast<unsigned>(strlen(str_utf8)), (char *)wbuf, sizeof(wbuf), ucr::CP_UTF_8, 1201, &lossy);
		EXPECT_STREQ(str_ucs2be, wbuf);
		EXPECT_EQ(wcslen(str_ucs2be) * sizeof(wchar_t), n);

		// UCS2BE->UTF8
		n = ucr::CrossConvert((char *)str_ucs2be, static_cast<unsigned>(wcslen(str_ucs2be) * sizeof(wchar_t)), buf, sizeof(buf), 1201, ucr::CP_UTF_8, &lossy);
		EXPECT_STREQ(str_utf8, buf);
		EXPECT_EQ(strlen(str_utf8), n);

	}

	// Without a length, the text ends at its zero character
	TEST_F(UnicoderTest, CrossConvertWithoutLength)
	{
		const std::wstring expected(5000, L'\x0141');
		const unsigned noLength = static_cast<unsigned>(-1);
		const size_t bytes = expected.length() * sizeof(wchar_t);
		std::vector<wchar_t> out(expected.length() + 10);
		const unsigned outSize = static_cast<unsigned>(out.size() * sizeof(wchar_t));
		bool lossy;

		// The text starts at an odd address, as it can in a file
		std::vector<char> le(bytes + 3), be(bytes + 3);
		memcpy(&le[1], expected.c_str(), bytes);
		for (size_t i = 0; i < bytes; i += 2)
		{
			be[1 + i] = le[2 + i];
			be[2 + i] = le[1 + i];
		}
		EXPECT_EQ(bytes, ucr::CrossConvert(&le[1], noLength, (char *)out.data(), outSize, 1200, 1200, &lossy));
		EXPECT_EQ(expected, out.data());
		EXPECT_EQ(bytes, ucr::CrossConvert(&be[1], noLength, (char *)out.data(), outSize, 1201, 1200, &lossy));
		EXPECT_EQ(expected, out.data());

		std::string utf8;
		for (size_t i = 0; i < expected.length(); ++i)
			utf8 += "\xc5\x81";
		EXPECT_EQ(bytes, ucr::CrossConvert(utf8.c_str(), noLength, (char *)out.data(), outSize, ucr::CP_UTF_8, 1200, &lossy));
		EXPECT_EQ(expected, out.data());

		// Empty text
		EXPECT_EQ(0, ucr::CrossConvert("\0", noLength, (char *)out.data(), outSize, 1200, 1200, &lossy));
		EXPECT_EQ(0, ucr::CrossConvert("", noLength, (char *)out.data(), outSize, ucr::CP_UTF_8, 1200, &lossy));
	}

}  // namespace
