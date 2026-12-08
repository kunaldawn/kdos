## About

KeePassXC is a password manager: it keeps your passwords in one encrypted file, a KeePass
(`.kdbx`) database, that you unlock when you need them. Besides passwords it can:

- keep one-time-password (TOTP) secrets;
- hold SSH keys for a running SSH agent;
- fill logins into a browser through the keepassxc-browser extension;
- serve its database as the desktop's [Secret Service]{.idx}, the D-Bus API through which other
  programs store their own passwords.

It is a Qt 6 program. It also ships `keepassxc-cli` and `keepassxc-proxy`, the browser
extension's native-messaging helper.

## Flags

- `-D KEEPASSXC_BUILD_TYPE=Release` — Sets the build type KeePassXC shows in its version string
  and about box (`Release`, `PreRelease` or `Snapshot`, which appends `-snapshot` to the
  version). The release tarball's `.version` file already makes it `Release`; the switch says the
  same.
- `-D WITH_TESTS=OFF` — Builds no unit tests, which upstream builds by default.
  `-D WITH_GUI_TESTS=OFF` leaves out the GUI tests as well.
- `-D KPXC_FEATURE_DOCS=ON` — Builds the user guide, the getting-started guide, the
  keyboard-shortcut page and the manual pages with [asciidoctor](#port-asciidoctor), which is why
  it is in `depends`.
- `-D KPXC_FEATURE_UPDATES=OFF` — Leaves out the check for new KeePassXC releases at start-up.
  Upstream's own description of the switch says to disable it for managed distributions, where
  the package manager brings updates. CMake also turns it off whenever `KPXC_FEATURE_NETWORK` is
  off.
- `-D KPXC_FEATURE_NETWORK=OFF` — Leaves out all of KeePassXC's own network code: the downloader
  of website icons (favicons) for entries, the download of Have I Been Pwned breach data for the
  database report, and the update checker's code. On by default upstream. Everything KeePassXC
  does is then local; browser integration is a local socket to `keepassxc-proxy`.
- `-D KPXC_FEATURE_FDOSECRETS=ON` — Implements the freedesktop.org Secret Service on the session
  bus, the D-Bus message bus of your login session. Upstream's default, named so it does not drop
  out. The integration still has to be turned on in KeePassXC's own settings. The bus name also
  belongs to one program at a time, and in a Plasma session `ksecretd`, from
  [kwallet](#port-kwallet), already serves it (see
  [A login that typed no password leaves the wallet locked](../../../../docs/kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)).
- `-D KPXC_FEATURE_BROWSER=ON` — Builds browser integration through keepassxc-browser and
  `keepassxc-proxy`, with passkey (WebAuthn) support. Upstream's default.
- `-D KPXC_FEATURE_SSHAGENT=ON` — Lets KeePassXC add keys stored in a database to a running SSH
  agent while the database is open. Upstream's default.
- `-D WITH_X11=ON` — Builds the X11 helpers and Auto-Type's X11 back end, linking libX11, libXi
  and libXtst. Auto-Type types a username and password into another window, and it is always
  built. Under Wayland it types through the RemoteDesktop portal, which `xdg-desktop-portal-kde`
  serves and which asks before KeePassXC may send keys, and it reads the keyboard layout with
  [libxkbcommon](#port-libxkbcommon). The X11 back end serves a KeePassXC started on Xwayland,
  with `QT_QPA_PLATFORM=xcb`, and types only into X11 windows. KeeShare and YubiKey
  challenge-response unlocking (over USB with [libusb](#port-libusb) and smart-card readers with
  [pcsc-lite](#port-pcsc-lite)) are always built too.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Readline=ON` — Makes readline a requirement. `keepassxc-cli`
  links [readline](#port-readline) for its interactive shell only when configure finds it. With
  it required, a missing readline stops the configure instead of building a CLI with no line
  editing (see
  [a graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

## Patches

- `app-id.patch` — In `share/linux/org.keepassxc.KeePassXC.desktop.in`, the template of the installed desktop entry, changes `StartupWMClass=keepassxc` to `StartupWMClass=org.keepassxc.KeePassXC`. KeePassXC sets its desktop file name to `org.keepassxc.KeePassXC.desktop`, which Qt's Wayland plugin turns into the app id `org.keepassxc.KeePassXC`. With the patch the entry's file name and its `StartupWMClass` both name that id, so the panel matches the window to the entry (see [`kdos appid`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-appid)).

## Notes

`build.sh` deletes every translation catalogue under `/usr/share/keepassxc/translations` except the
English ones. kpkg's
[size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
removes the same catalogues from every package it makes, so the line does not change what ships.

It also writes `/usr/lib/mozilla/native-messaging-hosts/org.keepassxc.keepassxc_browser.json`.
This is the system-wide native-messaging manifest Firefox reads: the file that tells the browser
which program an extension may talk to. It names `/usr/bin/keepassxc-proxy` and allows only the
keepassxc-browser extension. KeePassXC can write a per-user manifest from its own
browser-integration settings; the system one means Firefox finds the proxy without that step.

KeePassXC draws its own light or dark style, with its own palette, unless its setting
`GUI/ApplicationTheme` is `classic`. Its default, `auto`, replaces the palette KDE's platform
theme gives every Qt 6 program, so the window would show KeePassXC's grey in every accent. The
account skeleton, the set of files each new user account starts with, therefore ships
`~/.config/keepassxc/keepassxc.ini` with `ApplicationTheme=classic` (see
[Theming native applications](../../../../docs/kdos/02-user-guide/theming.md#theming-native-applications)).
KeePassXC reads that file at start and writes it back with every setting changed in its own
window.
