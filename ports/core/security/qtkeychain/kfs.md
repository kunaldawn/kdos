## About

QtKeychain is a library for programs written with Qt, a toolkit for building graphical
applications. An application uses it to store a password and read it back without writing it into
its own configuration. The password goes to a password store instead.

In a Plasma 6 session the library uses the D-Bus interface of [kwallet](#port-kwallet) when that
answers, and falls back to the freedesktop.org Secret Service through
[libsecret](#port-libsecret). D-Bus is the message system desktop programs use to talk to each
other. In any other session it asks the Secret Service first.

Desktop clients for chat, mail, cloud storage and remote desktops link it.

## Flags

- `-D BUILD_WITH_QT5=OFF` — Builds `libqt6keychain` against Qt 6. This is upstream's default.
- `-D LIBSECRET_SUPPORT=ON` — Reaches the Secret Service through libsecret. Upstream turns this on
  by default, and with it on the configure step fails when libsecret is missing. The recipe names
  it so that the build never produces a library without that backend. Such a library knows only
  KWallet, the plain-text file and `libgnome-keyring`, an older GNOME library it opens at run time
  when one is installed, and which is not a port.
- `-D BUILD_TRANSLATIONS=OFF` — Builds none of the library's own translation catalogues. They hold
  only the text of its error messages.
- `-D BUILD_TEST_APPLICATION=OFF`, `-D BUILD_QTQUICK_DEMO=OFF` — Builds neither the command-line
  test program nor the Qt Quick demo. Both values are upstream's defaults.
