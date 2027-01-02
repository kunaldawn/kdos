## About

[qtutilities]{.idx} holds the dialogs, notifications and resources that Martchus's Qt programs
share. [syncthingtray](#port-syncthingtray) and [qtforkawesome](#port-qtforkawesome) link it.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Corrosion=ON` — Leaves out `icontool`, whose Rust crates Cargo
  would fetch from the network.
- `-D DBUS_NOTIFICATIONS=ON` — Sends notifications to Plasma over D-Bus.
