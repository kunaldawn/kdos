## About
CHIRP reads and writes the memory channels of hundreds of handheld and mobile radios over a programming
cable. `chirp` is the window and `chirpc` the command. The source is a dated snapshot.

## Patches
- `no-reporting.patch` — Turns off the report of each radio you open, with an ID of your installation, and the
  check for a new release. The repeater searches stay.
- `version.patch` — Writes the snapshot's date as the version; the source says `py3dev`.

## Notes
- **Rewrite `version.patch` at every bump.** The two `grep` lines stop the build when it does not name the
  new version.
- **`yattag` and `suds-community`** are not ports. They come from the vendor bundle that `pypackages` lists;
  see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- **The window class is `Chirp`.** CHIRP asks for X11 itself and runs under Xwayland.
- **Keep `--no-install-desktop-app`.** Otherwise CHIRP offers to write its own entry, which would hide
  this one.
