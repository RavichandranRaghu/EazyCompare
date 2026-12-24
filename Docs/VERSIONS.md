# Version numbers

Eazy Compare has its own numbers, such as **1.4.2**. They are not WinMerge's numbers.

| Part | Goes up when | Example |
|---|---|---|
| Last | There are only fixes | 1.0.0 to 1.0.1 |
| Middle | There is something new, and everything old still works | 1.0.1 to 1.1.0 |
| First | Something old stops working, such as settings, project files or command-line options | 1.1.0 to 2.0.0 |

- When a part goes up, the parts after it start again at 0.
- A published version is never changed. A fix gets a new number.
- Each version has a tag with the same number, such as `eazy-v1.0.0`, and a list of changes in [CHANGES.md](CHANGES.md).
- Taking in a newer WinMerge raises the middle number, or the first one if something old stops working.

**Help > About** shows the version of Eazy Compare and the version of WinMerge that it is based on.

[BUILDING.md](BUILDING.md#make-a-release-maintainer) describes how to make a release.
