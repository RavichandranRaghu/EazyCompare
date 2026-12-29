# Visual C Plugins

## DisplayXMLFiles

Display xml files nicely, by consistently inserting tabs and linebreaks.

 * No packing (no save).
 * Event: `FILE_PACK_UNPACK`
 * File filter: `.xml`

## IgnoreColumns, IgnoreFieldsComma, IgnoreFieldsTab

Ignore differences in some columns or some fields (files with separators).

Update the name of the dll to pass the list of columns/fields.

 * Event: `BUFFER_PREDIFF`
 * File filter: `*.txt` (IgnoreColumns, IgnoreFieldsTab), `*.csv` (IgnoreFieldsComma)

## IgnoreCommentsC

Ignore comments in C/C++/PHP/JS files.

 * No packing (no save).
 * Event: `FILE_PACK_UNPACK`
 * File filter: `.cpp`, `.cxx`, `.h`, `.hxx`, `.c`, `.php`, `.js`

## WatchBeginningOfLog, WatchEndOfLog

For long log files, user is often interested only in the first lines or in the
last lines.

 * *WatchBeginningOfLog* truncates the files to the first 1/10th.
 * *WatchEndOfLog* truncates the files to the first 1/10th.
 * Event: `FILE_PACK_UNPACK`
 * File filter: `*.log`
