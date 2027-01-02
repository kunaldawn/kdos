## About

[Crispy Doom]{.idx} is Chocolate Doom with a higher resolution, no engine limits on map size and
some conveniences. It plays Heretic, Hexen and Strife too. [freedoom](#port-freedoom) gives it a
free game to play.

## Flags

- `-g0` — cancels the `-g` that `configure.ac` adds.
- `--enable-doc`, `--enable-bash-completion` — build the manual pages and completions with Python;
  on by default, but dropped with only a warning when `python3` is missing.
- `--enable-fonts`, `--enable-icons` — the same for the setup program's fonts and the window icons,
  which need [python3-pillow](#port-python3-pillow).
- `--with-libsamplerate`, `--with-libpng`, `--with-fluidsynth`, `--with-zlib` — stop when the
  library is missing, instead of building without it.
- `--enable-truecolor` — render in true colour instead of Doom's 256 colours; upstream calls it
  experimental.

## Notes

- The source is GitHub's archive of the tag and has no `configure`, so `autoreconf -fi` comes first.
- `build.sh` removes the Heretic, Hexen and Strife desktop entries, because their data is not free.
  The programs stay, for a player who has the data.
- It writes the Doom and setup entries itself: `StartupWMClass` must be the program's name, which is
  the window's app id.
