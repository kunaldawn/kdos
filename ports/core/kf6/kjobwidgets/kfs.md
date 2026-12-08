## About

KJobWidgets shows the progress of a `KJob`, KDE's name for a long task such as a copy, a download
or a burn. It can show the progress in two places:

- as a widget or dialog in the program's own window;
- as an entry in the desktop's job tracker. In a Plasma session that is the progress list of
  Plasma's notifications, which the library reaches over D-Bus, the message bus that desktop
  programs talk across.

[kio](#port-kio)'s file operations report through it, and so do [k3b](#port-k3b),
[kdevelop](#port-kdevelop) and the PIM applications.

## Flags

- `-D BUILD_PYTHON_BINDINGS=OFF` — Build no Python bindings, the layer that lets Python code call
  the library. Upstream's default is on, and the configure step then requires Shiboken6 and
  PySide6, which this port's `depends` does not name.
- `-D WITH_X11=ON` — Build the X11 code. It keeps the user's X timestamp on a progress dialog for
  a program that runs under Xwayland, so the dialog may take focus. It is upstream's default and
  needs only Qt's private X11 header, from [qt6-qtbase](#port-qt6-qtbase).
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`, the
  files that hold the translations. Without the switch, `ecm_install_po_files_as_qm()` would
  compile them into `.qm` files. KDOS passes it because the strings in the source are English,
  and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch also skips upstream's `en`
  catalogue, which holds only English plural forms. A remaining time therefore reads as the
  source spells it, `2 hour(s)`.
