## About
Hatari emulates the Atari ST, STE, TT and Falcon, with a debugger. `hatariui` is a GTK 3 window to
configure and control it. It needs a TOS or EmuTOS image that you supply.

## Flags
- `-DCMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Keep libX11 out. The code that uses it is never compiled
  with [sdl2-compat](#port-sdl2-compat).
- `-DCMAKE_DISABLE_FIND_PACKAGE_CapsImage=ON` — This closed library is not a port.
- `-DENABLE_MAN_PAGES=ON` — Stop when `gzip` is missing. Upstream would leave the manual pages out.

## Notes
A missing optional library drops its feature without an error. Keep zlib, libpng, readline,
portmidi, capstone and eudev in `depends`.

`hatariui` is installed only when Python can import GTK 3, and its absence is not an error.
`build.sh` checks for it, because the second desktop entry starts it.

`StartupWMClass` is `hatari` for the emulator and `hatariui.py`, the script's own name, for the
other.
