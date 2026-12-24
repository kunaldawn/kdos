## About

m17n-lib is the GNU multilingualization library. KDOS carries it for its input method engine,
the part that turns keystrokes into text in a script the keyboard has no keys for.

[fcitx5-m17n](#port-fcitx5-m17n) hands each key to m17n-lib. m17n-lib runs the input method from
[m17n-db](#port-m17n-db) that the user picked and returns the text and the candidates. That is
how fcitx5 types Hindi, Tamil, Bengali and the other Indic scripts, and some sixty other
languages, on a base install.

The library also has text layout and drawing levels, which nothing here uses.

## Flags

- `--disable-static` — Builds no static archives, the `.a` form of a library that is copied into
  each program that links it.
- `--disable-rpath` — Puts no `RPATH`, a library search path written into a binary, on the
  libraries and the tools.
- `--enable-gui` — Builds `libm17n-gui`, whose `minput_*` calls fcitx5-m17n links through the
  `m17n-gui` pkg-config module. It is the input method interface with candidate lists, not a
  window: the windows are fcitx5's.
- `--without-x` — Builds no X11 drawing device and no X input method. The device module is still
  built and installed, with nothing in it; nothing loads it.
- `--without-gd` — Builds no libgd drawing device. Its module is built with nothing in it, like
  the X one, and `m17n-dump`, the image tool that draws through it, is removed.
- `--without-libotf` — Builds no OpenType layout through libotf, which is not a port; fcitx5
  draws its candidate text itself.
- `--with-fontconfig` — Looks up fonts for the GUI level through fontconfig.
- `ac_cv_lib_Xft_XftDrawCreate=no` — Answers configure's check for the Xft library in advance.
  That check runs whatever `--without-x` says. It is answered no, so the X device never links
  Xft when the build tree carries it.
- `ac_cv_prog_HAVE_ISPELL=no` — Answers configure's search for an `ispell` program in advance.
  When one is on the build path, configure compiles in the spelling helper m17n's `ispell` input
  method calls. No port installs `ispell`, so the answer is fixed at no whatever the build tree
  holds.

## Notes

Three of the library's checks have no switch: fribidi, libthai and libxml2 are linked whenever
they are found. Each is therefore in `depends`, and so are freetype2 and fontconfig for the GUI
level. libthai is Thai word segmentation for the Thai input methods.

The Japanese input method of m17n-db calls Anthy through a module, `libmimx-anthy`. The build
makes that module whenever `anthy-unicode` is installed, and no switch turns it off. `build.sh`
removes it, so the package is the same in a tree with Anthy as without, and m17n-lib does not
pull Anthy's dictionary onto the base: Japanese is typed with
[fcitx5-anthy](#port-fcitx5-anthy).

`build.sh` also removes `m17n-edit`, `m17n-view` and `m17n-dump`, which without X and libgd are
built as programs that only say so.
