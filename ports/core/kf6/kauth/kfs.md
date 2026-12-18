## About

KAuth lets a KDE program run one action as root, the administrator account, without running as
root itself. It works in three steps:

1. The program asks for a named action.
2. polkit, the service that decides who may do privileged things, decides whether the user may
   perform it.
3. A small helper program, started on the system bus, performs it and reports back.

`kauth-policy-gen` writes the polkit policy file for a program's actions at build time.

In KDOS, [ktexteditor](#port-ktexteditor) saves files the user does not own through KAuth, and so
do the system settings pages that change machine configuration.

## Flags

- `-D KAUTH_BACKEND_NAME=PolkitQt6-1` — Builds the polkit backend, through
  [polkit-qt6](#port-polkit-qt6). Left unset, upstream picks polkit only when the configure step
  finds it, and otherwise builds the `FAKE` backend, which refuses every action, with no error.
  Named, a missing polkit-qt6 still falls back to `FAKE`, with a warning. That is why `build.sh`
  checks after the install that `kauth_backend_plugin.so` is in the package and fails the build if
  it is not.
- `-D KAUTH_HELPER_BACKEND_NAME=DBus` — Builds the helper side over D-Bus, the message bus
  programs use to call one another. The helper is a system-bus service started by D-Bus activation
  for each action, which means the bus starts it when a message arrives for it. This is the only
  helper backend upstream has on Linux.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the Qt translation catalogues under `poqm/`.
  Without the switch, `ecm_install_po_files_as_qm()` would compile them into `.qm` files, the
  format Qt loads translations from. The strings in the source are English, and the package-wide
  English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The polkit backend requires [kwindowsystem](#port-kwindowsystem). That library passes the asking
window to the polkit agent, the program that shows the authentication dialog, so the dialog opens
over that window.
