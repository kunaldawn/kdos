## About

[Crispy Doom]{.idx} is a limit-removing Doom source port built on Chocolate Doom. A source port
is a program built from the game's published engine source so that the game runs on a current
system. This one keeps the original's look and behaviour, but it renders at higher resolution,
raises the engine's static limits so larger maps load, and adds quality-of-life features.

Like Chocolate Doom it plays Heretic, Hexen and Strife too. The port installs `crispy-doom`,
`crispy-heretic`, `crispy-hexen` and `crispy-strife`, a setup program for each, and
`crispy-server`.

An engine needs game data, and Doom keeps a complete game in one file called an IWAD.
[freedoom](#port-freedoom) is in `depends`, so the Freedoom IWADs in `/usr/share/games/doom` give
`crispy-doom` a game to play.

## Flags

- `-g0` — appended to `CFLAGS`, the compiler options: write no debug information into the
  programs. `configure.ac` sets `CFLAGS="-O2 -g <warnings> <your CFLAGS>"` for GCC, so the build's
  own flags come after its `-g`, and only a `-g0` among them cancels it (see the
  [rule on debug information](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `--enable-sdl2mixer` — with `--enable-sdl2net`: play music and sound effects through
  [sdl2-mixer](#port-sdl2-mixer), and run network games through [sdl2-net](#port-sdl2-net). Both
  are on by default, and the recipe states them explicitly.
- `--enable-doc` — with `--enable-bash-completion`: build the manual pages and the Bash
  completions, which upstream generates with Python. Each is on by default, but when `python3` is
  missing the configure turns it off quietly, with only a warning.
- `--enable-fonts` — with `--enable-icons`: regenerate two things from their PNG sources, with
  Python and [python3-pillow](#port-python3-pillow). The first is the fonts of the text-mode
  screens (the setup program, the ENDOOM screen, the network game's waiting screen). The second is
  the window icons compiled into each program. The same quiet fallback applies.
- `--with-libsamplerate` — with `--with-libpng` and `--with-fluidsynth`: resample sound effects
  with [libsamplerate](#port-libsamplerate), write screenshots as PNG, and play MIDI music through
  [fluidsynth](#port-fluidsynth). Each defaults to `check`, which builds without the library when
  it is missing. Named, a missing library fails the configure instead.
- `--with-zlib` — read maps whose nodes are stored compressed, in ZDBSP's compressed format, with
  [zlib](#port-zlib). Like the three above, it defaults to `check`, and naming it makes zlib
  required.
- `--enable-truecolor` — render in true colour instead of through Doom's 256-colour palette.
  Upstream marks this experimental and leaves it off by default.
- `--disable-werror` — do not add `-Werror`, the compiler option that turns every warning into an
  error. Upstream adds it only for `--enable-werror`, so this names the default.
- `appdatadir=/usr/share/metainfo` — given on the `make install` line. The release's makefiles
  have no variable of this name. They install the AppStream files, which describe the program to a
  software centre, through `metainfodir`, which is already `/usr/share/metainfo`. The assignment
  changes nothing.

## Notes

The source is GitHub's archive of the release tag. It carries `configure.ac` but no generated
`configure` script, so `build.sh` runs `autoreconf -fi` first to generate one.

Upstream installs a desktop entry, the file that puts a program in the application menu, for each
of the four games, the setup program and a Doom screensaver. `build.sh` removes the Heretic, Hexen
and Strife entries, because those games need data KDOS does not ship. Their programs stay, for a
player who has the data. `build.sh` then writes the Doom and setup entries itself, with
`StartupWMClass` set to each program's name. That name is the program's Wayland app id, the
identifier the desktop uses to match a window to its entry.
