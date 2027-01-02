## About

Purpose is the Share menu of [dolphin](#port-dolphin), [gwenview](#port-gwenview),
[okular](#port-okular) and other KDE applications. In KDOS it shares to a file, the clipboard, mail,
Telegram, a QR code, Bluetooth and a phone.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON` — Builds no online-accounts support, whatever the
  build root holds.

## Notes

`build.sh` deletes the five targets that upload to an online service, because upstream has no switch
for them. A target it does not find stops the build: a renamed plugin would otherwise stay in the
menu. On a bump, look for a new target that uploads and add it to the list.

Three targets start programs that `depends` cannot name. Bluetooth runs `bluedevil-sendfile`, from
[bluedevil](#port-bluedevil), which is built in a later phase. The others are
[kdeconnect](#port-kdeconnect) and Telegram Desktop. Where one is missing, the target is listed and
fails.
