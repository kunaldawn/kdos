## About
[Elisa]{.idx} is KDE's music player for a local collection. It indexes the music on the machine,
lets you browse it by album, artist, genre and folder, and plays it through
[dragon-media-backend](#port-dragon-media-backend). That is KDE's audio library, which decodes with
FFmpeg and plays through its PipeWire, PulseAudio or SDL output plugin. Its interface is written
in QML with Kirigami.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6DBus=ON` — with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DBusAddons=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6FileMetaData=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6XmlGui=ON`: make required what upstream marks optional or
  recommended. These libraries provide the MPRIS interface on D-Bus, which lets the panel and
  media keys control playback, crash handling, tag reading through KFileMetaData, and the XmlGui
  shortcuts dialog. Without the flags, each feature would be dropped without an error when its
  library is missing.
- `-D CMAKE_DISABLE_FIND_PACKAGE_UPNPQT=ON` — never looks for UPnP support. Upstream describes it
  as broken, and its library, UPnP-Qt, is not a port.

## Patches

`empty-playlist-footer.patch` fits the playlist footer, the status line under the playlist column.
With it, an empty playlist reads "0 tracks", where upstream reads "0 tracks,  total", and a
progress indicator at position 0 reads "00:00" rather than nothing.

The footer takes the longest of its forms that fits the label. Upstream's shortest form, such as
"1/2 tracks, 00:06/00:07 remaining", is wider than the column at the window's default size, so it
is cut mid-word. The patch adds a fourth form without the remaining time, such as
"1/2 tracks, 00:07 total", and measures each form in the label's own font, not only its family.

It is to be offered upstream as a merge request against `multimedia/elisa`.

## Notes
The configure step requires Dragon Media Backend 0.90.0 or newer. Upstream's `Fetch` option would
download and build that library inside Elisa's own build. The option is off by default and the
build has no network, so a missing library stops the configure step. Album covers in formats Qt
cannot read on its own come from [kimageformats](#port-kimageformats) at run time. The configure
step looks for it but does not require it.

The radio list Elisa ships points at internet streams, so it plays nothing offline. The collection
itself is local.

A desktop entry is the `.desktop` file that describes a program to the application menu. Elisa's
is KDOS's own, written over upstream's. Two of its lines matter:

- Its `StartupWMClass` is `org.kde.elisa`, where upstream's says `elisa`. `org.kde.elisa` is the
  desktop file name KAboutData derives and so the Wayland app id, which lets the task manager
  match the window to its entry.
- It keeps upstream's `MimeType=` list of audio and playlist types. That list is how Elisa is
  offered for audio files and can be the default music player the shipped MIME associations name.
  [strawberry](#port-strawberry) claims the same types beside it.
