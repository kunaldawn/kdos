## About

KAlarm shows a message, plays a sound, runs a command or sends a mail at a time you choose.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Auth=ON` — otherwise waking the machine for an alarm is dropped
  silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6GlobalAccel=ON`, and the IconThemes and TextEditTextToSpeech
  ones — the same for shortcuts, icon theme and speech.
- `-D WITH_X11=OFF` — it runs as a Wayland client.

## Notes

- Speech needs [ktextaddons](#port-ktextaddons) built with [qt6-qtspeech](#port-qt6-qtspeech).
- Both sound plugins are required, so keep vlc and mpv in `depends`.
- [kdepim-runtime](#port-kdepim-runtime) is needed only at run time.
