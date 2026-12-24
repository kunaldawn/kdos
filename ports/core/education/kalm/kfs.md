## About

Kalm guides breathing exercises: box breathing, 4-7-8, resonant, coordinated, yogic and
alternate-nostril breathing. Each one has an animated shape to follow at the technique's pace. It
is a small Kirigami application from KDE's convergent set, and it sits on the `education` shelf
as a teaching tool. Kirigami is KDE's toolkit for interfaces written in QML, Qt's interface
language.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — Makes [kcrash](#port-kcrash) a requirement, so
  that configure stops without it. Upstream asks for it as an optional component and builds
  without crash handling when it is missing.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`desktop-mime.patch` drops `MimeType=application/x-kalm;` from the desktop entry. That line
claims Kalm opens files of that type, but nothing defines the type in the shared MIME database,
so the claim matches no file (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

## Notes

Upstream's top-level `CMakeLists.txt` adds two targets to `all`, `clang-format-always` and
`qml-format-always`. They run `clang-format -i` and `qmlformat -i`, which rewrite source files in
place to a standard layout, over the unpacked sources while the rest of the build compiles them.
Both tools are in the build root.

Built in parallel, a QML file could be compiled into the program either before or after its
reformat, and two builds of the same tree would differ. `build.sh` therefore builds the two
formatting targets, `clang-format` and `qml-format`, before the full build. Every file is
formatted once before anything compiles it, and in the full build the `-always` targets find
nothing left to change.

[kirigami-addons](#port-kirigami-addons) and
[qqc2-desktop-style](#port-qqc2-desktop-style) are both `REQUIRED` by the configure, though
upstream marks the style `TYPE RUNTIME`: the program links nothing of it and selects the
`org.kde.desktop` Qt Quick style at start-up.

[kirigami](#port-kirigami) is looked for only on Android. On Linux the interface imports its
`org.kde.kirigami` QML module at run time, which is why it is in `depends`.
