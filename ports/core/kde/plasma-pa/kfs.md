## About

plasma-pa is Plasma's sound control. It is what you use to change the volume or pick a speaker or
microphone:

- the volume applet in the panel;
- the Sound page of System Settings;
- the volume and mute keys;
- the per-application and per-device sliders.

It speaks the protocol of PulseAudio, a sound server, through [libpulse](#port-libpulse) and
[pulseaudio-qt](#port-pulseaudio-qt). KDOS does not run PulseAudio itself. The program that
answers on KDOS is `pipewire-pulse` from [pipewire](#port-pipewire), which
[turnstile](../../../../docs/kdos/06-reference/glossary.md#turnstile) starts for each user (see
[Audio](../../../../docs/kdos/03-architecture/session.md#audio)).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_DOC=ON` — Builds the Sound page's handbook, its user manual, which requires
  [kdoctools](#port-kdoctools). This is upstream's default. The recipe names it so that the
  handbook cannot be dropped unnoticed.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_CanberraPulse=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_SoundThemeFreedesktop=ON`: turns the two pieces behind the click
  you hear when the volume changes into requirements of the configure, so the build stops if
  either is missing. The click goes through [libcanberra](#port-libcanberra)'s PulseAudio backend,
  `libcanberra-pulse.so` in `/usr/lib/libcanberra-<version>`, and plays the `audio-volume-change`
  sound of [sound-theme-freedesktop](#port-sound-theme-freedesktop). Upstream looks for both only
  to report them. Without either one the sliders work and make no sound.

## Notes

[kirigami](#port-kirigami), [kirigami-addons](#port-kirigami-addons),
[kitemmodels](#port-kitemmodels), [kdeclarative](#port-kdeclarative) and [ksvg](#port-ksvg) are
QML modules, interface components that are loaded when a program runs. The applet and the settings
page load them at run time.

The applet shows one stream per application. It does not start the sound server: with no
`pipewire-pulse` answering on the user's runtime directory, it shows no devices.
