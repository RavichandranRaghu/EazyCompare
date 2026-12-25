# WinMerge selftests

The unit tests of Eazy Compare read some of these files. The script itself is an old one of the WinMerge project and does not run here.

The `testdiff.pl` perl script runs WinMerge through a series of diff tests,
using test files in the subdirectories: `m` for files with mac line endings,
`u` for unix line endings, and `w` for files with windows line endings.

This file invokes the Unicode Debug compiled versions of `diff2winmergeU.exe`
and `WinMergeU.exe`, via relative paths.
