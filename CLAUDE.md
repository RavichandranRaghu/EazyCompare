@AGENTS.md

## Check the look zoomed in

After every change of a window, bar, list or colour, before you say that it works:

1. Build, then run `pwsh Testing/CheckDrawing.ps1`. It scrolls, resizes and opens bars, and finds old pixels that stay behind.
2. Open the enlarged pictures it makes and look at them. For places it does not cover, such as Options, Rules, Folder Sync, message boxes and menus, take a picture and enlarge it 2 to 4 times.
3. Look in the light and the dark theme, and also **start** the program in dark. Switching the theme can hide mistakes.

Common mistakes:

| What you see | Usual cause |
|---|---|
| Pieces of a control on top of another one after scrolling or resizing | `MoveWindow` copies old pixels along. Use `WindowBorder::MoveControl`. |
| Text from below shows through check boxes, or black corners around buttons | The window behind them returns `TRUE` in `OnEraseBkgnd` without drawing its background |
| White fields or buttons, or dark text, in the dark theme | The dark styles are set only when the theme changes. Call `setWindowCtlColorSubclass` and `setChildCtrlsSubclassAndThemeEx` when the window is made too. |
| A white message box in the dark theme | `::MessageBox`. Use `AfxMessageBox`. |
| A darker box behind a label | The label and its bar use different background colours |
| A text such as "RO" that should be hidden comes back after resizing | A layout function sets the style of a field again |
| Borders that are missing, doubled, dark or thick, or lines that do not meet | Two neighbours both draw the edge. Use `WindowBorder::GetLineColor`. |
| Cut text, or controls on top of each other | Fixed sizes. Try a narrow window, 100% to 200% scaling and a long language such as German. |

A picture made with `PrintWindow` asks for a fresh drawing and hides the first two mistakes. Copy the pixels that the window has now, and only from inside the window, never the whole screen.

## Releases on GitHub

The Releases page shows only two versions: the newest finished one and the newest beta. When a finished version is newer than every beta, it is the only one.

After a new version:

1. Publish it, and check that its downloads work: download the files and compare them with `SHA256.txt`. Wait until **Update test** has passed: `gh run list --workflow update-test.yml`.
2. Only then delete the older releases and their `eazy-v*` tags. Deleting cannot be undone, so name them first. The maintainer agreed to this rule on 2026-12-29.
3. Never delete the newest finished version for a beta, and never delete tags without `eazy-`.
