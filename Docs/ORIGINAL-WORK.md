# Original work, names and licences

These rules keep Eazy Compare free of other people's work that we may not use. They apply to code, texts, pictures, the website and test files, and to people and AI tools alike.

This is our working policy, not legal advice.

## 1. Learning from other programs

Many programs compare files, and good ideas are shared by all of them. What a program *does* is free to learn from. How somebody *wrote, drew or worded* it is not.

| You may | You may not |
|---|---|
| Read public help pages, standards and articles | Copy code, or open up a program to see how it works inside |
| Describe in your own words what a feature does, then build it | Copy menu texts, messages, help texts or lists of settings |
| Arrange a window in a way that people already know | Copy icons, cursors, logos, colours, fonts, themes or sounds |
| Use common signs such as `=` and `≠`, and common words such as Copy, Next and Folder | Trace, redraw, recolour or measure something from a picture of another program |

- Keep pictures of other programs out of this repository, issues, pull requests and the website.
- If you used another compare program under a licence agreement, follow that agreement.
- WinMerge is different: Eazy Compare is based on it and may use its code under the GPL. Keep its notices.
- Code from another project needs a licence from section 4 and a row in [NOTICE.md](../NOTICE.md). Keep its copyright notice.

## 2. Pictures, themes, fonts and sounds

1. Each one is either your own work, or comes from its original source under a licence from section 4.
2. It gets a row in [ATTRIBUTION.md](../ATTRIBUTION.md) in the same change: path, what it is, author, source and licence.
3. Draw icons in `Artwork/icons.js`, so that everybody can see how they were made.
4. Do not add fonts of Windows or other products to the repository. The program may use fonts that are already on the computer.
5. "Free for personal use", stock pictures and files with an unknown source are not allowed.
6. Our own pictures show only Eazy Compare, with sample files made for them. No customer files, names or private folders.

## 3. Names and words

1. Name a feature by what it does, in plain words: "Difference list", "Release summary".
2. Do not use another company's product or feature name for something of ours, also not in a changed spelling.
3. Before adding a new name that is more than a plain description, search the web and a trademark register such as [WIPO](https://branddb.wipo.int/), and write the result in the pull request. If it stays unclear, choose another name.
4. File formats and other programs may be named when it is simply true: "opens `.WinMerge` project files".
5. Do not advertise with other products: no "like X", "free X" or their logos.
6. When a text changes, keep command numbers and saved settings as they are, so that nothing breaks for users.

## 4. Licences we accept

The whole of Eazy Compare is under the GPL v2, so not every open-source licence fits.

| Use | Licences |
|---|---|
| Code built into the program | GPL-2.0-or-later, LGPL-2.1-or-later, MIT, BSD-2-Clause, BSD-3-Clause, ISC, Zlib, BSL-1.0, 0BSD, Unlicense, CC0-1.0 |
| Pictures, themes and sounds | Our own work under GPL-2.0-or-later, or CC0-1.0, MIT, ISC |
| Separate programs that we ship | An open-source licence that allows it, with its licence text beside the program |

Anything else needs an issue first. A program under the GPL or LGPL that we ship also needs its source code in the release: add it to `Installer/EazyCompare/MakeSource.ps1`.

## 5. AI tools

AI tools can repeat work of others without saying so. Whoever sends the change answers for it: read it, be able to explain it, and do not ask a tool to copy or imitate another product.

## 6. If something is wrong

- Not sure where something comes from? Leave it out and make a new one.
- Found something that breaks these rules? Open an issue, or use the private form in [SECURITY.md](../SECURITY.md) if it is sensitive. Say what it is and where it comes from.
- Owners of a work who see a problem can do the same. We will look at it quickly, and remove or replace what should not be here.
