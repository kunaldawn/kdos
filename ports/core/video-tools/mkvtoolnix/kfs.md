## About
[MKVToolNix]{.idx} is a set of tools for Matroska (`.mkv`) and WebM files, two container formats
that hold video, audio and subtitle tracks in one file. It creates, splits, edits and inspects
such files. On the command line the tools are `mkvmerge`, `mkvextract`, `mkvinfo` and
`mkvpropedit`; `mkvtoolnix-gui` is the Qt 6 application that drives them. MKVToolNix reads and
writes Matroska through [libebml](#port-libebml) and [libmatroska](#port-libmatroska).

## Flags
- `ac_cv_path_INKSCAPE=` — Records Inkscape as not found. The Rakefile, the build's script,
  renders the Windows icon set whenever configure finds both Inkscape and ImageMagick, and
  Inkscape crashes in the chroot, the tree the build runs inside. The empty answer keeps that
  Windows-only step out whatever the tree holds
  ([An optional tool found in the tree](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-optional-tool-found-in-the-tree)).
- `--enable-gui` — Builds the Qt 6 GUI. This is upstream's default, and the recipe passes it by
  name.
- `--enable-dbus` — Builds the GUI with Qt's D-Bus module. Upstream's default is `auto`.
- `--disable-update-check` — Compiles out the GUI's daily download of the release list from the
  MKVToolNix home page.
- `--disable-precompiled-headers` — Builds without precompiled headers. Configure otherwise
  turns them on for any compiler at version 4.1.0 or later (`ac/precompiled_headers.m4`).
- `--without-gettext` — Builds the programs in English, with no message catalogues, the files
  that hold translations.
- `--with-flac` — Used with `--with-dvdread`. Together they give FLAC audio, and reading chapters
  from DVDs through [libdvdread](#port-libdvdread). Both are upstream's defaults, and the recipe
  passes them by name. Neither makes a missing library an error, and configure reports what it
  found.

## Notes
- **The build tool.** The build runs on `drake`, a parallel version of rake, which is Ruby's
  counterpart to make. The tarball carries `drake` under `rake.d/vendor`, so
  [ruby](#port-ruby) is all it needs. `V=1` prints each command in full, and `-j"$KDOS_JOBS"`
  gives it the tree's job count.
- **Manual pages** come from DocBook through `xsltproc`, with [docbook-xsl](#port-docbook-xsl).
  The translated pages need po4a, which is not a port, so they are not built.
- **The menu entry is replaced** to add `StartupWMClass`, which upstream's lacks. Qt builds the
  Wayland app_id, the name the window gives the desktop, from the organisation domain and the
  program: `org.bunkus.mkvtoolnix-gui`. The entry claims only the GUI's own settings type, so
  MKVToolNix is not offered as the program that opens a video: the Matroska and WebM types
  belong to the players.
