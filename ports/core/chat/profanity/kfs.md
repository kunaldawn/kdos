## About
Profanity is an XMPP (Jabber) chat client for the terminal, on [libstrophe](#port-libstrophe) and
ncurses. The port builds it with OpenPGP through [gpgme](#port-gpgme), OMEMO end-to-end
encryption through [libomemo-c](#port-libomemo-c) with its QR code, spell checking through
[enchant](#port-enchant), desktop notifications and Lua plugins, and adds a desktop entry that
opens it in a terminal as *Chat*.

## Flags
- `-Dplugins=enabled` — Build the plugin engine, which runs plugins written in Lua.
- `-Dlua-version=lua5.4` — Build the plugin engine against Lua 5.4, the [lua54](#port-lua54)
  port's `lua5.4` pkg-config package. Without it the build takes the first Lua package it finds
  in a list upstream orders, so the result would depend on which Lua ports happen to be
  installed.
- `-Dnotifications=enabled` — Desktop notifications, which the client sends over the session
  D-Bus.
- `-Dtray=disabled` — No StatusNotifierItem tray icon.
- `-Dpgp=enabled`, `-Domemo=enabled`, `-Domemo-backend=libomemo-c`, `-Domemo-qrcode=enabled` —
  OpenPGP and OMEMO encryption, OMEMO through libomemo-c instead of upstream's default
  libsignal-protocol-c, which is not a port, and the QR code of a device's OMEMO fingerprint
  through [qrencode](#port-qrencode).
- `-Dgdk-pixbuf=enabled` — Scale an avatar with [gdk-pixbuf](#port-gdk-pixbuf) before uploading
  it.
- `-Dspellcheck=enabled` — Spell checking of the input line.
- `-Dotr=disabled` — No Off-the-Record encryption; libotr is not a port.

## Notes
`build.sh` writes its own desktop entry, named *Chat* with `Terminal=true`, and leaves
upstream's out (`install_desktop` is off by default).
