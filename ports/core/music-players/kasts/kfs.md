## About

Kasts is KDE's podcast player, a Kirigami application from the convergent set. "Convergent" means
one interface that fits a phone as well as a window, and Kirigami is KDE's toolkit for such
interfaces. Kasts subscribes to RSS and Atom feeds, keeps a queue of episodes, downloads them for
offline listening, shows chapter marks and resumes each episode where it stopped.

Feeds are parsed with [syndication](#port-syndication). Playback goes through Kasts's own
`KMediaSession` library, which also publishes an MPRIS player so the panel and the media keys can
drive it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_LIBVLC=ON` — makes libVLC, from [vlc](#port-vlc), a requirement.
  Upstream marks it recommended and drops the VLC backend without it. When the backend is built,
  `KMediaSession` picks it as the default backend.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6BreezeIcons=ON` — makes the Breeze icon library from
  [breeze-icons](#port-breeze-icons) a requirement. Upstream looks for it quietly. When it is
  found, Kasts links it and registers its icons at start-up, so the interface has its icons even
  under an icon theme that lacks them.
- `-D BUILD_GSTREAMER_BACKEND=ON` — builds the GStreamer backend. Upstream turns it on by default
  but compiles it only when `pkg_check_modules` finds `gstreamer-1.0`. There is no requirement
  switch for a pkg-config check. So the `grep` of `build/CMakeCache.txt` after the configure step
  fails the build when [gstreamer](#port-gstreamer) was not found, instead of shipping without the
  backend.
- `-D KF_SKIP_PO_PROCESSING=ON` — skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` changes `StartupWMClass=kasts` to `StartupWMClass=org.kde.kasts` in upstream's
desktop entry. Kasts takes its Wayland app_id from KAboutData, which derives `org.kde.kasts`, the
desktop file name. Upstream's shorter class matches no window Kasts opens.

## Notes

Kasts has three playback backends: Qt Multimedia, which is always built, libVLC and GStreamer. The
settings page switches between them. The GStreamer backend plays through `playbin` and slows or
speeds speech with `scaletempo`. Those come from [gst-plugins-base](#port-gst-plugins-base) and
[gst-plugins-good](#port-gst-plugins-good), both in `depends` for run time.

The password for a gpodder.net or Nextcloud sync account is stored through
[qtkeychain](#port-qtkeychain), which reaches the Secret Service. On KDOS that is ksecretd, from
[kwallet](#port-kwallet).

Feeds and episodes come from the network only when you refresh or download. Upstream's defaults
leave the refresh at start-up and the timed refresh off.
