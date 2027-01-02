## About
Qt Virtual Keyboard is an on-screen keyboard. plasma-keyboard and the login screen's keyboard are built
on it.

## Flags
- `-DFEATURE_system_hunspell=ON` — predict words with the [hunspell](#port-hunspell) port; the archive
  has no copy of its own.

## Notes
The configure skips the whole module, without an error, when [qt6-qtdeclarative](#port-qt6-qtdeclarative)
or [qt6-qtsvg](#port-qt6-qtsvg) is missing.

Do not set `INPUT_vkb_hunspell`: the configure overwrites it.

A language with no dictionary in `/usr/share/hunspell` has no suggestions.
