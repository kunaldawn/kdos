## About
`kdos-sounds` is the KDOS sound theme, installed in `/usr/share/sounds/kdos/`. A sound theme is a
set of short audio files that the desktop plays when something happens. This one holds the
machine's own voices, such as the login chime, the notification blip and the error buzz.

Each file carries one of the freedesktop sound names that libcanberra, the library that plays
event sounds, looks up: `desktop-login`, `desktop-logout`, `message-new-instant`, `dialog-error`,
`dialog-warning`, `complete`, `device-added` and `device-removed`.

Every other name falls through `Inherits=ocean,freedesktop` to Plasma's Ocean theme and then to
the freedesktop one, so a KDE event that KDOS has no voice for still makes a sound.

Nothing here is recorded. `build.sh` runs `kdos-sfx render`, which synthesises each voice with the
same square and triangle tones that `kdos-sfx` plays at a console. It then encodes the voice to
Ogg Vorbis, a compressed audio format, through `oggenc` from [vorbis-tools](#port-vorbis-tools).
The command is described under
[kdos-sfx](../../../docs/kdos/04-programs/kdos-command.md#kdos-sfx).

The desktop uses the theme because the distribution's kdeglobals, KDE's shared settings file, sets
`[Sounds] Theme=kdos`. KNotifications, the KDE library that announces events, and the System
Sounds settings page both read that setting.

The port installs a second theme, `kdos-winter`, in `/usr/share/sounds/kdos-winter/`. It belongs to
the holiday set:

- `kdos-sfx render --voice winter` writes only `desktop-login`, `desktop-logout` and
  `message-new-instant`, in bells.
- `winter.theme` is installed as that theme's `index.theme`. It names
  `Inherits=kdos,ocean,freedesktop`, so every other name is the KDOS voice.
- The theme is listed on the System Sounds page.
- [`kdos season`](../../../docs/kdos/04-programs/kdos-command.md#kdos-season) selects it only over
  `kdos` or no theme.

## Notes
`index.theme` names `Example=desktop-login`, the sound the System Sounds page plays to preview the
theme. Without it the page asks for `theme-demo` first. This theme does not carry that sound, so
the inherited name answers with Ocean's demo, and the KDOS theme would preview as Ocean.

The voices are mono at 44.1 kHz, yet they live in the `stereo` directory. The directory is the
output profile a sound is written for. libcanberra plays a mono file through a stereo output, and
`stereo` is the profile it asks for first.

`render` encodes with a fixed Ogg serial number, an identifier stored inside every Ogg file. With
the number fixed, the same voices give the same files on every build. An encoder left to pick its
own serial writes a different file each time, and the package then never reproduces, meaning two
builds of it are never byte for byte the same.

`ocean-sound-theme` is in `depends`, the recipe's list of packages this port needs, because it is
what the inherited names resolve to. Ocean's configure step needs Qt's `qtpaths` tool through ECM,
KDE's set of extra CMake modules. That puts Ocean, and this port with it, in the build phase
43_toolkits. `kdos-sfx`, from [kdos-tools](#port-kdos-tools), is built a phase earlier.
