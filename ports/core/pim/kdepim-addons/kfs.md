## About

kdepim-addons is the plugin set of the KDE PIM applications, KDE's programs for mail, contacts
and calendars. It adds:

- For KMail's message viewer: formatters for vCards, iCalendar invitations, Apple Wallet passes,
  travel itineraries, Markdown and highlighted source; header styles; "create event" and
  "create to-do" actions; a do-not-track header; and an ad blocker.
- For the composer: editor tools, send checks and grammar checking through LanguageTool and
  Grammalecte.
- Plugins for KOrganizer, KAddressBook, the Sieve editor, KMailTransport, KLDAP and the import
  wizard.

Its `pimeventsplugin` is how the Plasma Digital Clock shows calendar events from Akonadi, the
storage service of the PIM programs.

## Flags

- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — Builds no AI plugins. When the option is on, the
  configure step looks for ktextaddons' `KF6TextAutoGenerateText` and builds
  `pimautogeneratetext` and `kaichat-plugins`, which send mail text to network language-model
  services. KDOS builds the PIM stack without that client, as it does libksieve, kmail and
  pim-sieve-editor.
- `-D OPTION_ADD_MPCPROTOCOL=OFF` — Builds no Akonadi MCP server. When the option is on, the
  configure step looks for ktextaddons' `KF6TextAutoGenerateTextMcpProtocolWidgets` and builds
  `akonadi-mcp-server`. Through the Model Context Protocol, that server gives language-model agents
  tools to search, open and answer mail and to read and change calendar events.
  [ktextaddons](#port-ktextaddons) always installs the library, so the option alone decides. It
  stays off with the AI plugins above.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`: keeps Plasma activities support, which
  comes from [pimcommon](#port-pimcommon)'s activities library and
  [plasma-activities](#port-plasma-activities). Both are optional to upstream. Without them the
  KMailTransport and KLDAP activity plugins, which tie a transport or an LDAP server to a Plasma
  activity, are left out. pimcommon must be built with its activities library for the first one
  to exist.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6ImportWizard=ON` — Makes
  [akonadi-import-wizard](#port-akonadi-import-wizard) a requirement. Upstream looks for it as optional,
  and without it leaves out the importers for Evolution, Geary, Opera, The Bat!, Outlook Express
  and other mail programs.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6Itinerary=ON` — Makes [kitinerary](#port-kitinerary) a
  requirement. It is optional to upstream, and the travel-reservation formatter is built only
  with it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — Makes [corrosion](#port-corrosion) a
  requirement. Corrosion is the bridge that lets CMake build Rust code. Upstream finds it as
  recommended and builds the message viewer's ad blocker, a Rust crate, only when it is found.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Discount=ON` — Makes [discount](#port-discount), a Markdown to
  HTML library, a requirement. It is recommended to upstream. Without it the Markdown formatter
  falls back to Qt's simpler `QTextDocument` rendering.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package tool, has an English-only rule that would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings CMake prints for the project's own developers.

## Notes

The ad blocker is the `webengineviewer-adblock` crate under
`plugins/webengineurlinterceptor/adblock`. A crate is a Rust package, and this directory is a
Cargo workspace, a group of crates built together by cargo, Rust's build tool. Corrosion builds
it into a static library with [rust](#port-rust).

The build has no network, so the crates it needs come from the port's vendor bundle. `ports/fetch`
makes the bundle from the workspace's `Cargo.lock`, with `vendordir` set to that directory (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). `build.sh` unpacks the
bundle into the same directory. The place matters: Corrosion runs cargo with the workspace
directory as its working directory, and cargo finds the bundle's `.cargo/config.toml` by walking
up from there. Set anywhere else, every crate resolves as missing and the offline build fails.

`RUSTFLAGS` keeps the crate off a static C library, and `CARGO_NET_OFFLINE` stops cargo from
trying the network. The blocker is off by default and downloads its filter lists only once a user
turns it on.

[gpgmepp](#port-gpgmepp) is a requirement, for the GnuPG Web Key Service formatter and the key
handling of KAddressBook's vCard import and editor pages. Qt WebEngine is one too, for the message
viewer the plugins extend.

The module sits at the top of the PIM stack. It needs messagelib, mailcommon, kaddressbook,
incidenceeditor, calendarsupport, libksieve, ktextaddons and the rest built first, so it is one of
the last PIM ports a build reaches.

`BUILD_SCAM_SETTINGS_PLUGINS`, an unfinished settings page, stays at its default, off.
`KDEPIMADDONS_BUILD_EXAMPLES` stays unset, which leaves the external-script examples out.
