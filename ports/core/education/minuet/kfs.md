## About

Minuet is the ear trainer from KDE Education, a program for learning to recognise music by
listening. It gives exercises on intervals, chords, scales and rhythm, played on a piano keyboard
and staff, which the learner answers by ear. Sound is synthesised by
[fluidsynth](#port-fluidsynth) from a General MIDI soundfont the package carries. The singing
exercises listen through the microphone and detect the pitch with [aubio](#port-aubio).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS is English
  only, and the rule applied to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure asks pkg-config, the tool that tells a build where a library is installed, for
`fluidsynth >= 2.5.3`, which needs [pkgconf](#port-pkgconf).

On the desktop the configure also requires the QML modules Minuet loads. QML is Qt's language for
describing user interfaces. The modules are `org.kde.kirigami`, `org.kde.coreaddons`, the
kirigami-addons `formcard` and `onboarding` modules and `org.kde.desktop`, and the check is
`ecm_find_qmlmodule(... REQUIRED)`. For that reason
[qqc2-desktop-style](#port-qqc2-desktop-style) is a build dependency here, not only a run-time
one.

The soundfont is GeneralUser GS 1.47 by S. Christian Collins, about 31 MB, installed with the
FluidSynth plugin. Its licence is its author's own, named `LicenseRef-GeneralUser-GS` in the
recipe, and the tarball carries no copy of the text. The microphone exercises use Qt Multimedia's
capture and so need a capture device in the session. The sound and microphone back ends are
plugins Minuet loads from its own plugin directory.

`KAboutData` sets the desktop file name `org.kde.minuet`, the name of upstream's entry (the
`.desktop` file that puts the program in the menu). The Wayland app_id, the name by which the
window identifies its program, therefore matches it.
