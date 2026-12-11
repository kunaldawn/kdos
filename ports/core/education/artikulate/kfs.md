## About

Artikulate is KDE Education's pronunciation trainer. The learner hears a native speaker say a
word or phrase, records their own attempt, and plays the two back to compare. Courses are sets of
recordings, one set per language.

The trainer is a Kirigami window; Kirigami is KDE's toolkit for interfaces written in QML, Qt's
interface language. `artikulate_editor`, the program that builds courses, is installed beside it
without a menu entry of its own.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure step with an error if
  [kdoctools](#port-kdoctools) is missing. Upstream looks for it as an optional package. Without
  it, the build leaves the handbook out and only lists the package in the configure summary.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`system-courses.patch` makes the trainer read courses from two places: `artikulate/courses` below
every system data directory, and the user's `~/.local/share/artikulate/courses`, where KNewStuff
installs them. KNewStuff is KDE's framework for downloading extra content from inside a program.
Upstream reads only the user's directory, so a course that a package installs is never found. The
patch is to be offered upstream at `education/artikulate`.

## Notes

Four courses ship in the package: KDE's French, Greek, Bengali and Polish basic courses. These
are the course sets that Artikulate's KNewStuff provider lists. Each one is its own `source =`
line in the recipe, pinned by its `sha256` checksum, and is installed under
`/usr/share/artikulate/courses/basic/<language>/`. They are licensed CC-BY-SA-3.0.

KNewStuff is off on KDOS (`[KDE Action Restrictions][$i] ghns=false` in
`/usr/share/kdos/xdg/kdeglobals`), so the trainer has no download entry and these four are the
courses it offers. The `test` line in the install loop stops the build if a course's XML is
missing.

Recording and playback go through Qt Multimedia, which
[qt6-qtmultimedia](#port-qt6-qtmultimedia) builds with its FFmpeg backend.

Course files and skeleton files are XML. [libxml2](#port-libxml2) validates them against their
schemas, the files that say what a valid document contains.

The learner profile is a library of the program's own, `libartikulatelearnerprofile`. It is
installed without its development link, and nothing else links it.

The interface imports the formcard module of [kirigami-addons](#port-kirigami-addons), which
CMake does not check for.

`KAboutData` gives the window the app_id `org.kde.artikulate`, the name of upstream's entry. The
app_id is the name a Wayland window announces, and the desktop uses it to match the window to its
menu entry.
