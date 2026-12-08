## About

KGlobalAccel is the client side of KDE's global shortcuts, the key combinations that work whichever
window has the keyboard. A program registers its actions and their default key sequences with the
shortcut daemon over D-Bus, the message bus programs use to call each other. The daemon triggers
the action when the keys are pressed in any window.

The daemon itself is [kglobalacceld](#port-kglobalacceld), a Plasma module, to which
[kwin](#port-kwin) passes the key presses under Wayland. [kxmlgui](#port-kxmlgui)'s shortcut
editor, [kdeclarative](#port-kdeclarative)'s key sequence picker and [konsole](#port-konsole) use
this library.

## Flags

- `-D WITH_X11=ON` — Build the X11 code. It hands a shortcut's X timestamp on to a program that
  runs under Xwayland, the X server a Wayland desktop keeps for X11 programs, so the window the
  action raises may take focus. It is upstream's default and needs only Qt's private X11 header,
  from [qt6-qtbase](#port-qt6-qtbase). Every toolkit in the tree keeps both backends (see
  [Toolkits, Wayland and X11](../../../../docs/kdos/02-user-guide/applications.md#toolkits-wayland-and-x11)).
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's messages in one other language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file, the form Qt loads. The
  strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
