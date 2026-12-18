## About
Android File Transfer copies files to and from a phone's storage. It does so over MTP (Media
Transfer Protocol), the protocol an Android phone offers on USB. The program speaks MTP itself
through the kernel's usbdevfs interface, without [libmtp](#port-libmtp).

It gives you three ways to reach the phone:

- `aft-mtp-mount ~/Phone` mounts the storage as a FUSE directory that any file manager reads.
  FUSE lets an ordinary program provide a file system. `fusermount3 -u ~/Phone` takes the
  directory away again.
- The `android-file-transfer` window browses and copies with no mount.
- `aft-mtp-cli` is an interactive shell.

libmtp's own `mtp-*` tools address files only by numeric id.

## Flags
- `-DBUILD_QT_UI=ON` — build the `android-file-transfer` window. This is already upstream's
  default; the recipe states it explicitly.
- `-DDESIRED_QT_VERSION=6` — look for Qt 6 alone. Left unset, the build takes Qt 6, Qt 5 or Qt 4,
  in that order. With none of them it builds no window and prints only a warning. The check that
  `build.sh` runs after the install turns that into a failure.
- `-DBUILD_FUSE=ON` — build `aft-mtp-mount` against [fuse](#port-fuse). It is upstream's default.
- `-DBUILD_MTPZ=OFF` — leave out MTPZ, the authentication handshake of Microsoft's Zune players.
  Upstream builds it against OpenSSL, and it fetches the key data it needs at run time from a URL
  compiled into the program.
- `-DBUILD_PYTHON=OFF` — build no `aftl` Python module.
- `-DBUILD_TAGLIB=OFF` — build without TagLib. Upstream uses it on upload to read an audio file's
  tags into the file's MTP metadata.
- `-DBUILD_SHARED_LIB=OFF` — link the MTP library, `libmtp-ng-static`, into the three programs
  rather than building it as a shared library. It is upstream's default. `build.sh` deletes the
  static archive from the package, because nothing else links it.

## Notes
[libmtp](#port-libmtp) is in `depends` for its udev rules, `69-libmtp.rules`. udev is the service
that sets up device nodes when hardware is plugged in, and these rules give the `dialout` group
access to a phone's USB device node. This program does not link libmtp. libmagic, from
[file](#port-file), gives an uploaded file its MIME type.

The desktop entry, the file that puts the program in the application menu, is KDOS's own.
Upstream's has no `StartupWMClass`, the key that tells the desktop which windows belong to the
entry. The program sets the organisation domain `whoozle.github.io` and no desktop file name. Qt
therefore makes its Wayland app id the reversed domain followed by the executable's name,
`io.github.whoozle.android-file-transfer`, and the KDOS entry names that. The program also sets an
application name, `aft-linux-qt`, which plays no part in the app id.
