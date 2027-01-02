## About
lnav opens many log files at once and merges them in time order. It colours and filters the common
formats, and takes questions about them in SQL or PRQL. Its menu entry is *Log Viewer*.

## Flags
- `--with-cargo` — build the Rust extension, which holds the PRQL compiler.
- `--disable-system-paths` — do not add `/opt/local` and `/usr/local` to the search paths for headers
  and libraries.
- `ac_cv_path_RE2C_CMD=`, `ac_cv_path_CXXBRIDGE=` — use the generated files in the source; neither
  generator is a port.

## Patches
- `lnav-tailer-static.patch` — builds the helper lnav copies to a remote host from source, in place of upstream's prebuilt binary; it runs on x86-64 Linux only, and other hosts need `python3`.

## Notes
The vendor bundle goes into `src/`, not beside the extension's manifest. The Makefile runs cargo from
`src/`, and cargo looks for `.cargo/config.toml` upwards from there; placed elsewhere, it tries to
clone a git dependency. See
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).

Apply the patch before `./autogen.sh`, which regenerates `src/tailer/Makefile.in` from the patched
file.
