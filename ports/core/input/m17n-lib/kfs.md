## About

m17n-lib runs the input methods of [m17n-db](#port-m17n-db) for [fcitx5-m17n](#port-fcitx5-m17n).
Its drawing functions are not used.

## Flags

- `--enable-gui` — fcitx5-m17n links `libm17n-gui`. It opens no window.
- `--without-libotf` — libotf is not a port.
- `ac_cv_lib_Xft_XftDrawCreate=no`, `ac_cv_prog_HAVE_ISPELL=no` — configure looks for both whatever
  the switches say, and would use a stray copy.

## Notes

- fribidi, libthai and libxml2 have no switch, so each must be in `depends`.
- `libmimx-anthy` is built whenever `anthy-unicode` is installed. `build.sh` deletes it, so that the
  package is the same either way.
