# How to build Eazy Compare

You need Windows 10 or 11 and about 10 GB of free space.

## 1. Install the tools

- [Git](https://git-scm.com/)
- [7-Zip](https://www.7-zip.org/)
- [Python 3](https://www.python.org/)
- Visual Studio 2022 or its Build Tools, with **Desktop development with C++**, **C++ MFC** and **C++ ATL** for the v143 tools, and a Windows 10 or 11 SDK

## 2. Get the source

```bat
git clone --recurse-submodules https://github.com/RavichandranRaghu/EazyCompare
cd EazyCompare
DownloadDeps.cmd
```

`DownloadDeps.cmd` downloads the helper programs of WinMerge (7-Zip plug-in, hex, picture and web page views) and copies the filters and color themes to the build folder.

## 3. Build

Open **Developer PowerShell for VS 2022** in the source folder and run:

```bat
msbuild WinMerge.sln /t:Build /p:Configuration=Release /p:Platform=x64 /m
```

The program is `Build\x64\Release\EazyCompare.exe`.

If a color theme was changed, copy the `ColorSchemes` folder to `Build\x64\Release\` again.

## 4. Run the tests

The solution also builds the unit tests.

```bat
cd Testing\GoogleTest\UnitTests
.\UnitTests.exe
```

All tests must pass.

## Icons

All new icons are drawn in `Artwork/icons.js`. `node Artwork/icons.js` writes the SVG files. The PNG strips in `Src/res/EazyIcons*.png` are rendered from the same drawings, in the order of `Artwork/icon-order.txt`.

## Problems

| Problem | What to do |
|---|---|
| `'X.cmd' is not recognized` during the build | Windows does not search the current folder. Add the source folder to `PATH` for this window. |
| Hex, picture or web page compare does not open | Run `DownloadDeps.cmd` again. |
| `7-Zip is not installed` | Install 7-Zip in its normal folder. |

## Installer and portable ZIP

Install [Inno Setup 6](https://jrsoftware.org/isinfo.php), build the x64 Release version, then run:

```powershell
powershell -ExecutionPolicy Bypass -File Installer\EazyCompare\MakePackage.ps1
```

The files are written to `Build\EazyCompare`.
