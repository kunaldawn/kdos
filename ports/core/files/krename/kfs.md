## About

KRename renames many files at once from a template: counters, find and replace, letter case, a photo's
date, a song's tags or a PDF's title. It previews the new names, and Dolphin's context menu opens the
selected files in it.

## Flags

- `-D PoDoFo_INCLUDE_DIRS=/usr/include/podofo` — KRename looks for `podofo.h` in the include path, and
  [podofo](#port-podofo) installs it one directory down.

## Notes

- **The recipe pins a commit of the master branch.** The last release, 5.0.2, needs KDE Frameworks 5.
  `version` carries the commit's date, and the program calls itself 5.0.60.
- **`--extension` and `--use-plugin` take no value.** What follows them is read as a file.
