## About

Akregator is KDE's feed reader. A feed is a list of new articles that a website publishes in the
RSS or Atom format, and a feed reader collects the feeds you subscribe to in one place. Akregator
parses feeds with [syndication](#port-syndication), fetches them on a timer and keeps an archive
of read and unread articles. It shows each article, or the page it links to, in a viewer from
[messagelib](#port-messagelib) built on [qt6-qtwebengine](#port-qt6-qtwebengine).

It runs on its own or as a page of [kontact](#port-kontact). Akregator keeps its feeds and
articles in its own files under the user's data directory, not in
[akonadi](#port-akonadi), the KDE PIM storage service.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compiles none of the translation catalogues in `po/`. kpkg
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — makes [kdoctools](#port-kdoctools) a
  requirement. The handbook is built only when kdoctools is found. With it required, a missing
  kdoctools stops the configure instead of dropping the handbook.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — requires the library behind
  reading an article aloud, the `TextEditTextToSpeech` library of
  [ktextaddons](#port-ktextaddons). ktextaddons builds that library only when it finds
  [qt6-qtspeech](#port-qt6-qtspeech). Upstream looks for the library as optional, so a ktextaddons
  without speech would drop the action with only a CMake warning. With it required, the configure
  stops instead.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — works with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`. Together they keep the feature that ties a
  feed to Plasma activities, where the feed list then shows only the current activity's feeds.
  Upstream searches for [pimcommon](#port-pimcommon)'s `PimCommonActivities` library as optional, and
  for [plasma-activities](#port-plasma-activities) only once that library is found, so either one
  missing turns the feature off with only a CMake warning. Both are required here, and the
  configure stops when pimcommon is built without activities.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — tells CMake not to look for
  KUserFeedback, the library through which Akregator would submit usage statistics.
  KUserFeedback is not a port, and refusing the search keeps a stray copy in the build root from
  turning telemetry on.
- `-D USE_MOLD_LINKER=OFF` — links with the toolchain's own linker. Upstream's default switches
  to `mold` whenever one is installed, so without the flag the linker would depend on what is
  present in the build root.

## Notes

Akregator puts an icon in the system tray through
[kstatusnotifieritem](#port-kstatusnotifieritem). That needs a StatusNotifierItem host on the
session bus, and the Plasma panel's system tray is one.

The Miniflux plugin keeps a Miniflux account's API token in the Secret Service through
[qtkeychain](#port-qtkeychain), which the configure requires.

The Wayland app id is `org.kde.akregator`, which `main.cpp` sets as the desktop file name. It is
also the name of the entry upstream installs. That entry carries no `StartupWMClass`, so the task
manager matches the window to it with no change.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
