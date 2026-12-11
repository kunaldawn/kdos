## About

Kate is KDE's advanced text editor, for writing code and other plain text. It has tabs and split
views, sessions and projects, and search and replace across folders. It also has a terminal panel
through [konsole](#port-konsole)'s part, Git integration, a SQL client, a GPG plugin and a
language server client, which talks to the separate programs that supply completion and error
checking for a language. Its editing component is [ktexteditor](#port-ktexteditor)'s.

## Flags

- `-D_DEFAULT_SOURCE` in `CFLAGS` — Lets the bundled `3rdparty/libreadtags`, compiled with
  `-std=c99`, see `strdup`. musl declares it under `-std=c99` only when a feature macro asks, and
  the implicit declaration is an error.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D USE_DBUS=ON` — Builds the D-Bus interface through which `kate` opens a file in the
  instance already running. D-Bus is the message system desktop programs use to talk to each
  other. This is upstream's default on Linux; the recipe names it.
- `-D BUILD_kwrite=OFF` — Leaves out KWrite, which is built from the same tree. KWrite is Kate's
  editing component in a simpler window, so building Kate alone gives the same editor.
- `-D BUILD_compiler-explorer=OFF` — Leaves out the Compiler Explorer plugin, which sends the
  open file to the compiler-explorer web service and shows the assembly that comes back.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Tells CMake not to look for
  KUserFeedback, through which Kate would offer to submit usage statistics. It is not a port.
  Refusing it means a stray copy in the build root cannot be picked up.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Keychain=ON` — Requires [qtkeychain](#port-qtkeychain), in
  which the SQL plugin keeps database passwords. Upstream leaves the plugin out without it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON` — Requires [gpgmepp](#port-gpgmepp) for the GPG
  plugin, which signs and encrypts the open document. Upstream leaves the plugin out with a warning
  without it.

## Notes

The `find` command at the end of `build.sh` removes every directory under `/usr/share/man` that
is not a `man<section>` one. Those other directories are where `kdoctools_install()` puts the
translated manual pages. The translated handbooks need no such step, because kpkg's language rule
removes them.
