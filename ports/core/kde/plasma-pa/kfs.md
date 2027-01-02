## About

plasma-pa is Plasma's volume applet, Sound page and volume keys. It talks to
[pipewire](#port-pipewire) through the PulseAudio protocol.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_CanberraPulse=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_SoundThemeFreedesktop=ON` — stop when either is missing; the volume
  keys then make no sound.
