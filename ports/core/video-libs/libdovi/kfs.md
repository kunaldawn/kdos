## About
Reads and writes the Dolby Vision data in a video stream. [HandBrake](#port-handbrake) uses it to keep that
data in a conversion.

## Flags
- `--features capi` — The C interface does not compile without it.

## Notes
- The archive is the whole dovi_tool repository. The library is in `dolby_vision/`, with its own `Cargo.lock`.
- `build.sh` unpacks the crates after it enters that directory, because cargo looks for its settings from there
  upwards; see
  [Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
- The two `test -f` lines stop the build when `cargo cinstall` leaves out the library or its header.
