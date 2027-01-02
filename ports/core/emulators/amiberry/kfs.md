## About
Amiberry emulates the Commodore Amiga, from the A500 to the A4000 and CD32, and starts WHDLoad game
archives directly. It carries the free AROS replacement for the Kickstart ROM, so it starts without
one of your own.

## Flags
- `-DUSE_PPC=ON`, `-DUSE_QEMU_PPC=ON` — Upstream's defaults. The plugin that runs a PowerPC
  processor is not a port, so such a board has none.
- `-DUSE_FFMPEG=OFF`, `-DUSE_WEBP=OFF` — Only the emulated ZZ9000 card uses them. By default they
  follow what is installed.

## Patches
- `no-update-check.patch` — Stops Amiberry asking GitHub for a newer version at start-up.
- `system-tinyxml2.patch` — Links the [tinyxml2](#port-tinyxml2) port instead of the copy in the
  source.

## Notes
The release archive leaves two git submodules empty. The second source, at `_nfd`, fills
`external/nativefiledialog-extended`, and a link to `/usr/share/wayland-protocols` fills the other.
Without them the build falls back to its own file dialog.

A missing libserialport, enet, portmidi or zstd costs only a `STATUS` line and the feature. Keep
them in `depends`.

The desktop entry is KDOS's, without `application/x-cue`: an Amiga emulator must not open every CD
image.
