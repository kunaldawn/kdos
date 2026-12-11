## About

Sieve Editor writes and manages Sieve scripts. These are mail filters that run on an IMAP server,
the machine that stores your mail, rather than in the mail program. The editor connects to servers
over ManageSieve, the protocol for managing those scripts. It lists, activates, imports and exports
a server's scripts, and edits them either as text, with completion and syntax checking, or through
a graphical rule editor. All of this comes from [libksieve](#port-libksieve)'s `KSieveUi`.

[kmail](#port-kmail) embeds the same editor for its own IMAP accounts. This program is the
standalone one, with its own list of servers whose passwords it keeps through
[qtkeychain](#port-qtkeychain).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compiles none of the translation catalogues in `po/`. kpkg
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — makes [kdoctools](#port-kdoctools) a
  requirement. Upstream builds the handbook only when kdoctools is found. With the flag, a
  missing kdoctools stops the configure step instead of dropping the handbook.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — tells the configure step not to look for
  KUserFeedback, the library through which the editor would submit usage statistics. It is not a
  port, and refusing the search keeps a stray copy in the build root from turning telemetry on.
- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — leaves out the AI text-generation plugin. With the
  option on, which is upstream's default, the editor looks for ktextaddons'
  `TextAutoGenerateText` library and, when it finds one, offers to write scripts through a
  network language-model service.
- `-D USE_MOLD_LINKER=OFF` — links with the toolchain's own linker. Upstream's default switches to
  `mold` whenever one is installed, so the linker would depend on what happens to be present in
  the build root.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextSpeechToText=ON` — makes `KF6TextSpeechToText` from
  [ktextaddons](#port-ktextaddons) a requirement. It gives the script editor speech-to-text
  dictation. Upstream looks for it as optional and leaves dictation out without it. With the flag,
  a ktextaddons without the library stops the configure step. Its engines send audio to a remote
  service, or download a local model, only when the user picks one and sets it up.

## Patches

`autogen-include.patch` is what lets the editor build with that option off. Every use of the
text-generation library is under `HAVE_TEXT_AUTOGENERATE_TEXT`, a macro the configure step sets
only when it has found the library. But `sieveeditormainwidget.cpp` includes the manager's header
and `sieveeditortoolinternalinterface.h`, which includes another of the library's headers,
unconditionally. The library's include directory reaches the compile only through the
`KF6::TextAutoGenerateText` target, and that target is linked only when the option finds the
library. The patch puts both includes under the same condition. A release whose includes are
already guarded needs no patch.

## Notes

[libksieve](#port-libksieve) is built with the same option off, and it has to be. Its installed
header `config-libksieveui.h` defines `HAVE_TEXT_AUTOGENERATE_TEXT` too, with no include guard. A
libksieve built with the option on would therefore set the macro to 1 inside the editor's sources
wherever its headers are included after the editor's own configuration header. The build then
reaches the text-generation headers it has no path to and stops.

`USE_DBUS` defaults to on for Linux. With it on, starting the editor a second time hands over to
the copy already running, through D-Bus with [kdbusaddons](#port-kdbusaddons). With it off, the
build would need `KDSingleApplication` instead. The default stands, so the recipe does not name
it.

[qtkeychain](#port-qtkeychain) and ktextaddons' `TextAddonsWidgets` are marked `TYPE REQUIRED`,
and the feature summary stops the configure step without them.

The program sets `org.kde.sieveeditor` as its desktop file name. That is the name of the desktop
entry upstream installs, which carries no `StartupWMClass`, so the task manager matches the window
to the entry with no change.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
