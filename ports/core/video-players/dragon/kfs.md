## About

Dragon Player is KDE's simple video player. It has one window, a play button, a seek bar, a
choice of subtitles and audio track, and it plays DVDs and streams. It has nothing that is not
about playing the one video.

It is a Kirigami application; Kirigami is KDE's toolkit for building application interfaces. It
plays through Qt Multimedia, Qt's module for audio and video, so through
[qt6-qtmultimedia](#port-qt6-qtmultimedia)'s FFmpeg backend.

[haruna](#port-haruna) is the video player the desktop opens by default; Dragon is installed
beside it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the text of the
  program in other languages. The package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` changes `StartupWMClass=dragonplayer` to `StartupWMClass=org.kde.dragonplayer` in
upstream's desktop entry, the file that gives the program its place in the application menu.
That line tells the desktop which windows belong to the entry. Dragon sets its desktop file name,
and so its Wayland app_id (the name its windows announce), to `org.kde.dragonplayer`. Upstream's
shorter class matches no window Dragon opens.

## Notes

Dragon's build contains the line `pkg_check_modules(libavcodec REQUIRED IMPORTED_TARGET
libavcodec)`, which links libavcodec from [ffmpeg](#port-ffmpeg) directly. It does so for one
check: whether FFmpeg has an H.264 decoder. Without one, the player warns that common videos will
not play.

A remote URL other than `http:` and `https:` is turned into a local path through KIO's FUSE
bridge, [kio-fuse](#port-kio-fuse). kio-fuse is in `depends`, the recipe's list of required
packages, for run time; without it an `sftp:` or `smb:` video does not open.
