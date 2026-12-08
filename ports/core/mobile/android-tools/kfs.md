## About

android-tools is the Android platform tools built outside AOSP, the Android Open Source Project.
You use them to work on an Android phone from this machine:

- `adb` gives you a phone's shell, logs and files, and installs apps.
- `fastboot` flashes a phone.
- The image utilities sit beside them: `img2simg`, `simg2img`, `lpmake`, `lpunpack`, `mkbootimg`,
  `unpack_bootimg`, `avbtool`, `mke2fs.android`, `make_f2fs` and others.

The release tarball carries the AOSP sources it builds under `vendor/`. The iPhone's side of the
same job is usbmuxd and ifuse.

## Flags

- `-Wl,--copy-dt-needed-entries` — Let the linker follow the `DT_NEEDED` entries of the shared
  libraries on the link line to resolve symbols. A `DT_NEEDED` entry is a shared library's own
  record of another library it needs. The protobuf code adb generates calls into abseil, and the
  build's targets do not name every absl library it needs. libprotobuf's own `DT_NEEDED` entries
  do, and with this flag the link takes them from there. Without it the link can stop on
  unresolved `absl::` symbols.
- `-Wl,--strip-debug` — Drop debug information at the link. The bundled BoringSSL under `vendor/`
  adds `-ggdb` to its own compile flags, and kpkg does not strip debug sections. Without this flag
  adb and fastboot would carry the DWARF, the debug data, of the copy of BoringSSL they link (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `-DANDROID_TOOLS_PATCH_VENDOR=OFF` — Skip the step that applies `patches/` to the vendored AOSP
  trees with `git submodule` and `git am`. The release has no `patches/` directory and the build
  tree is no git repository. The switch keeps the step off whatever the tarball holds.
- `-DANDROID_TOOLS_USE_BUNDLED_FMT=OFF` — With `-DANDROID_TOOLS_USE_BUNDLED_LIBUSB=OFF`, link the
  [fmt](#port-fmt) and [libusb](#port-libusb) ports instead of the copies under `vendor/`, so a fix
  to either port reaches adb and fastboot. Both are already upstream's defaults; the recipe states
  them explicitly.
- `-DANDROID_TOOLS_ADB_ENABLE_MDNS=OFF` — Build adb without mDNS discovery, which finds devices on
  the local network that offer wireless debugging. This is already upstream's default; the recipe
  states it explicitly. The discovery is a Rust crate under `vendor/adb/client/adbmdns` built
  through Corrosion, and its nine crates.io dependencies would need a vendor bundle. You can still
  reach a device by its address with `adb connect`.

## Notes

`gtest` is a build dependency only. fastboot's `socket.h` and libziparchive's `zip_writer.h`
include `gtest_prod.h`, so the headers have to be present for the build.

`build.sh` writes a udev rule, `/usr/lib/udev/rules.d/70-android-tools.rules`. udev is the service
that sets up device nodes when hardware is plugged in. The rule gives the `dialout` group read and
write access to a USB device offering interface class `ff`, subclass `42`, protocol `01` (adb) or
`03` (fastboot). Those are the numbers adb and fastboot themselves look for (`ADB_CLASS`,
`ADB_SUBCLASS` and `ADB_PROTOCOL` in adb, `match_fastboot_with_serial()` in fastboot). The rule
therefore matches a phone by its interface and needs no table of vendor IDs.

Without the rule the device node is root's alone, and `adb devices` lists nothing for the console
user, who is in `dialout`.
