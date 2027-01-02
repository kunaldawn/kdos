## About
John the Ripper, "jumbo" edition: it tests how long a password would hold against its hash, from a LUKS
header, a KeePass database, a PDF, an archive, an SSH key or `/etc/shadow`.

## Flags
- `--disable-native-tests` — Otherwise configure compiles for the build machine's processor, and the
  package dies of `SIGILL` on an older one.
- `--enable-simd` — The instruction set of each of the four faster builds. Do not put it in `CFLAGS`:
  `john.c` must run on any processor to test for it.
- `-DCPU_FALLBACK` — Makes a build start the next lower one when the processor lacks its set.
- `-fcommon` — Several format files define globals of the same name, and the link fails without it.
- `--enable-pcap` — Stop when libpcap is missing, not drop its helpers. A missing
  OpenCL drops the GPU formats silently.

## Patches
- `blake2-align.patch` — Aligns the BLAKE2 state types and not their declarations; GCC refuses the array otherwise.
- `opencl-topology.patch` — Guards an AMD type on the macro that current OpenCL headers define.
- `cpu-fallback-first.patch` — Tests the processor first in `main()`, before any code built for one instruction set.
- `cprepair-ldflags.patch` — Links `cprepair` with the tree's `LDFLAGS`.

## Notes
- Five builds are installed. The names `john-non-avx2` and so on are those `x86-64.h` expects; a build
  under another name is never started.
- Make the baseline build last. Its helper programs ship.
- `make clean` deletes `john`, so each build is parked as `.simd-<name>`.
