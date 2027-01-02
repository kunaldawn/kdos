## About
Profanity is an XMPP chat client for the terminal, with OpenPGP and OMEMO encryption. Its desktop
entry is *Chat*.

## Flags
- `-Dlua-version=lua5.4` — By default the build takes whichever Lua it finds first.
- `-Domemo-backend=libomemo-c` — The default, libsignal-protocol-c, is not a port.
- `-Dpgp=enabled`, `-Domemo=enabled`, `-Domemo-qrcode=enabled`, `-Dplugins=enabled`,
  `-Dspellcheck=enabled`, `-Dnotifications=enabled`, `-Dgdk-pixbuf=enabled` — Stop on a missing
  library.
- `-Dtray=disabled`, `-Dotr=disabled` — No tray icon, and libotr is not a port.
