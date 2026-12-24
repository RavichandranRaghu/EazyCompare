<p align="center"><img src="Artwork/logo.svg" width="96" height="96" alt="Eazy Compare logo"></p>

<h1 align="center">Eazy Compare</h1>

<p align="center"><strong>See what changed. Keep what you want.</strong><br>
Free, open-source compare and merge for Windows: text, folders, tables, pictures and binary files.</p>

<p align="center">
  <a href="https://github.com/RavichandranRaghu/EazyCompare/actions/workflows/main.yml"><img alt="Build and tests" src="https://github.com/RavichandranRaghu/EazyCompare/actions/workflows/main.yml/badge.svg?branch=main"></a>
  <a href="LICENSE.md"><img alt="Licence: GPL v2" src="https://img.shields.io/badge/licence-GPL_v2-1B7F8C?style=flat-square"></a>
  <img alt="Windows 10 and 11, 64-bit" src="https://img.shields.io/badge/Windows-10_%7C_11_x64-3C4A57?style=flat-square">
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

Click a picture for the full size.

| Feature | Picture |
|---|---|
| **Compare text**<br>Two or three sides. Changed letters are red, and an arrow beside each section copies it to the other side. Click a line to see both versions under each other. | <a href="Docs/Images/text-compare.png"><img src="Docs/Images/text-compare.png" width="260" alt="Text compare"></a> |
| **Compare folders**<br>Filter, copy, move, delete and make reports. | <a href="Docs/Images/folder-compare.png"><img src="Docs/Images/folder-compare.png" width="260" alt="Folder compare"></a> |
| **Review the changes**<br>Work through a list of differences, tick what is done, add notes and save a report. | <a href="Docs/Images/difference-list.png"><img src="Docs/Images/difference-list.png" width="260" alt="Difference list"></a> |
| **Decide what matters**<br>Ignore spaces, letter case, comments, numbers or line endings, for one comparison or for all. | <a href="Docs/Images/compare-rules.png"><img src="Docs/Images/compare-rules.png" width="260" alt="Compare rules"></a> |
| **Search all sides at once**<br>With replace and regular expressions. | <a href="Docs/Images/search.png"><img src="Docs/Images/search.png" width="260" alt="Search bar"></a> |
| **Start from Home**<br>Open recent comparisons, saved sessions and workspaces. | <a href="Docs/Images/home.png"><img src="Docs/Images/home.png" width="260" alt="Home page"></a> |
| **Choose your colours**<br>Light, dark and colour-safe themes. | <a href="Docs/Images/dark-theme.png"><img src="Docs/Images/dark-theme.png" width="260" alt="Dark theme"></a> |

<details>
<summary><strong>Everything else it does</strong></summary>

- **More file types:** tables, pictures, binary files, web pages and archives
- **Other views of a file:** sorted keys, Java without comments, logs without times, file properties, hidden passwords
- **Git:** compare a file with its last commit or another version
- **Release summary** of two version folders
- **Text formats** with their own file types, tab settings and extra coloured words
- **Command search**, two shortcut sets and team settings
- **Recovery** of unsaved text after a crash

</details>

## Download

| | |
|---|---|
| **Ready-made installer and ZIP** | Will be on the [Releases](https://github.com/RavichandranRaghu/EazyCompare/releases) page. The first release is not published yet. |
| **Build it yourself** | Follow [How to build](Docs/BUILDING.md). |

Eazy Compare can be installed beside WinMerge. It keeps its own settings: on the first start it copies your WinMerge settings once, without colours and fonts, and never changes them. Project files are saved as `.eazy`, and `.WinMerge` project files still open.

## Documents

| For users | For contributors |
|---|---|
| [User guide](Docs/USER-GUIDE.md) | [How to contribute](CONTRIBUTING.md) |
| [Changes from WinMerge](Docs/CHANGES.md) | [How to build and test](Docs/BUILDING.md) |
| [Getting help](SUPPORT.md) | [Roadmap](ROADMAP.md) |
| [Reporting a security problem](SECURITY.md) | [Code of conduct](CODE_OF_CONDUCT.md) |

## Licence

[GNU General Public License v2](LICENSE.md), the same as WinMerge. All original copyrights remain with the WinMerge authors; see [the contributors](Docs/Users/Contributors.txt) and the [original README](Docs/WinMerge-README.md).

- [NOTICE](NOTICE.md) lists the third-party programs and libraries, with their licences.
- [ATTRIBUTION](ATTRIBUTION.md) lists where every new icon, picture and theme comes from.
- Source files changed for Eazy Compare say so in their first lines.
