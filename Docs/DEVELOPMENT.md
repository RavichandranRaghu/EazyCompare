# Development guide

How to work on Eazy Compare day to day. Install the tools and make your first build with [BUILDING.md](BUILDING.md), and read the [rules](../CONTRIBUTING.md#rules) before you change something.

- [The daily loop](#the-daily-loop)
- [How the program fits together](#how-the-program-fits-together)
- [How to add something](#how-to-add-something)
- [Tests](#tests)
- [Before you open a pull request](#before-you-open-a-pull-request)
- [When something goes wrong](#when-something-goes-wrong)

## The daily loop

1. Open **Developer PowerShell for VS 2022** in the source folder.
2. Change the code.
3. Build. After a small change this takes one to two minutes:

   ```powershell
   $env:PATH = "$PWD;$env:PATH"
   msbuild EazyCompare.sln /t:Build /p:Configuration=Release /p:Platform=x64 /m /v:m
   ```

4. Start the new program with its own settings file, so that your normal settings and history stay as they are:

   ```powershell
   Build\x64\Release\EazyCompare.exe /inifile "$env:TEMP\eazy-test.ini" old.txt new.txt
   ```

5. Run the [tests](#tests).
6. Put back the files that a build rewrites, unless you meant to change them:

   ```powershell
   git restore Translations Src/MergeAppLib.h
   ```

Close Eazy Compare before you build. Windows cannot replace a program that is running.

To look inside the running program, open `EazyCompare.sln` in Visual Studio, choose **Debug** and **x64**, make **Merge** the startup project and press F5.

## How the program fits together

Eazy Compare is a C++ program that uses MFC, the window library of Visual Studio. Most of it comes from WinMerge.

### Folders

| Folder | What is in it |
|---|---|
| `Src` | The program |
| `Src/Common` | Small helpers for files, texts, settings and windows |
| `Src/CompareEngines` | Ways to compare two files in a folder comparison: contents, bytes, date and size, and others |
| `Src/FilterEngine` | File filters and their expressions |
| `Src/diffutils`, `Externals/xdiff` | The code that finds the different lines |
| `Src/res` | Icons and other pictures, made from `Artwork` |
| `Externals/crystaledit` | The text editor, with the colours for each language |
| `Externals` | Libraries of other projects |
| `Plugins` | Converters for other file types, and script plug-ins |
| `ShellExtension` | The right-click menu in File Explorer |
| `Installer/EazyCompare` | Installer and portable ZIP |
| `Testing` | Unit tests, test files and the check of the rules |

### Comparing two files

1. `MergeCmdLineInfo` reads the command line, and `MainFrm` opens the right kind of window.
2. `FileTransform` converts the files if a plug-in is chosen, for example a Word document to text.
3. `MergeDoc` holds the texts of all sides. It asks `DiffWrapper` for the list of differences.
4. `MergeEditView` shows one side. It is based on the editor in `Externals/crystaledit`.
5. `LocationView` draws the strip on the left, and `LineDetailsBar` the lines at the bottom.

### Comparing two folders

1. `DirDoc` starts the comparison with a `DiffContext`, which holds the settings and the result.
2. `DirScan` goes through the folders on other threads and compares each pair of files with `FolderCmp` and `CompareEngines`.
3. `DirView` shows the list.

Tables use the text window. Binary files, pictures and web pages have their own: `HexMergeFrm`, `ImgMergeFrm` and `WebPageDiffFrm`.

### Parts that are new in Eazy Compare

| File in `Src` | What it does |
|---|---|
| `HomeFrame`, `SessionStore`, `SessionListPopup` | Home page, saved sessions and workspaces |
| `DiffListBar` | List of differences with marks, notes and report |
| `SearchBar`, `CommandSearchDlg` | Search in the text, and search for a command |
| `RulesPage`, `TextFormats`, `TextFormatsDlg` | Compare rules and text formats |
| `DerivedText`, `FileProperties` | Other views of a file, such as sorted keys |
| `FolderSync`, `FolderSyncDlg` | Folder Sync: the rules without a window, and the window |
| `GitFile` | Older versions of a file from Git |
| `Recovery` | Copies of unsaved text |
| `UpdateCheck`, `UpdateBar` | Newer versions |
| `ToolbarButtons`, `EazyIcons`, `StateIcons` | Toolbars and icons |

Keep rules and calculations apart from windows, as in `FolderSync` and `FolderSyncDlg`. Code without a window can be tested.

## How to add something

### A menu command

1. Add an ID to `Src/resource.h`. Use a number that is not used yet.
2. Add the entry to `Src/Merge.rc`. There are three main menus: `IDR_MAINFRAME` when nothing is open, `IDR_MERGEDOCTYPE` for files and `IDR_DIRDOCTYPE` for folders. The right-click menu of the text is `IDR_POPUP_MERGEVIEW`.
3. Write the function and connect it with `ON_COMMAND` in the class that does the work: `MainFrm` for the whole program, `MergeDoc` or `MergeEditView` for a text comparison, `DirView` for a folder comparison. `ON_UPDATE_COMMAND_UI` makes it grey when it cannot be used.
4. For an icon, add a line to `m_MenuIcons` in `Src/MainFrm.cpp`.
5. Describe it in the [user guide](USER-GUIDE.md).

The command search finds the new entry by itself.

### An icon

Draw it in `Artwork/icons.js`. [BUILDING.md](BUILDING.md#icons) has the steps, and [ORIGINAL-WORK.md](ORIGINAL-WORK.md) says what is allowed.

### A setting

1. Give it a name in `Src/OptionsDef.h` and a default value in `Src/OptionsInit.cpp`.
2. Read it with `GetOptionsMgr()->GetBool(...)`, `GetInt` or `GetString`, and write it with `SaveOption`.
3. If people should see it, add it to a page of the options: `Src/Prop*.cpp` and its window in `Src/Merge.rc`.

Never change the name or meaning of an old setting. People would lose what they chose.

### A text that people see

Write it in short, plain English, in `Src/Merge.rc` or as `_("Text")` in the code. A build adds it to `Translations/EazyCompare/English.pot` and to all PO files when `Merge.rc` has changed. After a change only in the code, run `cscript CreateMasterPotFile.js` and `powershell -ExecutionPolicy Bypass -File UpdatePoFilesFromPotFile.ps1` in that folder. Texts that must stay the same in every language go into `StringBlacklist.txt`. Do not join sentences from pieces; use `%1` for the part that changes, because other languages have another word order.

### A source file

Add it to `Src/Merge.vcxproj`, and start it with the same notice as `Src/FolderSync.cpp`. If a test needs it, add it to `Testing/GoogleTest/UnitTests/UnitTests.vcxproj` too.

## Tests

A build also makes the unit tests. Run them all in their own folder, because they read test files from there:

```powershell
cd Testing\GoogleTest\UnitTests
.\UnitTests.exe --gtest_brief=1
```

While you work on one thing, run only its tests:

```powershell
.\UnitTests.exe --gtest_filter=DerivedText.*
.\UnitTests.exe --gtest_list_tests
```

To add a test, look at `Testing/GoogleTest/DerivedText/DerivedText_test.cpp`. Test what the code does for its user, with the odd cases: empty files, a missing last line ending, very long lines and other alphabets.

Windows and colours have no automatic tests. `pwsh Testing/CheckDrawing.ps1` finds old pixels that stay behind after scrolling and resizing, and makes enlarged pictures for you to look at. [CLAUDE.md](../CLAUDE.md) lists the common mistakes. `pwsh Testing/CheckUse.ps1` uses the program like a person: it changes paths, saves, and reads the folder list. Also try the light, dark and colour-safe themes yourself, start the program in dark, and use the keyboard only.

## Before you open a pull request

- [ ] It builds without new warnings
- [ ] All unit tests pass
- [ ] `pwsh Testing/CheckRepoRules.ps1` finds no problems
- [ ] `git status` shows only files that you meant to change
- [ ] You tried it in the program, and the user guide is up to date

GitHub then builds the x64, ARM64 and x86 versions, runs the tests, makes the packages and checks the rules. Open the red entry in **Checks** to see what failed. `main` must always build.

## When something goes wrong

| Problem | What to do |
|---|---|
| `cannot open file ... EazyCompare.exe` during the build | Eazy Compare is still running. Close it. |
| Many translation files changed | A build did that. Run `git restore Translations Src/MergeAppLib.h`. |
| `An Application Control policy has blocked this file` | Smart App Control of Windows, or a rule of your company, blocks programs without a signature. Look in **Windows Security > App & browser control**, or ask your administrator. |
| A changed theme is not used | Copy the `ColorSchemes` folder to the build folder again. |
| Tests cannot find their files | Start `UnitTests.exe` in its own folder. |
| The program behaves differently on another computer | **Help > Configuration** shows the version, the settings and the plug-ins. Remove private paths before you share it. |

Problems with the tools are in [BUILDING.md](BUILDING.md#problems). Still stuck? [Ask](https://github.com/storiesopen/EazyCompare/issues/new/choose).
