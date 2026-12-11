## About

caligula writes a disk image, a single file that holds the whole contents of a disk, to a removable
drive from the terminal. You would use it to put the KDOS ISO, or any other image, on a USB stick
from a shell. While it works, caligula:

- offers only removable devices to choose from, unless you give it `--show-all-disks`;
- decompresses a gzip, bzip2, xz, LZ4 or Zstandard image as it writes;
- shows the progress;
- reads the drive back afterwards to verify what it wrote.

It is a Rust program. The recipe builds it from a vendored bundle of crates, which are the Rust
libraries the program depends on, and links it against the system's [xz](#port-xz).

## Patches

- `xz2-shared-liblzma.patch` — Changes caligula's `Cargo.toml` dependency on the `xz2` crate from `features = ["static"]` to the plain dependency. `Cargo.toml` is the manifest, the file where a Rust program lists the crates it uses and the optional features it turns on in each. The `static` feature makes `lzma-sys` compile the copy of liblzma it carries and link it into the binary. Without that feature, `lzma-sys` finds the system `liblzma` through pkg-config, the tool a build asks where an installed library is. No environment switch overrides a feature a program turns on, so the change has to be made in the manifest. See [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).

## Notes

`readelf -d` prints a binary's dynamic section, which lists the shared libraries it needs to run.
The `readelf -d` line after `cargo build` stops the build unless the binary NEEDs `liblzma.so.5`.
A vendored crate that falls back to its own copy of the library therefore fails the build instead
of shipping a private liblzma that no update to the `xz` port reaches.

The patch is applied after the vendor bundle is unpacked. `Cargo.lock` lists crates and not their
features, so the bundle serves the patched manifest unchanged.
