## About

Smb4K finds the Windows and Samba shares on the local network and mounts them, so every program can use
the files. It keeps bookmarks and profiles, and adds a Plasma panel widget.

## Flags

- `-D SMB4K_WITH_WS_DISCOVERY=ON` — Finds Windows machines that answer only to WS-Discovery, through
  [kdsoap-ws-discovery-client](#port-kdsoap-ws-discovery-client).

## Notes

- **Do not drop `mounthelper-confine.patch`.** The mount helper runs as root, and polkit lets the
  person at the machine call it without a password. The patch keeps each user to their own mounts below
  `/run/smb4k/<user>/`.
- **The helper runs `mount.cifs`, from [cifs-utils](#port-cifs-utils).** Without [rsync](#port-rsync)
  the Synchronise command is greyed out.
