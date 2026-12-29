# Eazy Compare user guide

## Which download to choose

| Name of the file | For |
|---|---|
| `x64` | Most PCs, with 64-bit Windows |
| `arm64` | Windows 11 on an ARM processor |
| `x86` | 32-bit Windows 10. The portable ZIP also runs on 64-bit Windows. |

Files that end in `Setup.exe` install the program. The `Portable.zip` files need no installation: unpack one and start `EazyCompare.exe`.

## First comparison

1. Start Eazy Compare. The **Home** page opens.
2. Choose **Text Compare** or **Folder Compare**, or **Open Files...** to choose both sides at once.
3. Click the folder button beside each path box to open a file, or drop files on the window.

You can also start it with two paths: `EazyCompare.exe "C:\old\file.txt" "C:\new\file.txt"`

![Home](Images/home.png)

To compare with another file, click the path above the text, type or paste the new path and press **Enter**. **Esc** goes back. The name alone is enough for a file in the same folder. Both sides can show the same file.

## Reading the result

![Text compare](Images/text-compare.png)

- **Light pink line:** the line is different. **Red letters:** the part that is different.
- **Diagonal pattern:** this side does not have the line.
- **Strip on the left:** a map of the file. Click it to jump.
- **Bottom pane:** the line you clicked, from every side.
- **All, Diffs, Same, Context:** choose which lines are shown.
- **Minor:** show or hide the highlighting of minor differences.

## The strip, the bottom lines and the small buttons

- **Left strip:** the whole file in small. Red marks are differences, the box is the part you see and the blue triangle is your line. Click or drag in it to go there.
- **Tabs:** one comparison shows only its title. From the second one, each has a tab. Right-click a tab to close the others.
- **Line numbers:** choose **View > View Line Numbers**.
- **Bottom lines:** the current line of each side under each other. Click the arrow to copy only this line to the other side. The arrow is pale when both lines are the same. `»` is a tab and `¤` a line ending.
- **Small buttons at the bottom right:** previous and next. The circle between them chooses what they go to: difference sections, search results, bookmarks, edits or conflicts.

## Copying changes

- Click the arrow beside a section to copy it to the other side.
- Hold **Ctrl** and click in the margin to copy one line.
- **Ctrl+S** saves. Nothing is written to your files before you save.
- If another program changes an open file, Eazy Compare asks **Reload?** when you come back to its window. If you answer **No**, it asks again only after the next change. **Tools > Options > General > Auto-reload modified files** can turn this off, or ask at once.

## Rules

**Rules** in the toolbar says which differences matter. Checked differences are important.
Choose **Use for this comparison only** to leave other comparisons as they are.

![Compare rules](Images/compare-rules.png)

## Starting from File Explorer

1. Right-click the first file or folder and choose **Select Left File to Compare** or **Select Left Folder to Compare**.
2. Right-click the second one and choose **Compare with "..."**. It can also be the same file.

