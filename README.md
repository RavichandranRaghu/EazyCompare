<p align="center"><img src="Artwork/logo.svg" width="96" height="96" alt="Eazy Compare logo"></p>

<h1 align="center">Eazy Compare</h1>

<p align="center"><strong>See what changed. Keep what you want.</strong><br>
Free, open-source compare and merge for Windows: text, folders, tables, pictures and binary files.</p>

<p align="center">
  <a href="https://github.com/RavichandranRaghu/EazyCompare/actions/workflows/main.yml"><img alt="Build and tests" src="https://github.com/RavichandranRaghu/EazyCompare/actions/workflows/main.yml/badge.svg?branch=main"></a>
  <a href="LICENSE.md"><img alt="Licence: GPL v2" src="https://img.shields.io/badge/licence-GPL_v2-1B7F8C?style=flat-square"></a>
  <img alt="Windows 10 and 11: x64, ARM64 and x86" src="https://img.shields.io/badge/Windows-10_%7C_11-3C4A57?style=flat-square">
  <a href="CONTRIBUTING.md"><img alt="Contributions welcome" src="https://img.shields.io/badge/contributions-welcome-2E7D32?style=flat-square"></a>
</p>

<p align="center">
  <a href="#download">Download</a> ·
  <a href="Docs/USER-GUIDE.md">User guide</a> ·
  <a href="Docs/BUILDING.md">Build it</a> ·
  <a href="ROADMAP.md">Roadmap</a> ·
  <a href="CONTRIBUTING.md">Contribute</a>
</p>

![Two versions of a file side by side](Docs/Images/text-compare.png)

Eazy Compare is a modified version of [WinMerge](https://winmerge.org/) 2.16.60.2, with a new look and more tools for reviewing changes. It is not affiliated with or endorsed by the WinMerge project.

## See it work

The picture above shows the text compare. Two or three sides. Changed letters are red, and an arrow beside each section copies it to the other side. Click a line to see both versions under each other.

### Merge three sides

Compare your version, the original and the other version. Auto Merge takes over every change that does not conflict.

![Three versions of a file side by side](Docs/Images/three-sides.png)

### Compare folders

Red dots mark different files and blue dots files that are only on one side. Filter by name, copy, move, delete and make reports.

![Folder compare](Docs/Images/folder-compare.png)

### Synchronize folders

Update or mirror two folders. See every copy and delete first; replaced and deleted files go to the Recycle Bin.

![Folder Sync](Docs/Images/folder-sync.png)

### Review the changes

Work through a list of differences, tick what is done, add notes and save a report.

![Difference list](Docs/Images/difference-list.png)

### Decide what matters

Ignore spaces, letter case, comments, numbers or line endings, for one comparison or for all.

![Compare rules](Docs/Images/compare-rules.png)

### Search all sides at once

With replace and regular expressions.

![Search bar](Docs/Images/search.png)

### Start from Home

Open recent comparisons, saved sessions and workspaces.

![Home page](Docs/Images/home.png)

### Choose your colours

Light, dark and colour-safe themes.

![Dark theme](Docs/Images/dark-theme.png)

<details>
<summary><strong>Everything else it does</strong></summary>

- **More file types:** tables, pictures, binary files, web pages and archives
- **Other views of a file:** sorted keys, Java without comments, logs without times, file properties, hidden passwords
- **Git:** compare a file with its last commit or another version
- **Release summary** of two version folders
- **Clean-up:** tabs, indents and spaces at the end of lines
- **Quick checks:** compare a selection with the clipboard, or the parent folders of two files
- **Text formats** with their own file types, tab settings and extra coloured words
- **Command search**, two shortcut sets and team settings
- **Recovery** of unsaved text after a crash

</details>

## Why Eazy Compare, if there is WinMerge?

WinMerge is a mature, reliable program, and Eazy Compare is built on it. Text, folder, table, picture and binary compare, plugins and three-way merge come from there. Eazy Compare adds what you need around them:

| If you want to | Eazy Compare adds |
|---|---|
| Find your way easily | Buttons with their names under them, a Home page to start from, and small buttons beside the text that jump to the next change |
| See at a glance what a button does | One clear icon style in the whole program, sharp at every size, with light and dark versions |
| Review a long list of changes | A difference list with ticks and notes that are still there tomorrow, and a report for others |
| Bring two folders in line | Folder Sync: see every copy and delete first, then update or mirror |
| Compare with Git | The last commit, a branch or a tag, without leaving the program |
| Carry on where you stopped | A Home page with recent comparisons, saved sessions and workspaces |
| Show a comparison to someone | Passwords and keys can be hidden first |
| Keep your work safe | Unsaved text comes back after a crash |
| Find a command quickly | Type a part of its name in the command search |
| Tell colours apart easily | A colour-safe theme beside the light and dark ones |
| Stay up to date | The program finds, checks and installs a newer version, then opens your files again |

**Stay with WinMerge if:**

- You want a program with a long history. WinMerge has been developed since 2000; Eazy Compare is new.
- You want translations that people have checked. The 500 texts that are new in Eazy Compare were translated with AI into 41 languages and still need a check by native speakers.

You do not have to choose: both can be installed together. This compares version 1.0.0 with WinMerge 2.16.60.2, on which it is based.

## Download

| | |
|---|---|
| **Ready-made installers and ZIPs** | On the [Releases](https://github.com/RavichandranRaghu/EazyCompare/releases) page. |
| **Build it yourself** | Follow [How to build](Docs/BUILDING.md). |

Each version has an installer (`-Setup.exe`) and a portable ZIP (`-Portable.zip`) for three kinds of computer. The kind is in the file name, for example `EazyCompare-1.0.0-x64-Setup.exe`.

| Choose | If you have |
|---|---|
| `x64` | Most PCs: 64-bit Windows 10 or 11 with an Intel or AMD processor |
| `arm64` | Windows 11 on an ARM processor |
| `x86` | 32-bit Windows 10. The installer works only there; the portable ZIP also runs on 64-bit Windows. |

**Settings > System > About > System type** in Windows shows which kind you have.

Eazy Compare can be installed beside WinMerge. It keeps its own settings: on the first start it copies your WinMerge settings once, without colours and fonts, and never changes them. Project files are saved as `.eazy`, and `.WinMerge` project files still open.

## Documents

| For users | For contributors |
|---|---|
| [User guide](Docs/USER-GUIDE.md) | [How to contribute](CONTRIBUTING.md) |
| [Changes from WinMerge](Docs/CHANGES.md) | [How to build](Docs/BUILDING.md) and [develop](Docs/DEVELOPMENT.md) |
| [Getting help](SUPPORT.md) | [Roadmap](ROADMAP.md) |
| [Reporting a security problem](SECURITY.md) | [Code of conduct](CODE_OF_CONDUCT.md) |

## Licence

[GNU General Public License v2](LICENSE.md), the same as WinMerge. All original copyrights remain with the WinMerge authors; see [the contributors](Docs/Users/Contributors.txt) and the [original README](Docs/WinMerge-README.md).

- [NOTICE](NOTICE.md) lists the third-party programs and libraries, with their licences.
- [ATTRIBUTION](ATTRIBUTION.md) lists where every new icon, picture and theme comes from.
- Source files changed for Eazy Compare say so in their first lines.
