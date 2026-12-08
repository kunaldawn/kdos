## About

MessageLib is the message half of KMail: the code that reads a mail message, shows it, lists
messages and writes a new one. It is packaged as seven libraries that other KDE PIM (personal
information management) programs share:

- `MimeTreeParser` takes a message apart into its MIME tree, the nested parts (text, attachments)
  a mail is made of. It decrypts and verifies signed and encrypted parts through GpgME.
- `MessageViewer` renders the message in a Qt WebEngine view with header themes, scam detection
  and plugins.
- `WebEngineViewer` is that view's base and the Safe Browsing lookup.
- `MessageComposer` builds, signs, encrypts and sends a new message.
- `MessageList` is the threaded message list.
- `MessageCore` holds the settings and helpers the others share.
- `TemplateParser` expands reply and forward templates.

In KDOS, [kmail](#port-kmail), [mailcommon](#port-mailcommon),
[kdepim-addons](#port-kdepim-addons) and Merkuro's mail view link it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Inotify=ON` — Makes inotify, the kernel's interface for watching
  files for changes, a requirement. Upstream looks for it as optional. The composer uses it to watch
  an attachment you opened in an external editor, so that it can take the edited file back when
  the editor saves; without it the composer cannot tell when editing is done. The `sys/inotify.h`
  header of musl, the C library KDOS uses, satisfies the check, with no separate library.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — Makes ktextaddons' text-to-speech
  library, from [ktextaddons](#port-ktextaddons), a requirement. The viewer uses it to read a
  message aloud. Upstream looks for it as optional and drops the feature without one.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

What some of the dependencies are for:

- The viewer requires Qt WebEngine Widgets from [qt6-qtwebengine](#port-qt6-qtwebengine).
- Signed and encrypted mail goes through [gpgmepp](#port-gpgmepp) and [qgpgme](#port-qgpgme),
  2.0 or newer, and [libkleo](#port-libkleo)'s key widgets. At run time the programs `gpg` and
  `gpgsm` from [gnupg](#port-gnupg) do the work.
- The viewer can verify DKIM, the signature a sending mail server puts on a message. It checks
  the signing key with [openssl](#port-openssl), which the configure step requires.

On Linux the configure step requires `KPim6AkonadiSearch` from
[akonadi-search](#port-akonadi-search) unless `FORCE_DISABLE_AKONADI_SEARCH` is set. This recipe
leaves that option off, because the message list's quick search reads the index through it.

Every KPim library the configure step finds must be at least PIM 6.8.3, the version of Gear
26.08.3: [akonadi](#port-akonadi), [akonadi-mime](#port-akonadi-mime),
[akonadi-contacts](#port-akonadi-contacts), [grantleetheme](#port-grantleetheme),
[libgravatar](#port-libgravatar), [kidentitymanagement](#port-kidentitymanagement),
[libkleo](#port-libkleo), [kmailtransport](#port-kmailtransport), [kmbox](#port-kmbox),
[pimcommon](#port-pimcommon), [kpimtextedit](#port-kpimtextedit) and
[libkdepim](#port-libkdepim). The PIM ports therefore move together.

The viewer can do three things that reach the network: load remote content in HTML mail, look
links up with Google Safe Browsing and verify DKIM signatures over DNS. All three
(`htmlLoadExternal`, `CheckPhishingUrl`, `EnabledDkim`) default to off, so nothing is fetched
until you turn them on in KMail's settings.
