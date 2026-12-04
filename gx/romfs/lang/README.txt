Chromium NX - editing the interface translation
================================================

These files are the translations the program uses. Each line is

    English text=translation

Split at the first '='. Lines starting with '#' and empty lines are ignored.
A line you delete, or one with an empty translation, goes back to the
translation built into the program (or to English if there is none). An
English text that is not listed stays as it is.

Do not trim spaces around the text: some keys start or end with a space
(for example "needs " or "  ·  Full screen") and the space is part of the
key. Only '#' at the very start of a line is a comment; ';' is an ordinary
character in some keys.

zh_CN.txt is used for Simplified Chinese, zh_TW.txt for Traditional Chinese.
Only the file of the language selected in Settings is read.

The copies of these files inside the NRO (romfs) are the defaults. Edits made
here on the SD card take priority, so you never need to rebuild the NRO.
Restart the launcher after editing a file.
