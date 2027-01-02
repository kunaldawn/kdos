## About

`kdos-wallpapers` is the KDOS wallpaper in each of the eight accents, with a dark and a light
picture in each package. [kdos-theme](#port-kdos-theme) draws them from `mark.png`; see
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated).

## Notes

- **`mark.png` is a copy of `kdos.png`** at the top of the tree. A port of ours is rebuilt only for
  a change in its own directory or in `src/libs`, so when the master changes, copy it here as well.
- **The default in a global theme** reaches only a desktop with no wallpaper set, and only once.
  `kdos theme` therefore sets the wallpaper itself, and only where a `KDOS-*` picture is set.
- **Plasma follows light and dark by the directory names** `contents/images/` and
  `contents/images_dark/`. Keep both.
- **The top 19% of the picture stays clear of the mark.** The lock screen's clock is there, through
  `lockscreen-clock.patch` of [plasma-desktop](#port-plasma-desktop). Move the mark and that patch
  together.
