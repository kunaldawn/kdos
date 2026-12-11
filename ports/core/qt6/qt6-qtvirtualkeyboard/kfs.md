## About
Qt Virtual Keyboard for Qt 6 is an on-screen keyboard: a keyboard drawn on the display that you
type on by touch or with the pointer. Qt applications load it as an input method plugin
(`QT_IM_MODULE=qtvirtualkeyboard`). An input method is the component that turns what you press
into the text an application receives. The module also has Qt Quick types for placing the
keyboard inside a QML scene.

It has layouts for some forty languages, word prediction through Hunspell, a spell-checking
library, and the Japanese, Chinese and Korean input methods.

In KDOS, plasma-keyboard, the SDDM greeter's `--inputmethod` and plasma-setup are built on it.

## Flags
- `-DFEATURE_system_hunspell=ON` — with `-DFEATURE_hunspell=ON`: do word prediction through the
  [hunspell](#port-hunspell) library the tree builds. The release archive's `3rdparty/hunspell`
  holds only CMake files, not Hunspell's sources, so the system library is the only one there is.
  Both switches are named so that a missing library stops the configure, the step where CMake
  decides what to build, instead of leaving prediction out.
- `-DFEATURE_vkb_sound_effects=ON` — play key-press sounds, through Qt Multimedia. Upstream turns
  them on only when it finds [qt6-qtmultimedia](#port-qt6-qtmultimedia), so the switch is named
  and the port is in `depends`.
- `-DFEATURE_vkb_desktop=ON` — with `-DFEATURE_vkb_layouts=ON`: build the desktop integration and
  the built-in layouts. The desktop integration shows the keyboard in its own window over any
  focused Qt text field. Both switches are upstream's defaults, named.

## Notes
The recipe does not pass the `INPUT_vkb_hunspell` choice. `cmake/QtVirtualKeyboardSetup.cmake`
overwrites it in CMake's cache with an empty value on every configure, so it selects nothing.

Prediction reads its dictionaries from `/usr/share/hunspell`.
[hunspell-en](#port-hunspell-en) fills that directory for English, and is in `depends` because
the keyboard needs it when it runs. A layout whose language has no dictionary there types without
suggestions.

The keyboard layouts are input data, not interface translations, so every language upstream
autodetects is built. The package-wide English-only rule (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
does not touch them.

The configure looks for Qt Quick and Qt SVG quietly, and skips the whole module if either is
missing. That is why [qt6-qtdeclarative](#port-qt6-qtdeclarative) and
[qt6-qtsvg](#port-qt6-qtsvg) are in `depends`.

Like every Qt 6 module but `qt6-qtbase`, this port passes no install paths of its own (see
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
