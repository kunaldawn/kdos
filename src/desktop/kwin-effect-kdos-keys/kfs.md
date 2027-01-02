## About

`kwin-effect-kdos-keys` is [the key card](../../../docs/kdos/04-programs/kwin.md#the-key-card): a
searchable list of every global shortcut, on Meta+F1 and Meta+/. It is a KWin effect in QML that asks
kglobalacceld for the shortcuts each time it opens, so it has no file to keep in step.

## Notes

- **To move a shortcut to another group, edit `groups.conf`.** `keycard-gen.c` compiles it into the
  `groups.js` the card reads. It is also installed as `/usr/share/kdos/keycard-groups.conf`, for
  `kdos help --keys`.
- **A chord that KDOS ships needs a rule above the `---` line.** The rules below it are fallbacks. The
  build stops when one of them places the card's own key, and the self-test when one places any other
  chord of ours.
- **Both keys depend on `/usr/share/kdos/xdg/kglobalshortcutsrc`.** KWin gives Meta+F1 to desktop 1 as
  well, and that file takes it away. Meta+/ comes from there too, because a `ShortcutHandler` registers
  one key only.
- **Name a KWin script that ships turned off in `scriptActions` of `keys.js`**, as Krohnkite is.
  kglobalacceld still reports the keys of an unloaded script.
- **`keynames.js` copies Qt 6's names of the keys.** Update it when a Qt release renames one.
