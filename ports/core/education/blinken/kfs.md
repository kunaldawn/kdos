## About

Blinken is KDE Education's memory game, modelled on the electronic game Simon. Four coloured
lights play a sequence with a tone each, and the player repeats it. The sequence grows one step
longer every round. It trains memory for children and adults, keeps a table of high scores and
has three levels.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

This is the Qt Widgets build, the one with a classic desktop interface. Upstream also has a
`QML_VERSION_FOR_DESKTOP` option, off by default, which builds a Kirigami interface instead and
is meant for Android. The recipe leaves the option at its default, which is also the version
upstream ships for the desktop. The handbook needs [kdoctools](#port-kdoctools), which the
widgets build requires.

The tones play through Qt Multimedia.

The game's lettering font, `steve.ttf`, goes to `/usr/share/blinken/fonts`. Only Blinken loads it
from there; fontconfig, the library other programs use to find fonts, does not see it.

`KAboutData` gives the window the app_id `org.kde.blinken`, the name of upstream's entry. The
app_id is the name a Wayland window announces, and the desktop uses it to match the window to its
menu entry.
