## About

RawTherapee develops RAW photos and keeps each image's settings in a `.pp3` file beside it.
`rawtherapee-cli` applies them from a shell.

## Flags

- `-D WITH_SYSTEM_FMT=ON` — The default clones fmt from GitHub at configure time.
- `-D WITH_SYSTEM_LIBRAW=ON` — Uses [libraw](#port-libraw), not the bundled copy.
- `-D BUILD_BUNDLE=OFF` — An ordinary install with absolute data paths.
- `-D WITH_JXL=ON` — `AUTO` would drop JPEG XL when [libjxl](#port-libjxl) is missing.

## Notes

- kpkg's language rule does not know `/usr/share/rawtherapee/languages`, so `build.sh` prunes it.
  Keep `default`: it is the built-in English.
- `build.sh` replaces upstream's desktop entry. It claims `inode/directory`, and a folder could open
  in RawTherapee and not in the file manager.
