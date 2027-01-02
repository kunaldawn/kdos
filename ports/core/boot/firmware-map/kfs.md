## About

One file, `/usr/share/kdos/firmware-map`, which says which port ships each file of
[linux-firmware](#port-linux-firmware).
[`kdos firmware sync`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-firmware) reads it to
find the port for a file a driver asks for.

## Notes

- **The map comes from the same `build.sh` as the firmware ports**, so it follows their rule for who
  owns a file. Keep the script the same, byte for byte, in the whole set.
- **Paths are written without `.zst`**, the name a driver asks for.
