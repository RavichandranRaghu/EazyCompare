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

## What always keeps working

Until the first number goes up:

- **Settings:** a setting keeps its name and its meaning. A new version reads the settings of every older one.
- **Files:** project files, filters and folder comparisons that were saved with an older version open in the new one.
- **Command line:** every option stays.
- **Updates:** an installed version finds and installs the newest one. For this, tags, file names, `SHA256.txt` and the number of the project on GitHub stay as they are.

If something must change, the new version also understands the old form. `Testing/CheckRepoRules.ps1` compares the names of settings and options with the last finished version, and the installer test updates from it.

A bug in the update itself is fixed in the newest finished version too, not only in the beta. Otherwise people cannot get the version with the fix.

## Beta versions

A beta is a version for people who want to test early. Its number is the one of the coming version with a counter, such as **1.1.0-beta.1**.

| Change | Way to everybody |
|---|---|
| The first or the middle number goes up | At least one beta, and at least a week of testing |
| Only fixes (the last number) | No beta needed. An urgent fix goes out at once. |

1. The first beta is `1.1.0-beta.1`. After fixes comes `1.1.0-beta.2`, and so on.
2. New things are finished before the first beta. Between betas there are only fixes.
3. When a beta has no known serious problem, the same state becomes **1.1.0**. It is newer than all its betas. Serious means lost work, a crash, a wrong comparison, or an update that does not work.
4. A beta is a **pre-release** on GitHub. The website, the update check and "Latest" stay at the newest finished version.
5. People get betas only if they choose **Also offer beta versions, for testing** in **Tools > Options > General**. A beta that somebody installed always finds the next beta, also without this option. When the finished version is out, they get that one.

There are no alpha versions, release candidates or nightly builds. 1.0.0 came out before this rule and had no beta.

## In the program

**Help > About** shows the version of Eazy Compare and the version of WinMerge that it is based on.

[RELEASES.md](RELEASES.md) has the rules for a release, and [BUILDING.md](BUILDING.md#make-a-release-maintainer) the commands.
