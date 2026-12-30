# Release rules

What must be true before a version goes out, and what happens after it. [VERSIONS.md](VERSIONS.md) explains the numbers, and [BUILDING.md](BUILDING.md#make-a-release-maintainer) has the commands.

The rules are for finished versions and betas, and also for urgent fixes.

## 1. Who decides

1. Only the maintainer decides that a version goes out. Passed tests, an approved pull request or the report of an AI tool are not a decision.
2. The decision is for one version. A new build needs a new decision.

## 2. Do not publish when

- text or files can get lost, or a comparison shows something wrong
- the program does not start, or crashes in normal use
- there is a new security problem
- installing, updating or removing does not work
- a check on GitHub failed or did not run
- a file is missing, or does not match `SHA256.txt`

A smaller known problem may go out if the release notes name it. A missing translation does not stop a release.

## 3. Test the files that people will get

1. Test the installer and the ZIP of the draft release, not a build from your own computer.
2. Always try this: start, compare two files, compare two folders, edit, save, open the saved file again, and everything that changed.
3. Update from the version before, inside the program: **Download**, then **Restart**.
4. For an urgent fix, test the fix and what it can break. The checks on GitHub stay the same.
5. Write down what was tested, on which Windows, and what was not. A skipped test is not a passed test.
6. If a check fails, find out why. Running it again is fine, but it must then pass by itself, on the same commit. Never turn a check off to get a version out.

## 4. One commit, one version

1. A version is built from the commit of its tag, never from "whatever is on `main` now".
2. If anything in the program, the libraries or the installer changes after the test, build and test again.
3. Publish exactly the files that were tested. Do not build them again.
4. Never replace a published file, move a published tag or use a number twice, also not after the version was deleted. A mistake gets a new number.
5. A finished version is the same program as its last beta, only with the new number.

## 5. Release notes

1. Say first what may surprise people: what works differently, and what no longer works.
2. Then what is new and what is fixed, in plain words.
3. Name known problems, and say which older version the changes are compared with.

## 6. After publishing

1. Download the public files and compare them with `SHA256.txt`.
2. Wait until **Update test** on GitHub has passed. It installs every older version that is online, and clicks **Download** and **Restart** in it. Check that the website and "Latest" show the right version.
3. Only then remove the older versions. Only the newest finished version and the newest beta stay.
4. If a version turns out to be bad, say so in its release notes at once and bring out a fixed one with a new number.

## 7. Urgent fixes

If waiting does more harm than going out early, a fix may skip a part of section 3. The checks on GitHub, `SHA256.txt` and the maintainer's decision are never skipped. The release notes say what was not tested, and it is tested afterwards.
