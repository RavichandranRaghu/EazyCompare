# Eazy Compare

![Eazy Compare](Src/res/LogoImages/WinMergeLogo.png)

**Eazy Compare** is a free, open-source tool for Windows that compares and merges text files, folders, tables, pictures, binary files and web pages.

It is a modified version of [WinMerge](https://winmerge.org/) 2.16.60.2. It is not affiliated with or endorsed by the WinMerge project.

![Text compare](Docs/Images/text-compare.png)

## What it does

- **Text compare** with two or three sides. Changed letters are red, missing lines have a pattern, and an arrow beside each section copies it to the other side.
- **Line details.** Click a line and both versions appear under each other at the bottom.
- **Compare rules.** Choose whether spaces, letter case, comments, numbers or line endings matter, for one comparison or for all.
- **Folder compare** with filters, copy, move, delete and reports.
- **Tables, pictures, binary files, web pages and archives.**
- **Sessions and workspaces.** Save a comparison with its rules, or all open tabs together.
- **Search bar** for all sides, with replace and regular expressions.
- **Difference list** with review marks, notes and a report.
- **Other views:** sorted keys, Java without comments, logs without times, file properties, hidden passwords.
- **Compare with Git** and **release summary** of two version folders.
- **Light, dark and colour-safe themes**, command search and recovery of unsaved text.
- **Text formats** with their own file types, tab settings and extra colored words.

| Home | Search |
|---|---|
| ![Home](Docs/Images/home.png) | ![Search](Docs/Images/search.png) |

| Folder compare | Compare rules |
|---|---|
| ![Folder compare](Docs/Images/folder-compare.png) | ![Compare rules](Docs/Images/compare-rules.png) |

| Dark theme | Difference list |
|---|---|
| ![Dark theme](Docs/Images/dark-theme.png) | ![Difference list](Docs/Images/difference-list.png) |

## Install

Ready-made installers will be on the [Releases](https://github.com/RavichandranRaghu/EazyCompare/releases) page. Until then, [build it yourself](Docs/BUILDING.md). It can be installed beside WinMerge.

## Documents

- [User guide](Docs/USER-GUIDE.md): first comparison, copying changes, rules, sessions and shortcuts
- [How to build](Docs/BUILDING.md): tools, commands and tests
- [Changes from WinMerge](Docs/CHANGES.md)
- [Sources of icons and pictures](ATTRIBUTION.md)
- [Original WinMerge README](Docs/WinMerge-README.md)

## Settings

Eazy Compare keeps its own settings and does not change those of WinMerge. On the first start it copies WinMerge settings once, without colors and fonts. `.WinMerge` project files can still be opened.

## Licence

[GNU General Public License v2](LICENSE.md), the same as WinMerge. All original copyrights remain with the WinMerge authors; see [the contributors](Docs/Users/Contributors.txt). Files changed for Eazy Compare say so in their first line, and the full history is kept in this repository.
