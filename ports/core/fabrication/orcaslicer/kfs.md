## About

OrcaSlicer prepares 3D models for filament printers. It needs older libraries than the tree has, so
`build.sh` first builds private, static copies with upstream's `deps/`.

## Flags

- `KDOS_JOBS=$_jobs` — One compile job for each 6 GiB of memory; more run a large host out of it.
- `-DRTLD_DEEPBIND=0`, `-D__TBB_RESUMABLE_TASKS_USE_THREADS=1` — musl has neither the flag nor
  `swapcontext`, which oneTBB uses.
- `-DFLATPAK=ON` — Make `deps/` use the system's zlib, OpenSSL, curl and others.
- `-DwxUSE_REGEX=sys` — With the other `sys` switches: the archive of this wxWidgets leaves the
  bundled copies empty.
- `-DSLIC3R_STATIC_EXCLUDE_CURL=ON` — Link the system's curl.

## Patches

- `0002-OCCT-musl.patch` — Compiles OpenCASCADE's `mallinfo`, `feenableexcept` and `<execinfo.h>` calls under glibc only.
- `deps-system-gmp-mpfr.patch` — Takes GMP and MPFR from the system.
- `mdns-select.patch` — Includes `<sys/select.h>` and `<sys/time.h>` in the bundled mDNS client.
- `serial-unistd.patch` — Includes `<unistd.h>`, not glibc's `<sys/unistd.h>`.

## Notes

- **Each archive that `deps/` would download is a source,** named `orcadeps-<Project>-<file>`.
  `build.sh` counts twelve. When a new version moves a pin, add the new archive, or the build tries
  the network.
- **wxWidgets** is SoftFever's fork at the commit `_wx`, built by hand with the options of
  `deps/wxWidgets/wxWidgets.cmake`. OrcaSlicer needs its private headers, which `build.sh` copies.
- **[qhull](#port-qhull) is linked statically,** so that port must keep `libqhullcpp.a` and
  `libqhullstatic_r.a`.
- **git** is in `depends` because `deps/` applies its patches with it.
