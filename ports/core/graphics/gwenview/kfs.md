## About

Gwenview is KDE's image viewer and browser. It opens a single picture or a folder of them. It
offers zoom, rotation, cropping and red-eye removal, slideshows, a side-by-side compare mode, raw
camera files, annotation and an importer for cameras and memory cards. The port builds it on Qt 6
and the KDE Frameworks.

## Flags

- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON`, `-D KDE_INSTALL_LIBDIR=lib` — Set where the files are
  installed. This is the install layout every KDE application here shares (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image
  is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D GWENVIEW_SEMANTICINFO_BACKEND=Baloo` — Keeps ratings, tags and comments through
  [baloo](#port-baloo). This is the default of upstream, the Gwenview project itself. When Baloo
  is not found, upstream drops to the `None` backend with a status message, not an error.
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` makes it stop configure instead. Configure is the
  step that checks what is installed before anything is compiled.
- `-D GWENVIEW_IMAGEANNOTATOR=ON` — Builds the annotation tool, through
  [kimageannotator](#port-kimageannotator). Upstream's default, which already requires the
  library.
- `-D WITHOUT_X11=OFF` — Builds the X11 integration, upstream's default. Gwenview uses it when
  it runs as an X11 client under Xwayland. `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON` requires libX11
  for it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_CFitsio=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_TIFF=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON` — Turn optional finds into required ones, so a missing
  library stops configure instead of building a Gwenview without it (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
  The five are the Baloo backend, raw decoding through [libkdcraw](#port-libkdcraw), the FITS
  loader through [cfitsio](#port-cfitsio), libtiff, and libX11. Gwenview links libtiff only to
  silence libtiff's log messages.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — Requires [purpose](#port-purpose) for the Share
  menu, which sends pictures to other applications, to KDE Connect and over Bluetooth. Upstream
  looks for Purpose as an optional component and drops the menu without it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON` — Requires
  [plasma-activities](#port-plasma-activities). Gwenview reports the pictures it opens through
  it, so they appear in the session's recent files. Upstream looks for it as optional and leaves the
  reporting out without it.

## Notes

`kdoctools_install()` builds the handbook in every translated language the tarball carries. The
recipe does not remove the translated handbooks. `kpkg`'s language rule does.

A desktop entry is the `.desktop` file that puts an application in the menu. KAboutData, the
KDE class in which a program describes itself, gives Gwenview the desktop file name
`org.kde.gwenview`, which is also its Wayland app_id, the name its windows report to the desktop.
The port replaces upstream's entry with one that has `StartupWMClass=org.kde.gwenview` and has no
`inode/directory` in `MimeType=`, the key that lists the file types an application opens. If
Gwenview claimed `inode/directory`, a folder could open in it instead of the file manager. The
hicolor PNG icons the entry names are upstream's.

`slidecontainer-reentrant-anim.patch` concerns the sliding bars: Crop, Red Eye Reduction and the
others. It keeps a bar from deleting its slide animation while the animation is updating. Without
the patch, a bar whose content changes height mid-slide crashes Gwenview. The Crop bar does this
when it is opened again after a crop.
