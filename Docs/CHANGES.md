# Changes

What is new in each version, newest first. [VERSIONS.md](VERSIONS.md) explains the numbers.

## 1.1.0-beta.8

- Downloading an update asks GitHub one question less. When many people behind one internet address looked for updates, it said "The update could not be downloaded".

## 1.1.0-beta.7

- **Download** in the update line gets the newest version. When a newer version had replaced the offered one on GitHub, it said "The update could not be downloaded".

## 1.1.0-beta.6

- The box on the left strip has exactly the lines on the screen. In long files it was too high, so differences that were not on the screen looked as if they were.

## 1.1.0-beta.5

- A beta version always finds the next beta, also when **Also offer beta versions, for testing** is off. Before, it said that it is the newest version.

## 1.1.0-beta.4

Better:

- Folder comparison: each side has its own name column. A file or folder that is only on the right is now shown on the right, with an empty place on the left. If you chose your own columns before, they stay. **Reset** in the column window gives the new ones.
- The path above the text can be changed after one click. It also takes a path in quotes, a path with spaces around it, and the name of a file in the same folder. If the path is wrong, it stays, so you can correct it.
- After an update, the new File Explorer menu works at once. Before, Windows kept the old menu until you signed out.

Fixed, so that no text or file is lost:

- A wrong path in quotes, or a file that another program locks, no longer closes the comparison
- Trim Spaces, Tabs to Spaces and Spaces to Tabs doubled the text of lines that were hidden with **Diffs**, **Same** or **Context**
- Unsaved text that came back at the start had the hidden lines twice
- Trim Spaces removed empty cells at the end of the rows of a tab-separated table. The clean-up commands are now off in tables.
- Replace after Swap could change the wrong text
- Text opened with Isolate or Compare with Clipboard is read-only now, because changes did not reach your file
- Folder Sync leaves files alone that the name box or the buttons above the list hide. An action for a folder is also for everything in it.
- The tabs and the unsaved text are also kept when Windows shuts down or restarts
- If the last tabs cannot be read, their unsaved text is put aside and not deleted
- A tab on a network or USB drive that is not connected comes back when the drive is there

Also fixed:

- The rules of a saved session stayed on for the comparisons after it, and a text session changed the compare method of folders
- A session with ZIP files opens the ZIP files again. Text without a saved file cannot be saved as a session, and Save Workspace says which tabs are missing.
- A session whose file could not be opened gave its name to another tab
- Align With moved the third file of a three-way comparison to a wrong line
- Changing the encoding of a file that was deleted could crash the program
- The name box above a folder comparison showed the last names without using them. Closing it shows all files again.
- With the same file on both sides, saving no longer says that another program changed it
- Load Team Settings says if it worked
- An update keeps your choice about the File Explorer menu, and settings copied from WinMerge no longer hide **Select Left File to Compare**

## 1.1.0-beta.3

- The program icon is a pencil sketch of the two leaves
- Has the changes of 1.0.3

## 1.1.0-beta.2

- Has the changes of 1.0.2

## 1.1.0-beta.1

- The next start opens the tabs of the last run, in the same order, with the same tab in front and at the same line. Turn it off in **Session > Workspaces > Reopen Tabs at Startup**.
- Unsaved, new and pasted text comes back too, so closing no longer asks about it. It is kept in a separate copy. Your files change only when you save. If a file was changed by another program in the meantime, Eazy Compare asks.
- Undo steps from before the restart are not kept, but one **Undo** (Ctrl+Z) goes back to the text of the file.
- Only the window that was started without files keeps its tabs. A window opened from File Explorer or Git asks about unsaved text as before.

## 1.0.4

- **Download** in the update line gets the newest version, and asks GitHub one question less. It said "The update could not be downloaded" when a newer beta had replaced the offered one, or when many people behind one internet address looked for updates.

Fixed, so that no text or file is lost:

