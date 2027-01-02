## About
Shows in the terminal which processes and connections use the network, and how much. It has no
privilege of its own, so run it as root; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).

## Flags
- `BANDWHICH_GEN_DIR` — Write the manual page to a fixed path, `gen/`, from which `build.sh` installs
  it. Unset, it goes to a directory with a hash in its name.
