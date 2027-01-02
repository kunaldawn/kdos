## About

`kdos-sounds` is the KDOS sound theme: the login chime, the notification and the error sound.
`build.sh` makes each one with
[`kdos-sfx render`](../../../docs/kdos/04-programs/kdos-command.md#kdos-sfx); nothing is recorded.
Names it does not have come from Plasma's Ocean theme, then from the freedesktop one.

A second theme, `kdos-winter`, has three sounds in bells and takes the rest from `kdos`.
[`kdos season`](../../../docs/kdos/04-programs/kdos-command.md#kdos-season) selects it.

## Notes

- **Keep `Example=desktop-login` in `index.theme`.** Without it the System Sounds page plays Ocean's
  demo as the preview of this theme.
- **The files are mono and lie in `stereo/`.** That is the name of the output profile, which
  libcanberra asks for first.
- **The Ogg serial number is fixed** in `render`. A random one would make each build differ.
- **`ocean-sound-theme` is in `depends`** because the theme inherits from it. Ocean needs Qt to
  configure, which puts this port in `43_toolkits`.
