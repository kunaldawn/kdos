## About

QtKeychain is a Qt library through which an application stores and reads a password without
writing it into its own configuration. In a Plasma 6 session it uses the D-Bus interface of
[kwallet](#port-kwallet) when that answers and falls back to the freedesktop.org Secret Service
through [libsecret](#port-libsecret); in any other session it asks the Secret Service first. Desktop clients for chat, mail, cloud storage and remote desktops link it.

## Flags

- `-D BUILD_WITH_QT5=OFF` — Build `libqt6keychain` against Qt 6; upstream's default.
- `-D LIBSECRET_SUPPORT=ON` — Reach the Secret Service through libsecret. On by default upstream;
  named so the configure fails, instead of building a library that knows only KWallet and the
  file, when libsecret is missing.
- `-D BUILD_TRANSLATIONS=OFF` — Build none of the library's own translation catalogues, which are
  only the text of its error messages.
- `-D BUILD_TEST_APPLICATION=OFF`, `-D BUILD_QTQUICK_DEMO=OFF` — Build neither the command-line
  test program nor the Qt Quick demo; both are upstream's defaults.
