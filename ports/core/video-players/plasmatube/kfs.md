## About

PlasmaTube is a client for online video. It browses and searches YouTube through an Invidious or
Piped instance, and PeerTube instances directly. It keeps subscriptions, watch history and
playlists.

It is a Kirigami application; Kirigami is KDE's toolkit for building application interfaces. It
plays videos in its own window through [mpvqt](#port-mpvqt), a Qt Quick item over
[mpv](#port-mpv)'s library. Account credentials go to the Secret Service, the desktop's password
store, through [qtkeychain](#port-qtkeychain).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the text of the
  program in other languages. The package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Several packages are in `depends`, the recipe's list of required packages, because the program
needs them at run time, although the build does not.

The first is [yt-dlp](#port-yt-dlp). mpv resolves a YouTube address into streams through its
`ytdl` hook, which runs yt-dlp; without it nothing plays.

The others provide QML modules that the pages import and that the configure does not check:

- `org.kde.kquickcontrolsaddons` from [kdeclarative](#port-kdeclarative)
- `org.kde.kitemmodels` from [kitemmodels](#port-kitemmodels)
- `org.kde.notification` from [knotifications](#port-knotifications)

Every page is a request to a third-party instance chosen in the settings. Public instances come
and go, and one that stops answering leaves the feeds empty until another is picked.
