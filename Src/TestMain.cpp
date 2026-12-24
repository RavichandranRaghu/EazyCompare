/* Modified for Eazy Compare on 2026-12-24. Based on WinMerge (https://winmerge.org/). */ #include "StdAfx.h"
#ifdef TEST_EAZYCOMPARE
#include "TestMain.h"
#include "OptionsMgr.h"
#include "../../Externals/googletest/googletest/src/gtest-all.cc"

namespace EazyCompareTest
{

void TestAll()
{
	int argc;
	wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	testing::InitGoogleTest(&argc, argv);
	for (const auto& key : GetOptionsMgr()->GetNameList())
		GetOptionsMgr()->Reset(key);
	RUN_ALL_TESTS();
	PostQuitMessage(0);
}

}
#endif
