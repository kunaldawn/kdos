# Toolkits

<!-- kfs:phase 43_toolkits -->

`43_toolkits` builds the libraries that applications draw their windows with: GTK 3 and 4 with
libadwaita, Qt 5 and 6, KDE Frameworks, wxWidgets, FLTK and Motif. It also builds the web engines and the
other libraries and services on top of them, and the container tools that
[boxes](../17-appendices/glossary.md#box) run on.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends](../17-appendices/glossary.md#kpkgdepends) builds them.

## What belongs here

<!-- kfs:include script/phases/43_toolkits/packages.d/ai.txt lines=16-18 pin=d75397030850 -->

An application is here, and not in [Part XII](../12-apps/intro.md), when another port depends on it.
`konsole`, `vlc`, `gimp`, Dolphin and KDevelop are. See
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

Some ports are here only because of what they depend on:

- `podman` needs GnuPG, whose passphrase prompt is built with Qt 6. `distrobox` needs podman, and the box
  launcher `kdos-appbox` needs both.
- `qemu` uses GTK 3 and VTE for its window.
- `kdos-sounds` needs `ocean-sound-theme`, which is built with Qt 6.

## Qt and KDE Frameworks serve the desktop too

KWin, the Plasma shell, System Settings and all of KDOS's desktop code are built in
[Part XIII](../13-desktop/intro.md) on the libraries of this phase. The Plasma libraries that applications
link as well, such as `libplasma`, `kpipewire` and `plasma-activities`, are built here.

### Which toolkit KDOS's own code may link

[`testing/preflight.sh`]{.idx term="preflight.sh"} checks the programs in a built tree, and the libraries
they load:

| Code | May link |
|---|---|
| A program from `src/desktop` | Qt 6, KDE Frameworks 6 and the Plasma libraries. No GTK, no Qt 5, and no Xlib of its own |
| A program from `src/system`, `src/daemons`, `src/art` or `src/devtools`; any set-id program; anything in `sbin`; any program that [`rcS`](../../kdos/06-reference/glossary.md#rcs) starts | No toolkit |

So the boot and the root daemons never depend on a desktop library. `libxcb` is allowed everywhere.

### Wayland or X11 at run time

- GTK and Qt are built for both Wayland and X11.
- SDL is built for Wayland alone.
- Tk and Motif know only X11, and run under [Xwayland]{.idx}.

A recipe does not choose what an application uses when it runs. The login profile,
[`/etc/profile.d/10-wayland.sh`]{.idx}, puts Wayland first:

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=96-107 pin=a3a54207979f -->

[Toolkits, Wayland and X11](../../kdos/02-user-guide/applications.md#toolkits-wayland-and-x11) explains
each line, and
[Theming native applications](../../kdos/02-user-guide/theming.md#theming-native-applications) the colours.

## The list, by shelf

The list is the directory `script/phases/43_toolkits/packages.d/`, with one file for each shelf:

`gtk`
: GTK 3 and 4, their C++ bindings, libadwaita, libhandy, VTE, GtkSourceView, gvfs and the Xfce libraries.
  GLib is in Part IX.

`qt6`, `qt5`, `qt-extra`
: The Qt 6 modules up to QtWebEngine, with PySide6, the part of Qt 5 that applications still use, and Qt
  libraries from other projects.

`kf6`, `kde`
: KDE Frameworks 6, the Plasma libraries that applications link, KIO workers and thumbnailers.

`toolkits`, `web-engines`
: wxWidgets, FLTK and Motif. WebKitGTK is built twice, as `webkitgtk` for GTK 3 and `webkitgtk6` for
  GTK 4.

`containers`, `virt`
: podman, distrobox, `ostree`, `flatpak` and qemu.

`xdg`
: The GTK [portal](../../kdos/06-reference/glossary.md#portal) backend, `libportal`, `libcanberra`, tray libraries
  and `zenity`.

Others
: `crypto` and `security` hold GPGME and GnuPG, `printing` the scanning libraries, `disk` `udisks2`, and
  `media-frameworks` the rest of GStreamer. The remaining shelves hold libraries of their subject.

## Which ports have full pages

[podman](#port-podman), [libplasma](#port-libplasma), [kdos-appbox](#port-kdos-appbox) and
[kdos-sounds](#port-kdos-sounds) have a full page with a note of our own. Ports with a patch or a long
`build.sh` have one too, and so do those that 20 or more others need, such as `gtk3`, `qt6-qtbase` and
`kio`. Read the *Required by* list before you change one of these: those ports can break. The rest have a
card (see [The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)).

## See also

- [How Qt 6 is built](../../kdos/05-developer/writing-ports.md#how-qt-6-is-built): how the Qt modules are configured
- [Writing desktop software](../../kdos/05-developer/writing-desktop-software.md): KDOS's own code on these libraries

<!-- book-nav -->
---

*Part XI. Toolkits.* Previous: [Part X. The graphics stack](../10-graphics/intro.md) · [Contents](../README.md) · Next: [Part XII. Applications](../12-apps/intro.md)
