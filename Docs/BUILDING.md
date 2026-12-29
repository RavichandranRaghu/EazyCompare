# How to build Eazy Compare

You need Windows 10 or 11 and about 10 GB of free space.

## 1. Install the tools

- [Git](https://git-scm.com/)
- [7-Zip](https://www.7-zip.org/)
- [Python 3](https://www.python.org/)
- Visual Studio 2022 or its Build Tools, with **Desktop development with C++**, **C++ MFC** and **C++ ATL** for the v143 tools, and a Windows 10 or 11 SDK
- Only for the ARM64 version: **MSVC v143 ARM64 build tools**, with **C++ MFC** and **C++ ATL** for ARM64

## 2. Get the source

Use a short folder such as `C:\Source`. Some libraries have long file names.

```bat
git config --global core.longpaths true
git clone https://github.com/storiesopen/EazyCompare
cd EazyCompare
```

Do not add `--recurse-submodules`. It also gets sample files of other projects, which takes long and can ask for an SSH key.

**Everything with one command:** this gets the libraries and helper programs, builds, tests and makes the installer. Without `-Package` you do not need Inno Setup.

```powershell
powershell -ExecutionPolicy Bypass -File Tools\Build.ps1 -Test -Package
```

Use `-Platform arm64` or `-Platform x86` for the other versions. The rest of this page explains the single steps.

```bat
git submodule update --init --depth 1
DownloadDeps.cmd
```

`DownloadDeps.cmd` downloads helper programs made by the WinMerge project (7-Zip plug-in, hex, picture and web page views) and copies the filters and color themes to the build folder.

## 3. Build

Open **Developer PowerShell for VS 2022** in the source folder and run:

```bat
msbuild EazyCompare.sln /t:Build /p:Configuration=Release /p:Platform=x64 /m
msbuild ShellExtension\ShellExtension\ShellExtension.vcxproj /p:Configuration=Release /p:Platform=x64
msbuild ShellExtension\EazyCompareContextMenu\EazyCompareContextMenu.vcxproj /p:Configuration=Release /p:Platform=x64 /p:SolutionDir=%CD%\ShellExtension\
```

In PowerShell, write `$PWD` instead of `%CD%`.

The program is `Build\x64\Release\EazyCompare.exe`. The second command builds the right-click menu for File Explorer, `ShellExtensionx64.dll`; the installer and ZIP contain it as `EazyCompareMenu.dll`. The third builds the menu for the first right-click menu of Windows 11. The installer needs it for x64 and ARM64, but not for x86.

### Other processors

Use the same commands with these changes:

| Version | `EazyCompare.sln` | `ShellExtension.vcxproj` | Build folder | File Explorer menu |
|---|---|---|---|---|
| x64 | `/p:Platform=x64` | `/p:Platform=x64` | `Build\x64\Release` | `ShellExtensionx64.dll` |
| ARM64 | `/p:Platform=ARM64` | `/p:Platform=ARM64` | `Build\ARM64\Release` | `ShellExtensionARM64.dll` |
| x86 (32-bit) | `/p:Platform=x86` | `/p:Platform=Win32` | `Build\x86\Release` | `ShellExtensionU.dll` |

If a color theme was changed, copy the `ColorSchemes` folder to the build folder again.

## 4. Run the tests

The solution also builds the unit tests.

```bat
cd Testing\GoogleTest\UnitTests
.\UnitTests.exe
```

All tests must pass. Each build replaces `UnitTests.exe`, so run it before you build for another processor. The ARM64 tests run only on an ARM computer.

GitHub builds all three versions. It tests x64 and x86 on the build computer. On a real ARM computer it runs the ARM64 tests and starts the program.

To check the notices, the list of pictures and the links in the documents, run this in the source folder with [PowerShell 7](https://github.com/PowerShell/PowerShell):

```powershell
pwsh Testing/CheckRepoRules.ps1
```

## Icons

The logo of the website is drawn in `Artwork/logo.js`. The program icon is the same logo as a pencil sketch, drawn in `Artwork/app-icon.js`.

All other icons are drawn in `Artwork/icons.js`, in one style with light and dark colours. You need [Node.js](https://nodejs.org/) to make the pictures:

| Command | What it makes |
|---|---|
| `node Artwork/icons.js` | The SVG files in `Artwork/icons` and the list `Artwork/icon-order.txt` |
| `node Artwork/render.js` | The same, and the pictures in `Src/res`: `EazyIcons*.png`, `EazyIconsDark*.png`, `mg_icons.png` (the marks beside the lines) the `.ico` files, and `LogoImages` |

`render.js` draws with the installed Chrome or Edge. If it does not find one, add the path of the browser to the command.

The toolbars and menus use the same pictures. When you add an icon, draw it after the last one in `icons.js` and add its name at the end of the list in `Src/EazyIcons.h`. `Artwork/icon-order.txt` and `Src/EazyIcons.h` must have the same order.

## Problems

| Problem | What to do |
|---|---|
| `'X.cmd' is not recognized` during the build | Windows does not search the current folder. Add the source folder to `PATH` for this window. |
| Hex, picture or web page compare does not open | Run `DownloadDeps.cmd` again. |
| `7-Zip is not installed` | Install 7-Zip in its normal folder. |

## Installer and portable ZIP

Install [Inno Setup 6](https://jrsoftware.org/isinfo.php), build the Release version and its File Explorer menu, then run:

```powershell
powershell -ExecutionPolicy Bypass -File Installer\EazyCompare\MakePackage.ps1 -Platform x64
```

Use `x64`, `arm64` or `x86`. Without `-Platform` it makes the x64 package. The files are written to `Build\EazyCompare`:

- `EazyCompare-<version>-<x64|arm64|x86>-Setup.exe`
- `EazyCompare-<version>-<x64|arm64|x86>-Portable.zip`
- `SHA256.txt` with the checksums of all installers and ZIPs in that folder

The x86 installer runs only on 32-bit Windows, because File Explorer of a 64-bit Windows cannot load the 32-bit menu.

## First right-click menu of Windows 11

Windows 11 shows a program in its first right-click menu only if the program has a signed package. Our installer is not signed yet, so it adds only the menu under **Show more options**. To see the first menu on your own computer:

1. Build `ShellExtension\EazyCompareContextMenu\EazyCompareContextMenu.vcxproj` (x64 or ARM64), or install a version that contains `EazyCompareContextMenu.dll`.
2. Run the script with the folder of `EazyCompare.exe`:

```powershell
powershell -ExecutionPolicy Bypass -File ShellExtension\Windows11Menu.ps1 -Program "$env:LOCALAPPDATA\Programs\Eazy Compare"
```

The script makes a certificate, signs the package, deletes the private key and asks for administrator rights to trust the certificate on this computer. `-Remove` undoes all of it.

## Make a release (maintainer)

Follow the [release rules](RELEASES.md). These are the steps:

1. Check that the newest build on `main` passed.
2. Choose the number as described in [VERSIONS.md](VERSIONS.md). Something new needs a [beta](VERSIONS.md#beta-versions) first. Set it in `Version.h`, and list the changes in [CHANGES.md](CHANGES.md). Push this and wait for the build.
3. Push a tag with the same number, for example `git tag eazy-v1.0.0` and then `git push origin eazy-v1.0.0`. Tags without `eazy-` belong to WinMerge.
   - For a beta, `Version.h` has `1,1,0,1` in the two lines with commas and `"1.1.0-beta.1"` in the two lines with quotes, and the tag is `eazy-v1.1.0-beta.1`. A finished version has 0 as the fourth number.
4. GitHub builds and tests it again and makes a **draft** release with three installers, three ZIPs, two source code ZIPs and one `SHA256.txt`. If you change the version of a helper program in `DownloadDeps.cmd`, change it in `Installer/EazyCompare/MakeSource.ps1` too.
5. [Test the files of the draft](RELEASES.md#3-test-the-files-that-people-will-get), edit the notes, then publish the draft on the Releases page. A beta must have **Set as a pre-release** checked. GitHub sets it by itself for a beta tag.

## Website

The [website](https://storiesopen.github.io/EazyCompare/) is in `Website`. It uses the pictures in `Docs/Images`. After a change on `main`, `.github/workflows/website.yml` puts it online, when the repository variable `WEBSITE_ONLINE` is `yes`.
