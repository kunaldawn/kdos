## About
libintl is the run-time half of GNU gettext, a system programs use to show their messages in the
user's language. A program calls the library (`gettext`, `ngettext`, `dgettext` and the rest) to
look up the translation of a message in the message catalogues installed for the current locale,
which is the language and region the user has chosen. This port builds that library alone, from
the same gettext tarball and version as the [gettext](#port-gettext) port.

KDOS needs it for programs built against musl, the C library the system uses. musl's libc has
`gettext()` and its relatives. It does not have the `libintl_gettext`, `libintl_ngettext` and
other `libintl_`-prefixed names that GNU's `libintl.h` maps them to; only GNU's libintl defines
those. The gettext port is built `--disable-nls` and installs no libintl, so two kinds of program
link against this one:

- a program whose objects call those names, such as [newsboat](#port-newsboat);
- a program whose build links libintl whenever it finds one, as
  [gdk-pixbuf](#port-gdk-pixbuf)'s and [fcitx5](#port-fcitx5)'s do.

How to diagnose the problem, and how to choose between a build switch and this library, is in
[Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).

## Flags
- `--enable-nls` — Turns national language support (NLS, the translation of messages) on, where
  the rest of the tree passes `--disable-nls` as a policy. gettext's configure chooses how
  libintl is provided only when NLS is on, so `--with-included-libintl` takes effect only with
  this switch.
- `--with-included-libintl` — Builds the GNU libintl in the tarball's `intl/` directory, whatever
  configure's probes would find in the C library or an installed libintl. This is the library the
  port installs.
- `--disable-rpath` — Records no run-time library search path in what is built. The library
  lives in `/usr/lib`, which the dynamic linker searches anyway.
- `--disable-java` — Builds none of gettext-runtime's Java sources, the `libintl.jar` classes.
- `--disable-csharp` — Builds no C# support, the `GNU.Gettext.dll` assembly.
- `--without-emacs` — Changes nothing in this build. gettext-runtime's configure has no such
  option: it belongs to gettext-tools, where it leaves out the Emacs PO mode. gettext-runtime's
  configure has subdirectories to configure and so checks no option names, which is why it
  accepts the switch silently.

## Notes
configure runs at the level of `gettext-runtime`, and it configures `intl/` as a subdirectory
with the same options. `make -C intl` then builds and installs only the library. Everything
else in gettext-runtime (`gettext`, `ngettext`, `envsubst` and libasprintf) belongs to the
gettext port. Installing it here as well would put two packages on the same paths.

`intl`'s install writes GNU's `libintl.h` too, and `build.sh` deletes it from `$PKG`, the
directory the package is assembled in. `/usr/include/libintl.h` is [musl](#port-musl)'s, and
kpkg refuses a package that would overwrite a path another package owns
([Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).
A program compiled against musl's header calls the plain names. The library exports those as
well as the `libintl_` ones.
