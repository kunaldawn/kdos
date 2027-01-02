## About

gThumb is GNOME's photo and video browser, with catalogues, tags, import and simple editing, on GTK
4 and libadwaita.

## Flags

- `CFLAGS="$CFLAGS -std=gnu23"` — The sources are C23 and name no standard, so the tree's
  `-std=gnu11` breaks them.
- `-Dcolord=false` — colord is not a port.

## Notes

- **Read the `meson setup` summary at each bump.** A format's library that is missing is no error,
  even with its option on: the loader is left out. All are in `depends`.
- [gstreamer](#port-gstreamer) has no option at all. Without it videos show as file icons.
- `build.sh` replaces the desktop entry with one that claims no MIME type, because a second claim
  makes the default whichever entry sorts first.
