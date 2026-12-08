## About

`kwin-effect-kdos-keys` is the key card: a full-screen, searchable card of every global keyboard
shortcut the session holds. A global shortcut is one that works whichever window has the
keyboard. The card groups them into Windows, Desktops, Launch, KDOS, Accessibility and System.
Plasma itself has no overview of its shortcuts outside System Settings; the card is that
overview.

Using it:

- Meta+F1 and Meta+/ open it, and the same keys close it.
- Esc clears the search and then closes it.
- Tab, Down and Up walk from the search field through the rows. Each row is spoken to a screen
  reader as its action and keys, and a search announces how many shortcuts it leaves.

The card is a KWin effect written in QML, Qt's language for describing interfaces. KWin is
Plasma's window manager, and an effect is a plugin it loads to draw on the screen. This one is a
KWin/Effect package installed to `/usr/share/kwin/effects/kdos_keys/`.

Each time the card opens it asks kglobalacceld, the KDE service that holds the global shortcuts,
for every component and each component's shortcuts with their current keys. It asks over D-Bus,
the message bus that desktop programs use to talk to each other. A chord changed on System
Settings' Shortcuts page is therefore on the card the next time it opens, with no restart and no
file in between.

`groups.conf` decides which group a shortcut is listed under. It is a table of component and
action patterns read top to bottom. `keycard-gen.c` compiles it at build time into the
`groups.js` the card reads. When a shortcut is in the wrong group, edit the table, not the card.

## Flags

- `-D BUILD_TESTING=OFF` — Builds no tests. The tests are QML (`tests/tst_keys.qml.in`), run by
  `qmltestrunner` against the generated `groups.js`; `testing/plasmatest.sh` builds them in the
  development container, where Qt's test runner is.

## Notes

**The card's own keys.** The effect's own key is Meta+F1, which KWin also binds to "Switch to
Desktop 1" beside Ctrl+F1. The shipped `/usr/share/kdos/xdg/kglobalshortcutsrc` takes Meta+F1 off
desktop 1 and gives the card's action Meta+/ as its second key. The second key comes from that
file because a `ShortcutHandler` registers one key, and one action with two keys is one row on
the Shortcuts page. Without the shipped entry (a person's own file holding its own value),
Meta+F1 stays desktop 1's and the card has no key until one is bound.

**Every shipped chord has a chosen group.** The last rules of `groups.conf` are fallbacks, and the
build stops when the card's own shortcut is placed only by one of them. `testing/selftest.sh` runs
the same check, `kdos-keycard-gen --check`, over:

- the shipped `kglobalshortcutsrc`;
- every kglobalaccel desktop entry and every desktop entry with `X-KDE-Shortcuts` under `src/`
  and `fs/`;
- every KWin `ShortcutHandler` and `registerShortcut()` under `src/`.

A chord KDOS ships therefore always has a group chosen for it. The table is also installed as
`/usr/share/kdos/keycard-groups.conf`, so `kdos help --keys` can group the chords it prints the
way the card does.

**Scripts that are turned off.** kglobalacceld goes on reporting a KWin script's keys after the
script is unloaded. A script KDOS ships turned off, Krohnkite, would therefore put keys on the
card that do nothing. `keys.js` names each such script with the prefix of its actions. As the
card opens it asks KWin's `isScriptLoaded()` about each, and leaves out the rows of one that is
off. The Krohnkite rows appear after `kdos tiling on`.

**Key names.** Key names are Qt's own: `keynames.js` holds the text
`QKeySequence::toString(PortableText)` gives each named key of Qt 6, so a chord reads on the card
as it reads on the Shortcuts page. A Qt release that renames a key needs the table updated to
match. kglobalacceld sends only the first key of a multi-key sequence over D-Bus, so a sequence
such as Meta+K, Meta+L shows as Meta+K.

**Rendering.** A QML effect is loaded whatever the renderer, unlike a JavaScript one, so the card
also opens under software rendering, where the processor draws the screen instead of the graphics
card. The card is drawn with Kirigami and Plasma components in the colours of the current colour
scheme, and every row carries an accessible name of its action and keys.
