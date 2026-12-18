## About

KMail is KDE's email client. It runs on its own or as a page of [kontact](#port-kontact). Each
of its main jobs goes through another port:

- It reads and sends mail through the Akonadi accounts that
  [kdepim-runtime](#port-kdepim-runtime) serves (IMAP, POP3, Maildir, mbox, Exchange).
  [Akonadi](#port-akonadi) is the KDE PIM storage service.
- It shows messages with [messagelib](#port-messagelib)'s viewer on
  [qt6-qtwebengine](#port-qt6-qtwebengine).
- It signs and encrypts with OpenPGP and S/MIME through [libkleo](#port-libkleo) and
  [gpgmepp](#port-gpgmepp).
- It filters mail on the client and on the server (Sieve, through
  [libksieve](#port-libksieve)).
- It searches mail with [akonadi-search](#port-akonadi-search).

The port also builds:

- KMail's Akonadi agents: send later, archive, follow-up reminders, mail filtering, the unified
  mailbox and mail merge;
- the KTnef viewer for Outlook's `winmail.dat` attachments;
- `kmail-refresh-settings`, which resets KMail's configuration.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compiles none of the translation catalogues in `po/`. kpkg
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — makes [kdoctools](#port-kdoctools) a
  requirement. The KMail, KTnef and agent handbooks are built only when kdoctools is found. With
  it required, a missing kdoctools stops the configure instead of dropping them.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — requires the library behind
  reading a message aloud in the viewer and the composer, the `TextEditTextToSpeech` library of
  [ktextaddons](#port-ktextaddons). That library exists only when ktextaddons found
  [qt6-qtspeech](#port-qt6-qtspeech). Upstream looks for it as optional. With it required, a
  ktextaddons without speech stops the configure instead of dropping the action.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — works with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`. Together they keep the feature that ties
  identities, transports and folders to Plasma activities and offers them only in those
  activities. Upstream searches for [pimcommon](#port-pimcommon)'s `PimCommonActivities` library
  as optional, and for [plasma-activities](#port-plasma-activities) only once that library is found,
  so either one missing turns the feature off with only a CMake warning. Both are required here,
  and the configure stops when pimcommon is built without activities.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — tells CMake not to look for
  KUserFeedback, the library through which KMail would submit usage statistics. KUserFeedback is
  not a port, and refusing the search keeps a stray copy in the build root from turning telemetry
  on.
- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — builds no AI text-generation plugin. With the option on,
  which is upstream's default, KMail looks for ktextaddons' `TextAutoGenerateText` library and,
  when it finds one, offers to draft and rewrite text through a network language-model service.
- `-D USE_MOLD_LINKER=OFF` — links with the toolchain's own linker. Upstream's default switches
  to `mold` whenever one is installed, so without the flag the linker would depend on what is
  present in the build root.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextSpeechToText=ON` — requires the library behind dictation
  in the composer, the `TextSpeechToText` library of [ktextaddons](#port-ktextaddons). Upstream
  looks for it as optional and leaves dictation out without it. With it required, a ktextaddons
  without it stops the configure. Its engines send audio to a remote service, or download a local
  model, only when the user picks one and sets it up.

## Notes

Four ports are in `depends` for run time only; the build does not use them.

- KMail runs [kmail-account-wizard](#port-kmail-account-wizard) on its first start to set up an
  account.
- KMail runs [akonadi-import-wizard](#port-akonadi-import-wizard) on its first start when it
  finds another mail client's profile, Thunderbird's among them, and the user takes its offer to
  import it. KMail looks both wizards up on `PATH` and shows an error when one is missing.
- [kdepim-runtime](#port-kdepim-runtime) holds the resource every account is.
- [gnupg](#port-gnupg) is in `depends` because gpgme runs `gpg` and `gpgsm` for every signature
  and encryption.

The other programs KMail's menus open, `kaddressbook`, `kleopatra` and `pimdataexporter`, are not
named in `depends`. The `kde-gear-pim` and `kde-gear-utilities` metas install them, and a menu
entry whose program is missing says so when it is chosen.

[akonadi-search](#port-akonadi-search) is `REQUIRED` on every Unix unless
`FORCE_DISABLE_AKONADI_SEARCH` is set, which this recipe leaves off.
[qtkeychain](#port-qtkeychain) and ktextaddons' `TextAddonsWidgets` are marked `TYPE REQUIRED` for
the feature summary, which stops the configure without them.

KMail's composer, viewer and folder plugins (the message-viewer and editor add-ons, the Kontact
summary plugins) come from [kdepim-addons](#port-kdepim-addons). This port does not name it; the
`kde-gear-pim` meta installs it.

The main desktop entry, `org.kde.kmail2.desktop`, claims `x-scheme-handler/mailto`, as
Thunderbird's does. The default for `mailto:` links is chosen in `mimeapps.list`, not by either
entry (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

The Wayland app id is `org.kde.kmail2`, which `main.cpp` sets as the desktop file name and which
`KAboutData` keeps. The entry carries no `StartupWMClass`, so the task manager matches the window
to it with no change. `kmail_view.desktop`, which opens a saved message, and
`org.kde.kmail-refresh-settings.desktop` are `NoDisplay=true`.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbooks in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
