## About

GTK 3 is a widget toolkit: the library an application uses to draw its windows, buttons, menus
and text fields. Many of the tree's GTK applications are written for it, among them
[gimp](#port-gimp), [inkscape](#port-inkscape), [firefox-esr](#port-firefox-esr),
[libreoffice](#port-libreoffice) and [virt-manager](#port-virt-manager).

It installs beside [gtk4](#port-gtk4). Each has its own library, its own series and its own
bindings.

GTK 3 is here for applications. The KDOS desktop is Qt 6 and KDE Frameworks, and no part of it
links GTK (see
[Applications bring their own toolkit](../../../../docs/kdos/01-philosophy/principles.md#applications-bring-their-own-toolkit)).

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Names the XML catalogue libxml2 reads. A catalogue maps a
  web address onto a file that is already installed. With `-Dman=true` the build runs
  `xsltproc --nonet` over the tools' DocBook pages, using the manual-page stylesheet at
  `http://docbook.sourceforge.net/release/xsl/current/manpages/docbook.xsl`. The catalogue maps
  that address onto the installed [docbook-xsl](#port-docbook-xsl). Without a mapping, `--nonet`
  refuses the download and the pages fail. The file named is the one libxml2 reads when the
  variable is unset; the export makes it the one read whatever the build environment carries.
- `-Dwayland_backend=true`, `-Dx11_backend=true` — Build both GDK backends, upstream's defaults on
  Linux. A GDK backend is the part of GTK that talks to one display system, here Wayland or X11.
  `GDK_BACKEND` is left unset in the session, so an application tries Wayland first. The X11
  backend serves the applications that force it, under Xwayland (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
  GTK 3's AT-SPI accessibility bridge, which is how a screen reader reaches a program, is compiled
  only beside its X11 backend. Turning X11 off would therefore also take away accessibility from
  every GTK 3 program.
- `-Dbroadway_backend=false` — Build no Broadway backend, which draws a GTK program into a web
  browser over HTML5. It is upstream's default.
- `-Dxinerama=yes` — Make the Xinerama extension a requirement of the X11 backend, through
  [libXinerama](#port-libXinerama). Upstream's `auto` uses it only if found.
- `-Dcloudproviders=false`, `-Dtracker3=false`, `-Dprofiler=false` — Leave three things out of
  the build: the cloud-provider entries in the file chooser's sidebar (libcloudproviders), Tracker
  search in the file chooser, and the sysprof profiler hooks. None of libcloudproviders, Tracker
  or sysprof is a port. All three values are upstream's defaults.
- `-Dprint_backends=file,cups` — Build the "Print to File" backend and the [cups](#port-cups) one,
  and fail if CUPS cannot be found. Upstream's `auto` also builds the `lpr` backend, and builds
  without the CUPS one when its library is missing.
- `-Dcolord=no` — Build no colord colour-management support into the CUPS backend. colord is not a
  port, and upstream's `auto` would use it if found.
- `-Dbuiltin_immodules=all` — Compile every input method module into `libgtk-3` instead of
  installing each as a loadable module under `/usr/lib/gtk-3.0/3.0.0/immodules`. An input method
  module lets you type text the keyboard has no keys for. The modules are the Wayland text-input
  module, XIM, multipress, and the simple Amharic, Cedilla, Cyrillic, Inuktitut, IPA, Thai,
  Tigrigna and Vietnamese ones. GTK 3 finds a loadable module only through the `immodules.cache`
  that `gtk-query-immodules-3.0` writes, and upstream's install step skips writing it under
  `DESTDIR`, the staging directory a package build installs into. Built in, the modules need no
  cache. The one loadable module in the tree, [fcitx5-gtk](#port-fcitx5-gtk)'s, writes the cache
  itself.
- `-Dinstalled_tests=false`, `-Ddemos=false`, `-Dexamples=false` — Install no test programs, and
  build neither `gtk3-demo`, `gtk3-widget-factory` nor the examples. The demos and examples are on
  by default upstream.

## Patches

The patch is KDOS's own; GTK 3.24.52 does not have it.

`settings-portal-gtk-modules.patch` — Makes GDK's Wayland backend open the `org.gtk.Settings`
service even when it uses the Settings portal. Both are services a GTK program reads its
desktop settings from over D-Bus, the message bus that desktop programs use to call each other.

On Wayland GDK reads `gtk-modules` and `gtk-fontconfig-timestamp` only from the
`org.gtk.Settings` service that [kde-gtk-config](#port-kde-gtk-config)'s kded module serves. The
Settings portal carries neither.

Unpatched, `init_settings()` opens that service only when it does not use the Settings portal.
It uses the portal when two things hold. The first is that `GTK_USE_PORTAL` is `1`, which every
KDOS login exports, or that the program runs in a sandbox. The second is that the portal returns
any `org.gnome.*` key, which [xdg-desktop-portal-gtk](#port-xdg-desktop-portal-gtk) does.

A GTK 3 program would then load no `colorreload-gtk-module` and keep its colours through every
colour-scheme change. The patch opens the service first, whichever source then serves the other
settings.
