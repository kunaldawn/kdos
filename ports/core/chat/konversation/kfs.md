## About

Konversation is KDE's client for IRC (Internet Relay Chat), a long-established protocol for chat
in channels. It shows several networks and channels in tabs. It supports TLS, SASL, DCC file
transfers and chats, nick completion, highlights and notifications, and Blowfish-encrypted
channels.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_DOC=ON` — Builds the handbook through [kdoctools](#port-kdoctools). This is upstream's
  default, stated explicitly.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt6=ON` — Makes [qca](#port-qca) a requirement of the build.
  The Blowfish channel encryption and the DH1080 key exchange are built on it. Upstream looks for
  it as optional and leaves encryption out without it.

## Notes

The desktop entry is KDOS's own, and `build.sh` writes it over upstream's. Its `StartupWMClass` is
`org.kde.konversation`. That is the desktop file name that KAboutData sets, and it is also the
window's Wayland app_id (the name a window reports to the compositor). Because the two agree, the
task manager can match the window to its entry.

The entry claims the `irc:` and `ircs:` link schemes and adds `SingleMainWindow=true`.
