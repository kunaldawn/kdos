## About
`kdos-wallpapers` is the KDOS wallpaper, the desktop background picture, in each of the eight
accents. An [accent](../../../docs/kdos/06-reference/glossary.md#accent) is one of KDOS's colour
palettes. Each wallpaper is a Plasma wallpaper package, a directory Plasma can offer as a
background, under `/usr/share/wallpapers/KDOS-<Title>/`.

Each package carries two directories of pictures:

- `contents/images_dark/` holds the mark (the KDOS penguin and wordmark) on a dark ground. The
  ground is the accent's own `deep`, or the default accent's for `paper`.
- `contents/images/` holds the same composition on the light scheme's ground.

Both come at 1920x1080, 2560x1600, 3840x2160 and 1080x1920. A package with both directories
follows Plasma's light and dark switch by itself, and Plasma picks the size nearest the screen
and scales it to fill.

Nothing here is drawn by hand. `build.sh` runs [kdos-theme](#port-kdos-theme)'s `wallpaper`
generator over `mark.png`, a copy of the master artwork `kdos.png` at the top of the tree. The
generator recolours the penguin's glow and wordmark into each accent; see
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated).

## Notes
`mark.png` is a copy inside the port, not a path into the top of the tree. A port of KDOS's own
is rebuilt when a file under its own directory or under `src/libs` changes. A source read from
anywhere else would let the master change under a package that never rebuilds. When the master
artwork changes, copy the new one here as well as to `kdos.png`.

The global themes name these packages as their default (`[Wallpaper] Image=KDOS-<Title>`). That
default reaches only a desktop with no wallpaper set, because Plasma's image wallpaper works its
default out once per desktop and never re-reads the global theme. An accent switch therefore
sets the wallpaper itself. It does so only on a desktop whose image is a `KDOS-*` package, so a
picture the user chose is never replaced; see
[kdos theme](../../../docs/kdos/04-programs/kdos-command.md#kdos-theme).

The mark is centred and 62% of the picture's height tall, so the top 19% of the screen is clear
of it. The lock screen puts its clock in that band ([plasma-desktop](#port-plasma-desktop)'s
`lockscreen-clock.patch`). A mark drawn taller or higher runs the clock into it unless the
patch's band changes with it.

The package names are `theme_name` from libkcolor. A renamed accent therefore renames its
wallpaper package, and the global theme, the lock screen default and the accent switch all name
it the same way.
