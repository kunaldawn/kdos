## About

Breeze is KDE's default look: the Qt 6 widget style, the window decoration, three colour schemes, two
cursor themes and the `Next` wallpaper. KDOS uses its decoration and style with square corners, and
`breeze_cursors` with every accent.

## Flags

- `-D BUILD_QT5=OFF` — The Qt 5 style needs KDE Frameworks 5, which are not ports;
  [qt5ct](#port-qt5ct) themes Qt 5 programs.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6FrameworkIntegration=ON` — Without it the style is built with no
  KDE extensions, such as Dolphin's free-space bar.

## Notes

- **`sandbox-badge.patch` does not compile** without the patch of the same name in
  [kdecoration](#port-kdecoration).
- **Apply `square-corners.patch` after `sandbox-badge.patch`**, which it is cut against.
- **The accent outline needs [kwin](#port-kwin)'s `decoration-focus-colour.patch`.** Without it
  `OutlineHighlight` draws the darker selection colour.
- **`/usr/share/kdos/xdg/breezerc` turns the square corners and the outline on.** Without those keys
  Breeze draws as upstream does.
- **Keep `BUILD_CURSOR` and `WITH_WALLPAPERS` at their default, on.** GTK programs use
  `breeze_cursors` by name, and Plasma shows `Next` when a wallpaper is missing.
- **Rebuild it with kdecoration and kwin at every Plasma release.**
