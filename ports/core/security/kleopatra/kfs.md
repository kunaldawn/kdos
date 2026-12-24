## About

Kleopatra is KDE's certificate manager and graphical front end to [GnuPG](#port-gnupg), the
program that encrypts and signs data. You use it to manage the keys that this work depends on,
without typing GnuPG commands. It creates, imports, exports and certifies OpenPGP and S/MIME keys,
signs and encrypts files and folders, decrypts and verifies them, and works on the clipboard.

Kleopatra talks to GnuPG through [gpgmepp](#port-gpgmepp) and [qgpgme](#port-qgpgme), with most
of its key-handling widgets in [libkleo](#port-libkleo). The port also builds KWatchGnuPG, a viewer
for the logs of the GnuPG daemons (its background programs).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`. kpkg, the
  KDOS package manager, removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D USE_UNITY_CMAKE_SUPPORT=OFF` — compile each source file on its own. The alternative is
  CMake's "unity" batches, where several source files are compiled together as one, which upstream
  offers to speed up compilation. This is upstream's default.
- `-D USE_DBUS=ON` — build the parts that use D-Bus, the message bus that programs on one machine
  use to talk to each other. Those parts are communication between instances, so that a file
  opened from outside goes to the Kleopatra already running, and the presentation-related bits
  upstream lists.
  The option is on by default on Linux. The recipe names it so that it stays on.
- `-D DISABLE_KWATCHGNUPG=OFF` — build KWatchGnuPG. This is upstream's default.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — make [kdoctools](#port-kdoctools) a required
  package. Kleopatra's and KWatchGnuPG's handbooks are built only when kdoctools is found. With
  this flag a missing kdoctools stops the configure step instead of dropping the handbooks
  (see
  [a graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6IdentityManagementCore=ON` — with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6MailTransport=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6AkonadiMime=ON`: require
  [kidentitymanagement](#port-kidentitymanagement), [kmailtransport](#port-kmailtransport) and
  [akonadi-mime](#port-akonadi-mime). These are the three KDE PIM libraries behind the command
  "Publish at Mail Provider", which sends an OpenPGP key to the mail provider's Web Key Service
  from the user's mail identity. Upstream builds the command only when all three are found, and
  otherwise leaves it out without an error. The flags turn that omission into a failed
  configure.

## Notes

**The replaced desktop entries.** A desktop entry is the `.desktop` file that gives a program its
name, icon and command in the application menu. `build.sh` writes its own
`org.kde.kleopatra.desktop` and `org.kde.kwatchgnupg.desktop` over upstream's, which have no
`StartupWMClass`. That key tells the desktop which window belongs to which entry. KAboutData sets
each program's desktop file name from the `kde.org` domain, so the Wayland app ids are
`org.kde.kleopatra` and `org.kde.kwatchgnupg`, not the program names. The replacement entries name
those ids. They also add search keywords and the `Security` category.

**Opening an encrypted file.** A MIME type is the standard label for a kind of file, and the
desktop uses it to choose the program that opens a file. Upstream's main entry claims no MIME
type. Opening key and certificate files is left to upstream's `kleopatra_import.desktop`, which is
installed unchanged.

Upstream offers decrypt-and-verify only as a KIO service menu, an action in the file manager's
context menu: `kleopatra_decryptverifyfiles.desktop` under `/usr/share/kio/servicemenus`. A
service menu cannot be a default application, because the MIME lookup reads
`/usr/share/applications` alone, and would pass an encrypted file to KGpg. `build.sh`
therefore also writes `org.kde.kleopatra.decryptverify.desktop`. This is a hidden application
entry that runs `kleopatra --decrypt-verify -- %F` for `application/pgp-encrypted` and
`application/pgp-signature`, and KDOS's default-applications list names it for both. It carries no
`StartupWMClass`, so the panel keeps tying Kleopatra's window to the main entry.

**What "Publish at Mail Provider" needs at run time.** The command queues the request through
Akonadi's outbox, on the mail identity and transport that KMail sets up. Akonadi is KDE's storage
service for mail and other personal data. The key is therefore sent only once a KMail account
exists and the Akonadi server runs. Without them, Kleopatra's other ways of sending a key are
unaffected: a keyserver upload and an exported file.
