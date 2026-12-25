# Notice

Eazy Compare is a modified version of [WinMerge](https://github.com/WinMerge/winmerge) 2.16.60.2, changed from 2026-12-23. It is distributed under the [GNU General Public License v2](LICENSE.md). All original copyrights remain with the WinMerge authors; see [Contributors](Docs/Users/Contributors.txt).

WinMerge and other product names belong to their owners and are used only to identify those products.

## Built into the program

| Part | Licence | Source |
|---|---|---|
| Crystal Edit | Free use, as stated by its author; see its source files | `Externals/crystaledit` |
| Boost, POCO | Boost Software License 1.0 | `Externals/boost`, `Externals/poco` |
| LibXDiff (Git version) | LGPL-2.1 | `Externals/xdiff` |
| GNU diffutils | GPL-2.0-or-later | `Src/diffutils` |
| PCRE2, Expat, double-conversion (parts of POCO) | BSD-3-Clause, MIT, BSD-3-Clause | `Externals/poco/dependencies` |
| StackWalker | BSD-2-Clause | `Externals/StackWalker` |
| Tree-sitter | MIT | `Externals/tree-sitter` |
| Windows Implementation Libraries | MIT | `Externals/wil` |

The packages have the texts of these licences in the folder `Licences`.

## Shipped beside the program

The licence texts are in the folder of each part, or in the folder `Licences`.

| Part | Folder | Licence |
|---|---|---|
| [7-Zip and Merge7z](https://github.com/WinMerge/merge7z) | `Merge7z` | LGPL, with BSD parts and the unRAR restriction |
| [Frhed](https://github.com/WinMerge/frhed) (binary files) | `frhed` | GPL-2.0 |
| [WinIMerge](https://github.com/WinMerge/winimerge) (pictures), with FreeImage | `WinIMerge` | GPL-2.0 |
| [WinWebDiff](https://github.com/WinMerge/winwebdiff) (web pages), with LibXDiff, RapidJSON, WebView2 and WIL | `WinWebDiff` | BSD; the libraries have their own texts |
| [darkmodelib](https://github.com/WinMerge/darkmodelib) | `darkmodelib` | MPL-2.0 |
| [Tree-sitter grammars](https://github.com/WinMerge/tree-sitter-grammars) | `TreeSitterGrammars` | MIT; the INI grammar is Apache-2.0 |
| [cliphcat](https://github.com/WinMerge/cliphcat) | `Commands\cliphcat` | MIT |
| [jq](https://github.com/jqlang/jq) | `Commands\jq` | MIT; its parts have their own notices |
| [MD4C](https://github.com/mity/md4c) | `Commands\md4c` | MIT |
| [HTML Tidy](https://github.com/htacg/tidy-html5) | `Commands\tidy-html5` | HTML Tidy licence |
| [GNU patch](https://www.gnu.org/software/patch/) 2.7.6, from [MSYS2](https://packages.msys2.org/base/patch), with the MSYS2 runtime (`msys-2.0.dll`) and the GCC runtime (`msys-gcc_s-1.dll`) | `Commands\msys2` | GPL-3.0; the MSYS2 runtime is LGPL-3.0-or-later, the GCC runtime GPL-3.0 with its runtime exception |
| Microsoft OpenMP runtime (`vcomp140.dll`) | `WinIMerge` | Microsoft Visual Studio redistributable file |

## Source code

Each version on the [Releases](https://github.com/RavichandranRaghu/EazyCompare/releases) page has the source code beside the installers:

| File | What is in it |
|---|---|
| `EazyCompare-<version>-Source.zip` | Eazy Compare with all its libraries, 7-Zip, Merge7z, Frhed, WinIMerge with FreeImage, WinWebDiff and darkmodelib |
| `EazyCompare-<version>-GNU-Source.zip` | GNU patch, the MSYS2 runtime and the GCC runtime |

`Installer/EazyCompare/MakeSource.ps1` makes these files from the same versions as the shipped programs.

## Not shipped

Some menu commands use Apache Tika, CFR, Java, PlantUML, q or yq. These programs are not in the packages. Their licences are in `Plugins/Commands`.

GoogleTest (BSD-3-Clause) is used only for the tests.
