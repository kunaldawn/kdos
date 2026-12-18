## About

Converseen is a batch image converter. You give it many images and it converts, resizes, rotates,
flips and renames them in one pass. It does the image work through
[imagemagick](#port-imagemagick)'s Magick++ interface, which is ImageMagick's C++ library. It is
built against Qt 6.

## Flags

- `-D USE_QT6=ON` — Build against Qt 6. Upstream's default is Qt 5.
- `CXXFLAGS="$CXXFLAGS $(pkg-config --cflags-only-other Magick++)"` — Take Magick++'s preprocessor
  definitions, among them `MAGICKCORE_HDRI_ENABLE` and `MAGICKCORE_QUANTUM_DEPTH`, from the
  installed `Magick++.pc`, the pkg-config file that lists the compiler flags a program needs to
  use the library. Magick++'s headers size every `Quantum`, the type that holds one colour value
  of a pixel, from those two definitions. They have to match the library: a mismatch compiles and
  then reads every pixel as the wrong type. `imagemagick-flags.patch` deletes the values upstream
  hard-codes, so these are the only ones.

## Patches

- `imagemagick-flags.patch` — Delete the `-DMAGICKCORE_HDRI_ENABLE=0` and `-DMAGICKCORE_QUANTUM_DEPTH=16` definitions from `CMakeLists.txt`. They describe a non-HDRI, 16-bit build whatever ImageMagick was configured as, and against an HDRI build every `Quantum` is the wrong type.
- `no-update-check.patch` — In `src/mainwindowimpl.cpp`, replace the start-up call to `checkForUpdates()` with hiding the Check for Updates menu entry. Without the patch Converseen asks its server for the latest version at every start, and no setting stops the request.

## Notes

`build.sh` removes `/usr/share/converseen/loc`, the program's own translation directory. The
program shows its English source strings.

A desktop entry is the file that lists a program in the application menu. `build.sh` writes its
own over upstream's, with `StartupWMClass=net.fasterland.converseen`. That is the Wayland app id
`setDesktopFileName` sets, the name the window reports to the desktop. With the two matching, the
panel can tie the window to its launcher.
