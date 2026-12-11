## About

KWindowSystem is the KDE Frameworks library through which a Qt program asks the windowing system
about its windows. The windowing system is the software that puts windows on the screen; in KDOS
that is Wayland, with X11 for programs that run under Xwayland. Through the library a program can
activate a window and learn about the stacking order and the virtual desktops. On Wayland it also
handles the `xdg-activation` token, which one program hands another so the window it opens may
take focus.

Its X11 and Wayland halves are plugins, loaded for the platform the program runs on.
[kio](#port-kio) and many KDE applications link it.

## Flags

- `-D KWINDOWSYSTEM_WAYLAND=ON` — Build the Wayland platform plugin. It is upstream's default.
  When it is on, the configure step requires [qt6-qtwayland](#port-qt6-qtwayland),
  [wayland-protocols](#port-wayland-protocols),
  [plasma-wayland-protocols](#port-plasma-wayland-protocols) and `xkbcommon`. It looks up the last
  of these through pkg-config with no switch, so [libxkbcommon](#port-libxkbcommon) and
  [pkgconf](#port-pkgconf) are in `depends`.
- `-D KWINDOWSYSTEM_X11=ON` — Build the X11 platform plugin, used by a KDE program that runs under
  Xwayland, the X server inside the Wayland session. It is upstream's default and requires
  [libX11](#port-libX11), [libXfixes](#port-libXfixes) and the xcb keysyms and ICCCM utility
  libraries ([xcb-util-keysyms](#port-xcb-util-keysyms), [xcb-util-wm](#port-xcb-util-wm)). Every
  toolkit in the tree keeps both backends (see
  [Toolkits, Wayland and X11](../../../../docs/kdos/02-user-guide/applications.md#toolkits-wayland-and-x11)).
- `-D KWINDOWSYSTEM_QML=ON` — Build the QML module, `org.kde.kwindowsystem`, for Qt Quick
  programs. It is upstream's default and needs [qt6-qtdeclarative](#port-qt6-qtdeclarative).
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the library's messages translated into one language, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. KDOS passes the switch
  because the strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
