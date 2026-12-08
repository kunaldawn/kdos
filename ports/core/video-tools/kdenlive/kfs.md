## About
[Kdenlive]{.idx} is KDE's multi-track video editor: you arrange clips of video and sound on a
timeline of several tracks and render the result to a file. It builds on other ports:

- [MLT](#port-mlt) provides the timeline, rendering and playback.
- The effects, transitions and generators Kdenlive offers are MLT's own and
  [frei0r](#port-frei0r-plugins)'s, found at run time.
- [ffmpeg](#port-ffmpeg) does the decoding and encoding underneath.
- [OpenTimelineIO](#port-opentimelineio) imports and exports timelines from other editors.

## Flags
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D RELEASE_BUILD=ON` — Leaves the Git revision out of the program's version string. This is
  upstream's default, and the recipe passes it by name.
- `-D USE_DBUS=ON` — Builds the components that use D-Bus, the message bus desktop programs talk
  to each other over. This is upstream's default on Linux, and the recipe passes it by name.
- `-D CRASH_AUTO_TEST=OFF` — Keeps crash test generation off. When it is on, Kdenlive generates
  test cases from some crashes through the RTTR library, and downloads and builds RTTR's source
  when no RTTR is installed. Off is upstream's default, and the recipe passes it by name.
- `-D BUILD_QCH=OFF` — Used with `-D BUILD_FUZZING=OFF` and `-D BUILD_DESIGNERPLUGIN=OFF`.
  Together they build no API documentation in Qt Help format, no fuzzing target and no Qt
  Designer plugin. All three are upstream's defaults, and the recipe passes them by name.
- `-D BUILD_RUN_QMLLINT=OFF` — Stops the build of the `kdenlive` target from first running
  qmllint, a checker for QML code, over every QML module. Upstream's default is on, and a qmllint
  error then fails the build. The lint installs nothing: the program and its QML are built and
  installed the same either way.

## Notes
- **Features that download.** Speech-to-text and object masking build a Python virtual
  environment with pip and download their models when you first ask for them. Without a network,
  both report the missing module and the editor carries on without them. The online resource
  providers and the KNewStuff downloads fail the same way.
- **The menu entry is replaced** so that `StartupWMClass` is `org.kde.kdenlive`. That is the
  desktop file name Kdenlive sets and its Wayland app_id, the name its window gives the desktop.
  The entry claims only `application/x-kdenlive`, its own project type, so Kdenlive is offered
  to open its projects and nothing else: the media types belong to the players and viewers.
