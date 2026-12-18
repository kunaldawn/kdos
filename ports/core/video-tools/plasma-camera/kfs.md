## About

Plasma Camera is the Plasma Mobile camera, a program for taking photos and recording video. It
works with any camera that [libcamera](#port-libcamera) drives, laptop UVC webcams included (UVC,
the USB Video Class, is the standard for USB webcams). It tags photos with EXIF data, the details
a camera stores inside a picture file, through [exiv2](#port-exiv2). The interface is Kirigami,
made for a phone held either way up, and it follows the device's orientation through
[qt6-qtsensors](#port-qt6-qtsensors).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` is KDOS's own and adds `StartupWMClass=org.kde.plasma-camera` to upstream's
desktop entry, the file that puts the program in the application menu. The line is needed because
two names differ. KAboutData builds the window's Wayland app_id, the name the window gives the
desktop, from the organisation domain and the component name: `org.kde.plasma-camera`. The entry
is `org.kde.plasma.camera.desktop`. Without the line the task manager cannot match the window to
its entry. The fix that belongs upstream is the program naming its desktop file, which would make
the line unnecessary.

## Notes

The program opens the camera through libcamera, which reads `/dev/media*` and `/dev/video*`
itself. It goes through neither PipeWire nor the camera portal. You therefore need read and write
access to those device nodes. udev, the service that sets up device files, gives that access to
the `video` group, and the default account, `kdos`, is a member (`fs/etc/group`).

`main.cpp` sets `QT_MEDIA_BACKEND=ffmpeg` before Qt Multimedia starts. Video is therefore
encoded by the FFmpeg backend that [qt6-qtmultimedia](#port-qt6-qtmultimedia) builds, in
software. The build finds libcamera through `pkg_check_modules(... REQUIRED)`, which needs
[pkgconf](#port-pkgconf).

The entry's icon is `camera-photo`, a Breeze icon. Upstream installs no icon of its own.