- Trim Spaces, Tabs to Spaces and Spaces to Tabs doubled the text of lines that were hidden with **Diffs**, **Same** or **Context**
- Trim Spaces removed empty cells at the end of the rows of a tab-separated table. The clean-up commands are now off in tables.
- Replace after Swap could change the wrong text
- Folder Sync leaves files alone that the name box or the buttons above the list hide. An action for a folder is also for everything in it.

## 1.0.3

- **Help > Check for Updates...** asks before it downloads. It shows the newer version with the buttons **Download** and ×, like the daily check.

## 1.0.2

- The project moved to <https://github.com/storiesopen/EazyCompare>, and the website to <https://storiesopen.github.io/EazyCompare/>. All links in the program have the new addresses.
- The update check finds the project by its number on GitHub, so it also works if the project gets another name.

## 1.0.1

- Beta versions for people who want to test early: **Tools > Options > General > Also offer beta versions, for testing**. It is off at first.
- File Explorer right-click menu: a file can be compared with itself.
- Saving no longer makes a `.bak` copy of the old file. **Undo** (Ctrl+Z) also works after saving, as long as the comparison is open. Turn the copies on in **Tools > Options > Backup Files** if you want them.

Fixed:

- Home page: pieces of the first row stayed on top of the second one after scrolling
- Dark theme: the compared text showed through the search options, the search bar was partly white after a start in dark, the search field on the Home page was white, and "Recent" was hard to read
- Dark theme: the numbers about a comparison were shown in a white window
- "RO" (read-only) was shown for a moment after resizing, although the file can be changed

## 1.0.0

The first version. This is what is different from WinMerge 2.16.60.2. All changes were made from 2026-12-23, and the commit history shows every changed file.

- New name, icon and program file `EazyCompare.exe`
- Own settings and user data folder, with a one-time copy of WinMerge settings
- New light theme and toolbar with labels
- Path row and file details for each side
- Copy arrows, pattern for missing lines, narrow overview strip and line details
- New menus, right-click menu and two shortcut sets
- Search bar with replace
- Home page, saved sessions and workspaces
- Compare Rules window, rules for one comparison, Align With and Isolate
- Text Formats window
- Clean-up commands: tabs to spaces, spaces to tabs, trim trailing spaces, more or less indent
- Compare the selected text with the clipboard, compare the parent folders of two files, go to the next or previous edit, and numbers about a comparison
- Content views: properties, sorted keys, plain Java, plain log, hidden passwords
- Difference list with review marks, notes and report; release summary
- Compare with Git, command search, team settings, recovery of unsaved text
- Dark and colour-safe themes with their own icons
- Folder compare toolbar and columns
- File Explorer right-click menu with "Select Left File" and "Compare with"
- Sessions list with new, saved and recent comparisons
- Project files are saved as `.eazy`; `.WinMerge` files still open
- Small buttons for previous and next beside the text
- Encoding and saving rules for each text format
- Folder Sync: update or mirror two folders, with a list to check first
- Own installers and portable ZIPs for x64, ARM64 and 32-bit (x86) Windows
- Project and plugin files with a document type (DOCTYPE) are refused, for safety
- One open comparison shows only its title; tabs appear from the second one, and Home closes when a comparison is started from it
- Name filter in the folder comparison, scroll bars only where they are needed, and a visible edge around every window
- Thin, light lines between the areas in both themes
- **Help > Check for Updates...** downloads a newer version from GitHub, checks it and installs it after a restart, with the progress in a line beside the menu. Once a day the program looks by itself and offers a newer version; an option stops this
- The installer updates an older version, offers **Repair** when the same version is installed, and asks before it replaces a newer one
- An installer can close the open program, except when there is unsaved text; the next start opens the same comparisons
- Smaller: parts that nothing uses are left out, and Windows keeps the large tables compressed
- F1 opens the right part of our own user guide
- The new texts are translated into all 41 languages, with AI. Texts in the program code can be translated too
- Differences are updated while you type
- Parts of WinMerge that are not used any more are removed: code for Windows XP to 8 and 32-bit ARM, old project files, pictures, menus and texts
- The question to reload a file that another program changed comes once for each change
- All icons are drawn again in one light, rounded style, with light and dark versions; menus use the same sharp pictures as the toolbars
