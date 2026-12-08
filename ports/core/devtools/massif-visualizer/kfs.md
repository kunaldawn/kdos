## About

Massif Visualizer shows how much memory a program used while it ran. It reads the heap profiles
Valgrind's Massif tool writes (`massif.out.<pid>`); the heap is the memory a program asks for as
it runs. It draws memory use over time, with the peak and each detailed snapshot marked, and the
allocation tree behind any snapshot. A call graph of a snapshot shows which call paths hold the
memory.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KGraphViewerPart=ON` — Makes [kgraphviewer](#port-kgraphviewer)'s
  part a requirement, so the configure stops without it. Upstream finds it as recommended and
  builds the call graph tab only when it is found. Depending on it makes kgraphviewer a build
  dependency of another port, so kgraphviewer is listed in `43_toolkits` rather than `44_apps`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON` — Makes
  [shared-mime-info](#port-shared-mime-info) a requirement. A MIME type is the name of a file
  format. The `application/x-valgrind-massif` type, by which a file manager opens a profile in
  this program, is installed only when `update-mime-database` is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Patches

A desktop entry is the `.desktop` file that puts a program in the menu, and its `StartupWMClass`
key tells the task manager which windows belong to it. Upstream sets that key to
`massif-visualizer`, but the window's Wayland app_id, the name the window reports for itself, is
`org.kde.massif-visualizer`. The program passes `massif-visualizer@kde.org`, an address with no
URL scheme, where KAboutData takes the home page. KAboutData then falls back to the `kde.org`
domain and builds the desktop file name from it and the component name. `app-id.patch` sets the
class to the app_id so the task manager matches the window to its entry.

## Notes

The charts are KChart, from [kdiagram](#port-kdiagram), required at 3.0 or later.

With `DESTDIR` set, the install copies the MIME type's XML and leaves the database to kpkg.
kpkg regenerates the database when the package is installed (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).

Profiles come from [valgrind](#port-valgrind), which is in `depends` for run time.
