## About

[KWin](#port-kwin) gets its pointer, touchpad and tablet input through libinput.

## Flags

- `-Db_ndebug=false` — Keep `assert()`, which libinput's source relies on.
- `-Ddebug-gui=false` — It needs GTK, and a port of `41_system` must not.
- `-Dautoload-plugins=true`, `-Dlua-plugins=enabled` — Load the Lua plugins in
  `/etc/libinput/plugins`; upstream leaves that to the program.

## Notes

Touchpad sizes come from udev's hardware database, which the image phase compiles; see
[Databases stamped into the image](../../../../docs/kdos/05-developer/build-system.md#databases-stamped-into-the-image).
