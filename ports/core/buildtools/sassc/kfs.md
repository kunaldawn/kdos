## About
sassc compiles Sass to CSS with [libsass](#port-libsass). [breeze-gtk](#port-breeze-gtk) and
[kde-gtk-config](#port-kde-gtk-config) build the Breeze GTK theme with it.

## Notes
The GitHub archive has no `configure`, so `build.sh` runs `autoreconf`. Keep `SASSC_VERSION` on that
line, or `sassc --version` reports `[na]`.

CVE-2022-43357 is listed against sassc 3.6.2, but the fault is in libsass, and the libsass port has
the fix.
