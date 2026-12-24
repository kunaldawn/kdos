## About

KIO is KDE's network-transparent file access. A program that uses it opens a file on a remote
server the same way it opens one on the local disk. KIO offers one job API for every kind of
location, and a separate worker process handles each URL scheme, the part of an address before
the colon.

KIO itself carries the workers for local files, FTP, HTTP and WebDAV, the trash and `help:`.
[kio-extras](#port-kio-extras) adds SFTP, SMB, archives and the rest.

The package also provides:

- the file open and save dialogs;
- the file properties dialog;
- the "Open With" machinery of KDE applications;
- the `kiod6` daemon, a program that runs in the background;
- the `ktrash6` command.

[dolphin](#port-dolphin), [kate](#port-kate), [okular](#port-okular) and many KDE applications in
the tree link it.

## Flags

- `-D WITH_X11=ON`, `-D WITH_WAYLAND=ON` — Build the X11 and Wayland integration. When KIO starts
  an application, or hands files to one from "Open With" over D-Bus, the message bus that desktop
  programs talk across, it passes on the X11 startup identifier or the Wayland `xdg-activation`
  token. With that, the application's window may take focus. Both are upstream's defaults on
  Linux, and every toolkit in the tree keeps both backends (see
  [Toolkits, Wayland and X11](../../../../docs/kdos/02-user-guide/applications.md#toolkits-wayland-and-x11)).
- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no plugin that shows the file widgets in Qt Designer, Qt's
  graphical form editor. Upstream builds one by default.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`, the files
  that hold the translations. Without the switch, `ki18n_install()` would compile them into `.mo`
  files. KDOS passes it because the strings in the source are English, and the package-wide
  English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch does not reach
  `kdoctools_install()`, which still builds the translated handbooks of the workers. The same
  rule removes them from the package.

## Patches

`kiod6-desktop-exec-path.patch` sets the `Exec=` line of `org.kde.kiod6.desktop` to
`/usr/lib/libexec/kf6/kiod6`. That file is the daemon's desktop entry, and its `Exec=` line names
the program to start. The daemon is installed at that path, in a directory that is not one of the
`PATH` directories the system searches for a bare program name. A bare `Exec=kiod6` therefore
names a program nothing can start, and the image's
[entrycheck](../../../../testing/entrycheck.py) gate refuses a desktop entry whose program does
not resolve. The patch is KDOS's own; no upstream merge request holds it.

`places-size-hint.patch` changes how `KFilePlacesView::sizeHint()` works out the width the places
list asks for. It makes the function measure a row the way the delegate, the object that paints
each row, paints it. That means the delegate's own icon size, not `PM_SmallIconSize`, with the
icon, text and eject areas and their margins, the widest group header, the frame and the vertical
scroll bar. A dock takes the hint as its first width. With a hint short of the painted row,
Dolphin's Places panel opens too narrow for *Recent Locations*, which ends in an ellipsis. This
happens on a launch with no saved `dolphinstaterc`. The file dialogs' places list sizes from the
same hint. It is to be offered upstream.

## Notes

Two of KIO's dependencies are optional upstream and used when the configure step finds them:

- [kdoctools](#port-kdoctools), for the `help:` worker and the handbooks;
- [acl](#port-acl), for access control lists in the copy jobs and the properties dialog.

Both are in `depends`, the recipe's list of the ports this one needs, so both are built in.

[kwallet](#port-kwallet) is also optional and in `depends`. `kpasswdserver` is the `kiod6` module
that answers workers' password requests, and kwallet is where it keeps the passwords a user asks
it to remember.

[switcheroo-control](#port-switcheroo-control) is a run-time dependency, needed when KIO runs.
KIO asks it over D-Bus whether the machine has a second GPU. An application whose desktop entry
asks for the discrete one can then be started on it.

[kded](#port-kded) is a run-time dependency too, as upstream's configure reports. Two of KIO's
modules, `trashdirnotify` and `remotedirnotify`, run inside `kded6` and tell open views when the
trash or `remote:/` changes. `trashdirnotify` watches the trash directories themselves, on the
home filesystem and on every mounted device. Without the daemon, a Dolphin window on the trash
does not update when a program outside KIO, a GTK one for instance, moves a file there.
