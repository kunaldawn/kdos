## About

[AbiWord]{.idx} is a word processor: a program for writing and laying out documents. It is built
on the GTK 3 toolkit and saves in its own `.abw` format. Plugins let it import and export Word,
OpenDocument, RTF, HTML, WordPerfect, EPUB, LaTeX and other formats.

Two other ports do part of its work. AbiWord reads Word documents through [wv](#port-wv), and
[goffice](#port-goffice) draws the charts embedded in a document.

## Flags

- `--enable-spell`, `--enable-print` — Turn on spell checking, which works through
  [enchant](#port-enchant), and printing. Printing is upstream's default. Spell checking is
  different: left to itself, configure turns it on only when it finds Enchant, so the flag makes
  it a requirement.
- `--enable-plugins` — Names every plugin to build. Because the list is explicit, a plugin whose
  library is missing fails configure instead of silently dropping a file format. Left out are
  `collab`, `google`, `wikipedia`, `urldict` and `gdict`, which only reach network services;
  `grammar`, `aiksaurus`, `mathview`, `ots`, `gda`, `psion` and `wmf`, whose libraries are not
  ports; `garble`, a tool that scrambles a document's text for sending in a bug report; and `rsvg`
  (see Notes).
- `--with-goffice` — Link the system [goffice](#port-goffice) instead of the copy of parts of it
  that AbiWord carries in `goffice-bits`.
- `--with-gio` — Use GIO, GLib's input and output library, for file access.
- `--without-gnomevfs` — Build without gnome-vfs. Configure considers gnome-vfs only for the GTK 2
  front end.
- `--without-redland`, `--without-evolution-data-server`, `--without-libical`,
  `--without-champlain` — Build without RDF semantic items. Redland stores a document's RDF
  metadata, and Evolution Data Server, libical and libchamplain give the contact, calendar-event
  and map views of it. Redland, Evolution Data Server and libchamplain are not ports;
  configure would pick up [libical](#port-libical) if it were left to probe.
- `--disable-introspection` — Generate no GObject introspection data, the description of a
  library's interface that lets other programming languages call it. It is upstream's default.

## Patches

- `enchant-2-pkgconfig.patch` — makes `configure.ac` ask pkg-config, the tool that tells a build where an installed library is, for `enchant-2 >= 2.0.0` instead of `enchant >= 1.2.0`. `enchant-2` is the module name Enchant 2 installs.
- `enchant.patch` — moves the spell checker to the Enchant 2 API. It calls `enchant_dict_free_string_list`, `enchant_dict_add` and `enchant_dict_is_added` in place of the Enchant 1 calls `enchant_dict_free_suggestions`, `enchant_dict_add_to_personal` and `enchant_dict_is_in_session`, which Enchant 2 does not have.
- `musl-1.2.3.patch` — writes `(char) 0` in place of `(char) NULL` in `xap_Dialog.cpp`. musl, the C library KDOS is built on, defines `NULL` as `nullptr` in C++, and `nullptr` cannot be cast to `char`.

`clipboard-targets.patch` fixes what a copy puts on the clipboard. It changes two things.

The first is a stray byte. The RTF and text buffers that `IE_Exp::copyToBuffer` fills end in a
NUL, a byte with the value zero. Upstream hands that byte to the clipboard as part of the data, so
a terminal pastes a U+0000 and warns about hidden control characters. The patch drops the NUL from
those two buffers. The ODT buffer is a zip whose last bytes are legitimately zero, so it is passed
whole.

The second is the list of formats on offer. Upstream offers every format AbiWord can read,
seventeen image types among them, whatever was copied, and Klipper then stores an empty image
entry for a text copy. The patched copy empties its internal copy first and offers the formats
that copy holds.

It is to be offered upstream as a merge request to
[World/AbiWord](https://gitlab.gnome.org/World/AbiWord).

## Notes

The source is a git archive of the release tag, so it has no generated `configure` script and the
build has to make one. `autogen-common.sh` writes the plugin lists that `configure.ac` includes,
and `autoreconf -fi` generates the rest.

The order matters: `enchant-2-pkgconfig.patch` has to be applied before `autoreconf`. Otherwise
the generated `configure` asks pkg-config for the Enchant 1 module, which Enchant 2 does not
install, and `--enable-spell` stops configure.

SVG needs no plugin. The GTK front end draws SVG through [librsvg](#port-librsvg) itself, and
configure leaves the `rsvg` plugin unconfigured with GTK, so naming it would build it with no
compiler flags.

`build.sh` replaces upstream's desktop entry, the file that puts a program in the application
menu, with one whose `MimeType` names AbiWord's own format only. The `MimeType` line is how a
program claims the file types it opens. LibreOffice is the word processor that claims the shared
office types (Word, OpenDocument, RTF, WordPerfect); a second claim would open them in whichever
entry sorted first.

Every interface translation is a `.strings` file that is installed whatever configure is told, so
`build.sh` deletes all but the English ones from the package.
