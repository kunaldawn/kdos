## About

Tokodon is KDE's client for Mastodon and the other ActivityPub servers of the fediverse, the
network of social media servers that talk to each other. It shows home, local and federated
timelines, and you can post with media, polls and content warnings. It also handles
notifications, direct messages, and several accounts at once.

It is a Kirigami application. Account tokens go to the Secret Service, the desktop interface
through which programs store passwords, by way of [qtkeychain](#port-qtkeychain). The streaming
timelines arrive over WebSockets from [qt6-qtwebsockets](#port-qt6-qtwebsockets).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KUnifiedPush=ON` — Push notifications through
  [kunifiedpush](#port-kunifiedpush), with [openssl](#port-openssl) for the keys a push
  subscription needs. Upstream looks for it quietly as optional and builds without push when it
  is absent. With this switch it is required, so a missing one stops the configure.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebView=ON` — Logging in inside the application, through
  [qt6-qtwebview](#port-qt6-qtwebview), instead of only in the web browser. It is optional
  upstream.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure step checks the QML modules that the pages import, and stops when one is missing.
The modules are `org.kde.kitemmodels`, `org.kde.notification`, `org.kde.kquickcontrolsaddons`
(from [kdeclarative](#port-kdeclarative)), `org.kde.prison` and `org.kde.sonnet`.

Upstream prefers Qt Quick's Breeze style on Android and Sailfish. A desktop build does not look
for it, and draws with [qqc2-desktop-style](#port-qqc2-desktop-style).

Push messages need a UnifiedPush distributor running in the session.
