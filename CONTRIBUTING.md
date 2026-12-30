# How to contribute

Bug reports, ideas, translations, documents and code are all welcome.

## Report a bug or suggest an idea

Search the [issues](https://github.com/storiesopen/EazyCompare/issues) first, then open a [new one](https://github.com/storiesopen/EazyCompare/issues/new/choose). Remove private information from files and screenshots. Security problems go through [SECURITY.md](SECURITY.md), never a public issue.

If the bug also happens in WinMerge itself, please [report it there](https://github.com/WinMerge/winmerge/issues) so that everyone gets the fix.

## Change something

1. For anything larger than a small fix, open an issue first so that nobody works on the same thing twice.
2. Fork the repository and make a branch from `main`.
3. [Build it and run the tests](Docs/BUILDING.md).
4. Make the change, and follow the rules below. The [development guide](Docs/DEVELOPMENT.md) shows how the program fits together and how to add things.
5. Open a pull request and fill in its form.

## Rules

These apply to everybody, including people who use AI tools.

### Your change

1. One pull request does one thing. Report other bugs you find as separate issues.
2. Move code and change behaviour in separate pull requests.
3. Follow the style of the file you are in: tabs, and braces on their own line.
4. A bug fix comes with a test that fails without it, when that is practical.
5. Never delete, skip or weaken a test to make a check pass.
6. Say what you tested and what you did not.

Settings, saved files and command-line options of older versions must keep working: [what always keeps working](Docs/VERSIONS.md#what-always-keeps-working).

Do not change the version number. The maintainer sets it for each release, as described in [Docs/VERSIONS.md](Docs/VERSIONS.md).

### What people see

7. Everything works with the keyboard, and colour is never the only sign of a difference.
8. New windows and icons work in the light, dark and colour-safe themes and at 100% to 200% scaling.
9. Never show success when something failed or was only partly done.
10. Before losing or overwriting someone's text, ask.
11. Write texts in `Src/Merge.rc` in short, plain English.

### Copyright

The details are in [Original work, names and licences](Docs/ORIGINAL-WORK.md). In short:

12. Submit only work you made yourself, or work whose licence allows it here.
13. Learn from what other programs do, but do not copy how they did it: no code, icons, pictures, colours or wording. Do not trace or recolour them either.
14. Each new icon, picture or theme gets a row in [ATTRIBUTION.md](ATTRIBUTION.md) in the same pull request.
15. Each new library or bundled program gets a row in [NOTICE.md](NOTICE.md). Its licence must be compatible with the GPL v2, and its licence text must be shipped with it.
16. A WinMerge source file that you change for the first time gets this notice in its first line, with the date of the change:
    `/* Modified for Eazy Compare on YYYY-MM-DD. Based on WinMerge (https://winmerge.org/). */`
17. Never remove an existing copyright notice.

### Privacy

18. No passwords, keys, private addresses, company data or real customer files, including in tests and screenshots.

`Testing/CheckRepoRules.ps1` checks rules 14, 15 and 16 and the links in the documents. GitHub runs it on every pull request, together with the build and all unit tests.

## Licence of your work

Your contribution is distributed under the [GPL v2](LICENSE.md), like the rest of Eazy Compare. You keep your copyright.
