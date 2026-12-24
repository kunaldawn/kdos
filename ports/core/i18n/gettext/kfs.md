## About

GNU gettext is the set of tools for translating programs into other languages. A translation
lives in a `.po` catalogue, a text file that pairs each string of the program with its
translation. The tools each do one part of the work:

- `xgettext` extracts the strings to translate from the source code.
- `msgmerge` and the other `msg*` programs maintain the `.po` catalogues.
- `msgfmt` compiles them.
- `autopoint` and `gettextize` add gettext's autotools machinery to a source tree.

It also installs [libtextstyle]{.idx}, the library that colours terminal output, which
[bison](#port-bison) depends on gettext for, and `libasprintf` and `libgettextpo`.

KDOS ships no translations (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
but a great many builds still run these tools: an `autoreconf` that calls `autopoint`, a meson
`i18n` module that runs `msgfmt` over a desktop entry or an AppStream file, an `intltool` or
`itstool` step. Many ports depend on it for that alone.

The C library side is different from a glibc distribution. A program looks up a translation at
run time by calling `gettext()`, a function that the header file `libintl.h` declares. musl, the
C library KDOS uses, carries its own `gettext()` and its own `libintl.h`. This package, built
`--disable-nls`, installs neither a `libintl.h` nor a `libintl` library. The
[libintl](#port-libintl) port builds the GNU runtime library alone from this same tarball for the
programs that need its symbols; see
[Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).

## Flags

- `--disable-nls` — Builds the programs without their own translations, and installs no
  `libintl`. The libintl port provides that library.
- `--disable-java` — Builds none of gettext's Java sources, such as the `intl-java` runtime
  classes. [openjdk](#port-openjdk) is a port, but of a later phase.
- `--disable-csharp` — Builds none of the C# support, such as the `intl-csharp` runtime. Neither
  Mono nor .NET is a port.
- `--without-git` — Keeps configure from choosing the git format for `autopoint`'s infrastructure
  archive, the bundle of files `autopoint` copies into a source tree. Under `--with-xz` the choice
  is xz whatever this switch says.
- `--with-xz` — Stores the infrastructure archive that `autopoint` unpacks as `archive.dir.tar.xz`.
  Left to probe, configure picks the format from whichever of xz, git and bzip2 the build root
  holds, gzip when it holds none, and `autopoint` then needs that same program on every machine
  it runs on. The switch fixes the format on every build, and xz is in `depends` so `autopoint`
  can always unpack it (see
  [An optional tool found in the tree](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-optional-tool-found-in-the-tree)).
- `--without-emacs` — Installs no Emacs PO mode, the editing mode for `.po` files in the Emacs
  editor. Emacs is not a port.
- `--with-included-libxml` — Builds the copy of libxml2's parser that gettext carries into its
  own libraries, for the tools that read XML (ITS rules, Glade and AppData files). The system
  [libxml2](#port-libxml2) cannot be used: libxml2 depends on doxygen, doxygen on bison, and bison
  on gettext, so linking it here would be a dependency cycle: each of the four would need another
  one built first.
- `--with-libunistring-prefix=/usr` — Links the system [libunistring](#port-libunistring), which is
  in `depends`, instead of the parts of it gettext can compile in.
- `--with-libncurses-prefix=/usr` — Searches for ncurses in `/usr/include` and `/usr/lib`.
  libtextstyle reads the terminal's capabilities through it.
- `--without-selinux` — Builds without SELinux support. libselinux is not a port: SELinux is
  outside what KDOS builds (see
  [Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port)).
- `--without-libsmack` — Builds without Smack label support, for the same reason.

## Notes

`rm -f "$PKG/usr/share/gettext/javaversion.class"` removes a compiled Java class that
`--disable-java` still installs. The class is not built here. The release tarball carries it
already compiled, beside its `javaversion.java`, and libgettextlib hands it to a Java virtual
machine to learn the machine's version. KDOS compiles from source everything the host installs
and runs, so a prebuilt object that fits none of the exempt classes is deleted from the package
(see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).

[acl](#port-acl) and [attr](#port-attr) are in `depends`. configure turns on support for access
control lists and extended attributes when it finds their libraries. With both always present,
libgettextlib links `libacl` and `libattr`, and its file-copying code carries both. Without them in
`depends`, the result would follow whatever the build root held.
