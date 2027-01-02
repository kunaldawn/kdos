## About
The Android platform tools: `adb`, `fastboot` and the image utilities.

## Flags
- `-Wl,--copy-dt-needed-entries` — adb's targets do not name every abseil library. Without it the
  link can stop on `absl::` symbols.
- `-DANDROID_TOOLS_PATCH_VENDOR=OFF` — The release has no patches to apply.

## Notes
`gtest` is needed to build only: two sources include its header.

Keep the udev rule in `build.sh`. Without it only root can open the phone, and `adb devices` lists
nothing. It matches adb's and fastboot's USB interface numbers, so it needs no list of vendors.
