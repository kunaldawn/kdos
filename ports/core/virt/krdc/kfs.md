## About

KRDC is KDE's remote desktop client: a program that shows the screen of another machine in a
window and lets you control it. It speaks three protocols:

- VNC, through [libvncserver](#port-libvncserver)'s client library;
- RDP, through FreeRDP 3 ([freerdp](#port-freerdp));
- SPICE, the protocol of QEMU's virtual displays, through [spice-gtk](#port-spice-gtk)'s GLib
  client library.

KRDC keeps bookmarks of the machines you connect to. It finds VNC and RDP servers on the local
network over DNS-SD, the way services announce themselves through DNS, with
[kdnssd](#port-kdnssd). It can also reach a VNC server through an SSH tunnel. Saved passwords go
to the Secret Service, the desktop interface for storing passwords, through
[qtkeychain](#port-qtkeychain).

## Flags

- `-D WITH_VNC=ON` — With `-D WITH_RDP=ON` and `-D WITH_SPICE=ON`: the three protocols. All three
  are on by default upstream, and each then makes its library a requirement. SPICE takes
  `spice-client-glib-2.0` and [glib](#port-glib). They are named so that a default that changes
  cannot turn any of them off.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibSSH=ON` — The SSH tunnel for VNC connections, through
  [libssh](#port-libssh). Upstream looks for the library as optional and leaves the tunnel out
  without it. Made required, a missing library stops the configure instead.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WaylandClient=ON` — Wayland support in the viewer. With it,
  KRDC asks the compositor through the keyboard-shortcuts-inhibit protocol to pass Alt+Tab and the
  other desktop chords to the remote machine while its window has focus. Upstream looks for
  [qt6-qtwayland](#port-qt6-qtwayland) as optional and compiles the code out without it. The protocol
  code is generated at build time with `wayland-scanner`, from [wayland](#port-wayland).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — The handbook, through
  [kdoctools](#port-kdoctools), which upstream looks for as optional.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON` — Install `org.kde.krdc-mime.xml`, which
  defines the file type `application/x-krdc` for `*.rdp` connection files. Upstream installs it
  only when it finds [shared-mime-info](#port-shared-mime-info), and the desktop entry claims the
  type either way. Without the definition the claim names a type that does not exist, and `.rdp`
  files do not open in KRDC.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Screen=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Solid=ON` and `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6DBus=ON`: the
  RDP plugin's parts. It lays out the remote monitors from [libkscreen](#port-libkscreen), shares
  removable drives with the remote session through [solid](#port-solid), and talks D-Bus.
  Upstream looks for each as optional and builds the plugin without it. Made required, a missing
  one stops the configure instead.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` is KDOS's own. The desktop entry is the `.desktop` file that gives a program its
menu entry, and the patch changes its `StartupWMClass` from `krdc` to `org.kde.krdc`. That is the
Wayland app_id, the name a window carries on Wayland, which KAboutData gives KRDC's window from
the entry's own desktop file name. [dolphin](#port-dolphin), [ark](#port-ark) and other KDE
applications whose class is not their app_id carry the same change.

Plasma's task manager matches a window to its entry by the app_id as well as by
`StartupWMClass`, so the launcher and the running window agree either way. The class matters to
anything that reads `StartupWMClass` alone.

## Notes

Network discovery needs avahi-daemon running. Without it the browser lists nothing, and
connections by address still work.

The desktop entry claims `x-scheme-handler/vnc`, `x-scheme-handler/rdp` and
`x-scheme-handler/spice`, the handlers for `vnc:`, `rdp:` and `spice:` links, and Remmina claims
them too. It also claims `application/x-virt-viewer`, the `.vv` connection file a virtual machine
manager hands out. The desktop's mimeapps table, `/usr/share/kdos/xdg/kde-mimeapps.list`, opens
the three kinds of link in Remmina. KRDC is therefore started from its menu entry, with an
address on its command line, or by opening a `.vv` file.

The RDP plugin links [krb5](#port-krb5) when pkg-config finds it, to keep the configured Kerberos
domain-to-realm mappings for RDP logins. FreeRDP depends on krb5, so it is always there.
