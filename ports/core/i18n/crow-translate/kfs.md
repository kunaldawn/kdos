## About
[Crow Translate]{.idx} translates the text you select, type or capture from the screen, and can read it
aloud. `crow` is also a command for a terminal. Setting it up is in
[Applications](../../../../docs/kdos/02-user-guide/applications.md).

## Notes
- **The espeak-ng inside the tarball is compiled in**, for Piper's voices: Crow calls a function that no
  espeak-ng release has. Its data is in `/usr/share/crow-translate`, apart from the
  [espeak-ng](#port-espeak-ng) port's.
- **Piper voices need a path set by hand**, `~/.local/share/piper/voices`, where
  `kdos speech voice get` puts them.
- **The shortcuts in the desktop entry call `qdbus`**, so [qt6-qttools](#port-qt6-qttools) is in
  `runtime =`.
- **The default engine must stay local.** Mozhi, which the settings also offer, passes the text to Google,
  DeepL and other online translators.
