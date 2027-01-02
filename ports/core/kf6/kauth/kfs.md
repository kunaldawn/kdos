## About

KAuth lets a KDE program run one action as root: polkit decides, and a small helper does the work.
[ktexteditor](#port-ktexteditor) saves files you do not own through it, and the system settings
pages change the machine.

## Flags

- `-D KAUTH_BACKEND_NAME=PolkitQt6-1` — The polkit backend, through [polkit-qt6](#port-polkit-qt6).

## Notes

When polkit-qt6 is missing, upstream builds the `FAKE` backend, which refuses every action, and only
warns. `build.sh` checks for `kauth_backend_plugin.so`.
