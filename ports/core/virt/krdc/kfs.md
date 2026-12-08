## About

KRDC is KDE's remote desktop client: a program that shows the screen of another machine in a
window and lets you control it. It speaks two protocols:

- VNC, through [libvncserver](#port-libvncserver)'s client library;
- RDP, through FreeRDP 3 ([freerdp](#port-freerdp)).

KRDC keeps bookmarks of the machines you connect to. It finds VNC and RDP servers on the local
network over DNS-SD, the way services announce themselves through DNS, with
[kdnssd](#port-kdnssd). It can also reach a VNC server through an SSH tunnel. Saved passwords go
to the Secret Service, the desktop interface for storing passwords, through
[qtkeychain](#port-qtkeychain).

## Flags

- `-D WITH_VNC=ON` — With `-D WITH_RDP=ON`: the two protocols. Both are on by default upstream,
  and each then makes its library a requirement. They are named so that a default that changes
  cannot turn either off.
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

The desktop entry claims `x-scheme-handler/vnc` and `x-scheme-handler/rdp`, the handlers for
`vnc:` and `rdp:` links, and Remmina claims them too. The desktop's mimeapps table,
`/usr/share/kdos/xdg/kde-mimeapps.list`, opens both kinds of link in Remmina. KRDC is therefore
started from its menu entry or with an address on its command line.
