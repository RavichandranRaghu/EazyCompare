# Translate Eazy Compare

The translations are [gettext](https://en.wikipedia.org/wiki/Gettext) PO files. [TranslationsStatus.md](TranslationsStatus.md) shows how complete each language is.

| Folder | Texts |
|---|---|
| `Translations/EazyCompare` | The program |
| `Translations/ShellExtension` | The right-click menu in File Explorer |

Most translations were made by the translators of WinMerge. Their names are at the top of each file. Please keep them, and add yours.

The texts that are new in Eazy Compare were translated with AI on 2026-12-25. They need a check by people who speak the language. If something sounds wrong, please correct it or [tell us](https://github.com/RavichandranRaghu/EazyCompare/issues/new/choose).

## Improve a language

1. Open the PO file of the language in [Poedit](https://poedit.net/) or a text editor that saves UTF-8.
2. In Poedit, choose **Update from POT file** and select `English.pot` from the same folder.
3. Translate the entries with an empty `msgstr`, and check those marked as fuzzy.
4. Open a [pull request](../CONTRIBUTING.md) with only that language.

## Add a language

1. Copy `English.pot` to `YourLanguage.po`, with the English name of the language.
2. Translate the first entry, `LANG_ENGLISH, SUBLANG_ENGLISH_US`, to the [Windows names](https://learn.microsoft.com/windows/win32/intl/language-identifier-constants-and-strings) of the language.
3. Translate the rest as above.

## Keep these as they are

- `%1`, `%s` and `%d` are replaced by a name or number.
- `\t`, `\n` and the shortcut after `\t`, such as `Ctrl+G`.
- `&` is before the letter that chooses the entry with the keyboard. Put it before a fitting letter of your word.

## Try it

Copy your PO file to the `Languages` folder beside `EazyCompare.exe` and start the program again. Choose the language in **Tools > Options > General**.

After a change to `Src/Merge.rc`, a build updates `English.pot` and all PO files.
