## About
Profanity is a chat client for the terminal. It speaks XMPP (also called Jabber), an open
standard for instant messaging. It is built on [libstrophe](#port-libstrophe) and ncurses, the
library that draws text interfaces in a terminal.

The port builds it with these features:

- OpenPGP encryption through [gpgme](#port-gpgme);
- OMEMO end-to-end encryption through [libomemo-c](#port-libomemo-c), with its QR code;
- spell checking through [enchant](#port-enchant);
- desktop notifications and Lua plugins.

It also adds a desktop entry that opens Profanity in a terminal as *Chat*.

## Flags
- `-Dplugins=enabled` — Build the plugin engine, which runs plugins written in Lua.
- `-Dlua-version=lua5.4` — Build the plugin engine against Lua 5.4, the [lua54](#port-lua54)
  port's `lua5.4` pkg-config package. Without it the build takes the first Lua package it finds
  in a list that upstream orders, so the result would depend on which Lua ports happen to be
  installed.
- `-Dnotifications=enabled` — Desktop notifications, which the client sends over the session
  D-Bus (the message bus that programs in one login session use to talk to each other).
- `-Dtray=disabled` — No StatusNotifierItem tray icon.
- `-Dpgp=enabled`, `-Domemo=enabled`, `-Domemo-backend=libomemo-c`, `-Domemo-qrcode=enabled` —
  OpenPGP and OMEMO encryption. OMEMO goes through libomemo-c instead of upstream's default,
  libsignal-protocol-c, which is not a port. The last switch adds the QR code of a device's OMEMO
  fingerprint, drawn through [qrencode](#port-qrencode).
- `-Dgdk-pixbuf=enabled` — Scale an avatar with [gdk-pixbuf](#port-gdk-pixbuf) before uploading
  it.
- `-Dspellcheck=enabled` — Spell checking of the input line.
- `-Dotr=disabled` — No Off-the-Record encryption, because libotr is not a port.

## Notes
`build.sh` writes its own desktop entry, named *Chat* with `Terminal=true`, so that the desktop
opens the program in a terminal. Upstream's entry is left out (`install_desktop` is off by
default).
