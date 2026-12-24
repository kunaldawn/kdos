## About

Kiten is the Japanese reference and study tool from KDE Education. Its main part is a dictionary
over EDICT and KANJIDIC, which you can search by English, reading or kanji. Two more programs
come with it: a kanji browser by grade and stroke count (`kitenkanjibrowser`) and a radical
selector (`kitenradselect`). The dictionaries ship in the package, so lookups work offline. The
search engine is a library, `libkiten`, which the three programs share.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS is English
  only, and the rule applied to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The package carries its data with it:

- about 12 MB of EDICT and 1 MB of KANJIDIC, both under the EDRDG licence (`LicenseRef-EDRDG`);
- the 17 MB stroke-order font `KanjiStrokeOrders.ttf` in `/usr/share/fonts/kanjistrokeorders`.

That font directory is on the path of fontconfig, the library programs use to find fonts, so the
font is visible to every program. Kiten's dictionary update fetches newer copies from
`http://ftp.edrdg.org` only when the user runs it.

`libkiten` installs its headers and a shared library; no other port links it.

The kanji browser and the radical selector have upstream entries (the `.desktop` files that
describe a program to the menu) with `NoDisplay=true`, which keeps them out of the menu. Kiten
opens them from its own menu. `KAboutData` gives each window the app_id of its entry's file name
(`org.kde.kiten`, `org.kde.kitenkanjibrowser`, `org.kde.kitenradselect`). The app_id is the name
by which a Wayland window identifies its program.
