## About

[The Powder Toy]{.idx} is a falling-sand physics sandbox of powders, liquids, gases and electronics.
The program is `powder`, and it keeps its saves in local files.

## Flags

- `-Dhttp=false` — build without the online save browser, sign-in and the update check.
- `-Dcan_install=no` — do not offer to write a desktop entry and a file type into the user's home; the
  package has both.
- `-Dworkaround_elusive_bzip2=none` — find bzip2 through pkg-config; the default asks the compiler
  for `-lbz2`.
- `-Duse_bluescreen=no` — no crash screen: it calls `backtrace()`, which musl does not have.

## Notes

`meson install` installs the program alone. `build.sh` installs the manual page, the icons and the
file type by hand.

The desktop entry leaves out upstream's `ptsave:` scheme, which opens the online browser.
`StartupWMClass` is `powder`, the name of the executable.
