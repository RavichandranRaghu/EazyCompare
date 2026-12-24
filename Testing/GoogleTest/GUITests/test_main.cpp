#include "pch.h"

// command line examples
//   --exepath=c:\dev\EazyCompare\Build\x64\Debug\EazyCompare.exe --all-languages --gtest_filter=*/OptionsDialogTest.*/* 
//  .\GUITests.exe --exepath=c:\dev\EazyCompare\Build\x64\Debug\EazyCompare.exe --gtest_filter=*/FileTestInstance/FileTest*/*
int _tmain(int argc, TCHAR **argv)
{
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