- Select two or three items together and choose **Compare** to do it in one step.
- For three sides, choose **Select Middle for 3-Way Compare** on the second item.
- In Windows 11, choose **Show more options** first, or press Shift+F10. Windows shows a program in its first menu only if the installer is signed, and ours is not signed yet. Developers can add it on their own computer, see [BUILDING.md](BUILDING.md#first-right-click-menu-of-windows-11).

The installer adds this menu. With the portable version, use **Tools > Options > Shell Integration**.

## Sessions and workspaces

The **Sessions** button shows a list with new comparisons, saved sessions, workspaces and the comparisons you opened recently, by day.

- **Session > Save Session...** keeps the paths, rules, filters and converters under a name. Use `\` to put it in a folder, for example `Project\Orders`.
- **Locked** protects a saved session from being replaced.
- **Session > Workspaces > Save Workspace...** saves all open tabs together.
- **Reopen Tabs at Startup** brings back the tabs of the last run, see below. It is on at first.
- On the Home page, right-click a session to pin, lock, rename or delete it.

### Tabs of the last run

The next start opens the same tabs, with the same one in front and at the same line.

- Unsaved, new and pasted text comes back as well, so Eazy Compare does not ask about it when it closes. Your files are changed only when you save. If you close only a tab, it asks as usual.
- After the restart, one **Undo** (Ctrl+Z) goes back to the text of the file. Earlier undo steps are gone.
- If another program changed a file in the meantime, Eazy Compare asks if it should be loaded again, and asks before it is overwritten.
- Tabs whose files are gone are left out, except if they have unsaved text. If the drive is not connected, the tab comes back when it is.
- Images, hex data and unfinished three-way merge results are not kept unsaved. Eazy Compare asks about them. Hex, image and folder tabs open at the top.
- Only the window that was started without files keeps its tabs. A window opened from File Explorer or Git asks about unsaved text.

The unsaved text is not encrypted. It is in the folder `%APPDATA%\EazyCompare\Unsaved` until Eazy Compare closes the next time after you saved it or closed its tab.

## Lining up and isolating lines

- **Edit > Align With...:** choose it on a line of one side, then on the matching line of the other side.
- **Edit > Isolate:** compares the selected lines, or the section at the cursor, in a new tab.
- **Edit > Add to Substitution Filters:** treats a changed word as equal from now on, for example a new product name. Click the changed line first. **Rules > Substitution Filters** shows the list, where you can change or remove it.

## Cleaning up and quick checks

- **Edit > Convert File** changes tabs to spaces or leading spaces to tabs, and removes spaces at the end of lines. **Increase Indent** and **Decrease Indent** move the selected lines.
- **Edit > Compare Selection to Clipboard** compares the selected text with the text you copied last. No files are needed.
- **Search > Next Edit** and **Previous Edit** go through the places you changed.
- **Session > Compare Parent Folders** opens the folders of the two files as a folder comparison.
- **Session > Compare Info** counts the differences, changed lines and lines that are only on one side.

## Search

![Search](Images/search.png)

**Ctrl+F** opens the search bar and **Ctrl+H** adds replace. **F3** and **Shift+F3** go to the next and previous match.

## Difference list and review

![Difference list](Images/difference-list.png)

**View > Difference List** lists every difference. Click one to go to it.

- Check **Done** when you have reviewed a difference. Right-click it to add a note.
- Marks and notes are kept on your computer, also when lines move. They are not written to your files.
- **View > Save Review Report...** makes a web page with the list, marks and notes.

## Other views of the same files

**Session > Compare Content As** opens the files again in a new tab, changed so that unimportant differences disappear:

| View | Use it for |
|---|---|
| Properties | Version, size and details of programs, photos, music and videos |
| Sorted Keys | Properties, INI, JSON and XML files with a different order |
| Java without Comments | Java files with different comments or spacing |
| Log without Times and Numbers | Log files of two runs |
| Hidden Passwords and Tokens | Showing a comparison to others |
| Tidy XML, JSON, YAML, HTML | Files written on one long line |
| Java Class, Documents | `.class` files, PDF and Office files |

**Java Class** and **Documents** need Java and download a free converter from its own website the first time. **Tidy YAML** asks before it downloads the free program yq.

**Hidden Passwords and Tokens** finds common names such as `password` and `token`. A changed password is not shown as a difference. Always look through the result before you share it.

## Compare with Git

**Session > Compare with Git** compares the file on the side in use with the last commit, or with a branch, tag or commit you type. Git must be installed.

## Folders

![Folder compare](Images/folder-compare.png)

- Each side has its own name column. If a file or folder is only on one side, the other side is empty in that row.
- **Diffs**, **Same**, **Left Only** and **Right Only** choose which files are listed.
- **Session > Release Summary...** makes a web page with the added, removed and changed files of two versions.
- **Session > Compare Report...** makes a full report. To get a PDF, open it in a browser and print to PDF.

## Filter a folder comparison

Type names in the box above the list, for example `*.java;*.xml`, and choose **Apply**. Only those files are shown. If you close the box, all files are shown again. **Ctrl+Shift+L** brings it back.

## Folder Sync

![Folder Sync](Images/folder-sync.png)

Folder Sync makes two folders alike. Choose **Folder Sync** on the Home page, or **Session > Synchronize Folders...** in a folder comparison.

| Choice | What it does |
|---|---|
| Update Right, Update Left | Copies new and newer files in one direction. Nothing is deleted. |
| Update Both | Copies new and newer files in both directions. Nothing is deleted. |
| Mirror to Right, Mirror to Left | Makes one side the same as the other. Files that are only there are deleted, and newer files are replaced too. |

1. Choose what to do. The list shows every file with its action and the reason.
2. Right-click files to change their action, or to leave them alone. For a folder, this is also for everything in it.
3. Choose **Synchronize...** and confirm the numbers.

To keep your files safe:

- Nothing is changed before you confirm.
- Replaced and deleted files go to the Recycle Bin. A file that cannot go there, for example on some network drives, is left alone. Remove the check mark to replace and delete such files for good.
- Files that were changed after the comparison, files that are hidden or filtered, or that the buttons and the box above the list do not show, and links are not touched.
- If a file cannot be copied, nothing is deleted.
- Files that your compare rules call the same are left alone.

## Themes

![Dark theme](Images/dark-theme.png)

**View > Theme:** Light, Dark, Colour-Safe (orange and blue instead of red and green), or the same as Windows.

## Finding a command

Press **Ctrl+Shift+P** and type a part of the name.

## After a crash

Unsaved text is copied every 20 seconds. If Eazy Compare did not end normally, it offers the copies when you start it without files.

## Team settings

**Tools > Team Settings > Save Team Settings...** writes your compare rules and text formats to a file. Others load it from the same menu. Paths and passwords are not included.

## Text formats

**Tools > Text Formats...** sets the file types, tab width, encoding and extra colored words of each format. It can also remove spaces at line ends, or change leading spaces to tabs, whenever you save a file of that format. **Export...** writes your changes to a file that others can import.

## Options

**Tools > Options...** has the settings of the program: language, colors, editor, backups, archives and the menu in File Explorer. Settings that decide which differences count are in **Rules**.

## Filters

**Tools > Filters...** has file filters, which leave files and folders out of a folder comparison, and line filters, which ignore differences in lines that match a regular expression.

## Plugins

Plugins read other file types, such as Word and Excel files, or change the text before it is compared. Choose them in the **Tools** menu under **Plugins**.

## Binary files, pictures and web pages

Eazy Compare chooses the window that fits the files. To use another one, choose it in **Session > New Session**, or open the files from Home.

## Command line

```
EazyCompare.exe C:\old\Order.java C:\new\Order.java
EazyCompare.exe /r C:\old C:\new
```

`/r` compares subfolders too. Eazy Compare knows the same options as WinMerge.

## More tools

- **Session > Swap Sides** puts the left side on the right.
- **File > Open Conflict File...** opens a file with conflict marks from Git and shows both sides.
- **Tools > Generate Patch...** writes the differences of the open files as a patch.
- **File > Compare Registry...** compares two keys of the Windows registry.
- **File > Print...** prints the open files.
- **Session > Project Files** saves the open files or folders with their settings as a `.eazy` file that you can give to others.

## Where the settings are

The installed version keeps its settings in the Windows registry under `HKEY_CURRENT_USER\Software\EazyCompare`, and sessions and formats in `%APPDATA%\EazyCompare`. The portable version keeps everything in its own folder: the settings in `EazyCompare.ini`, the rest in `Data`.

To remove an installed version, use **Settings > Apps** in Windows. Your settings and sessions stay, in case you install it again. Delete the two places above if you do not need them.

## More details

Many functions work as in WinMerge. Its [manual](https://manual.winmerge.org/) describes filters, plugins and command-line options in full. Names and menus can differ.

## Updates

![Progress of an update](Images/update.png)

Eazy Compare asks GitHub once a day if there is a newer version. Nothing about you or your files is sent, and nothing is downloaded before you say so. If there is a newer version, a line at the right of the menu says so. **Help > Check for Updates...** looks right now.

1. Choose **Download**. The newer version is downloaded. Before that, nothing is. The line shows the percentage, and **Cancel** stops it.
2. Choose **Restart** when it is ready. Eazy Compare closes, installs the update and opens again with the same tabs and the unsaved text.

- A broken connection or a damaged file is tried again up to three times. After that, the line offers **Try Again**. A damaged file is never installed.
- If you close Eazy Compare during the download, nothing changes. The next check starts again.
- If the update could not be installed, the line says so after the restart.
- The × closes the line until the next day. Without it, the line comes back at the next start.
- To stop the daily check, clear **Look for a newer version of Eazy Compare once a day** in **Tools > Options > General**.
- To test early, check **Also offer beta versions, for testing** in the same place. A beta can have problems, so keep copies of important files and [tell us](https://github.com/storiesopen/EazyCompare/issues/new/choose) what you find. A beta finds the next beta by itself, and you get the finished version when it is out.
- You can also download a newer installer yourself and start it. It replaces the installed version and keeps your settings. If Eazy Compare is open, the installer offers to close it; save your changes first.
- **Repair:** start the installer of the version you already have and choose **Repair**. It puts back missing or damaged program files. Your settings and sessions stay.
- An installer that is older than the installed version says so and asks first.
- The portable version cannot replace itself. **Open Page** shows the download.

## Shortcuts

| Key | Command |
|---|---|
| Ctrl+T | Home page |
| Ctrl+O | Open a file in the side in use |
| Ctrl+S | Save the changed files |
| Ctrl+Shift+S | Save session |
| Ctrl+F | Search, or filter the names in a folder comparison |
| F3, Shift+F3 | Find next, previous |
| Alt+Down, Alt+Up | Next, previous difference section |
| Ctrl+R | Copy the section to the other side |
| Ctrl+Shift+R | Copy the line to the other side |
| Ctrl+D | Select the section |
| F7 | Align with |
| F5 | Reload files, or refresh a folder comparison |
| Ctrl+F5 | Compare again, or refresh the selected items of a folder comparison |
| Ctrl+I | Compare info |
| Ctrl+Shift+P | Find a command |

**Help > List of Shortcuts**, or **Tools > Keyboard Shortcuts > Show List**, shows all of them. **Tools > Keyboard Shortcuts > Classic** brings back the WinMerge keys.
