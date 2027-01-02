## About
Android File Transfer copies files to and from a phone over MTP, on USB. Use its window, mount the
phone with `aft-mtp-mount ~/Phone`, or use the shell `aft-mtp-cli`.

## Flags
- `-DDESIRED_QT_VERSION=6` — By default it takes Qt 6, 5 or 4, whichever it finds.
- `-DBUILD_MTPZ=OFF` — Leave out the Zune handshake, which fetches its key from the network.
- `-DBUILD_PYTHON=OFF` — Build no Python module.
- `-DBUILD_TAGLIB=OFF` — Do not read an audio file's tags on upload.

## Notes
Without Qt the build leaves the window out with only a warning. The check after the install stops
for that.

Keep [libmtp](#port-libmtp) in `depends`, though the program does not link it. Its udev rules give
you access to the phone.

`StartupWMClass` must be the app_id that Qt makes from the program's domain,
`io.github.whoozle.android-file-transfer`. Upstream's desktop entry has none.
