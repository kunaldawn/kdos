## About
[KDE Connect]{.idx} pairs this machine with a phone that runs the KDE Connect app, over the LAN or
Bluetooth. Once paired, it shares files and the clipboard, shows the phone's notifications,
controls media players either way, and reads and sends text messages.

The port installs:

- the daemon, a background program, and its plugins;
- the `kdeconnect-app` and `kdeconnect-sms` windows;
- `kdeconnect-indicator` for the panel tray;
- the `kdeconnect-cli` command.

Browsing the phone's files mounts them with [sshfs](#port-sshfs).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`; the image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_INSTALL_LIBEXECDIR=lib` — point the libexec directory, where a package puts helper
  programs, at `/usr/lib`. This release installs nothing there: `kdeconnectd`, the windows and the
  command all go to `/usr/bin`, so the switch changes nothing in the package.
- `-D WITH_X11=OFF` — leave out the X11 path. Its mousepad plugin needs libfakekey, which is not a
  port, so the plugin is built for Wayland alone, on [libei](#port-libei). That path asks the
  RemoteDesktop portal for an input connection. In the Plasma session
  [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde) answers with an EIS connection to KWin.
- `-D WITH_PULSEAUDIO=ON` — build the plugins that reach the sound server through
  [pulseaudio-qt](#port-pulseaudio-qt) and PipeWire's PulseAudio service. They are `pausemusic`,
  which pauses or mutes playback during a phone call, `findthisdevice`, which lets the phone make
  the machine play an alarm sound, and `systemvolume`, which lets the phone set the machine's
  volume. This is already upstream's default; the recipe states it explicitly.
- `-D BLUETOOTH_ENABLED=ON` — build the Bluetooth link provider on QtBluetooth from
  [qt6-qtconnectivity](#port-qt6-qtconnectivity), which reaches `bluetoothd` over D-Bus. The LAN
  provider is built either way. This is already upstream's default; the recipe states it
  explicitly.
- `-D LOOPBACK_ENABLED=OFF` — build no loopback link provider, which connects the daemon to
  itself. It is upstream's default.
- `-D INSTALL_UFW_APPLICATION_RULE=OFF` — install no application rule for the ufw firewall into
  `/etc/ufw/applications.d`; ufw is not a port.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6ModemManagerQt=ON` — stop the configure if
  [modemmanager-qt](#port-modemmanager-qt) is missing. Upstream builds the ModemManager telephony
  plugin only when it finds the library, and otherwise drops it without an error.

## Notes
Upstream installs its logo, `icons/app/sc-apps-kdeconnect.svg`, as the scalable hicolor icon
`kdeconnect`. hicolor is the fallback every icon theme shares, so the entries' icon resolves
whatever icon theme is chosen.

`build.sh` creates the empty `16x16`, `22x22` and `32x32` `status/` directories of the hicolor
theme, so the package lists them although this release installs no status icon. The 0.2 package
installs its status icons there, and a machine with one root slot updates in place with the `kpkg`
it was installed with, which stays 0.2's. That `kpkg` removes every directory an upgrade leaves out of
the package once it is empty, without asking whether another package lists it. These three are
[hicolor-icon-theme](#port-hicolor-icon-theme)'s, so without the listing the upgrade removes them
and `kpkg check --all` fails on hicolor-icon-theme on every machine with nothing else in them.
`testing/updatecompat.sh` fails a release candidate with such a directory (see
[Testing](../../../../docs/kdos/05-developer/testing.md#updatecompatsh)).

The three desktop entries, the files that put a program in the application menu, are KDOS's own,
written over upstream's. KAboutData names each window's Wayland app id from the reversed
organisation domain and the component name. Each entry's `StartupWMClass` repeats that id, so the
task manager can match the window to its entry. The indicator's entry carries upstream's
`NotShowIn=KDE;`. Under Plasma the KDE Connect plasmoid is the tray icon, and the indicator would
add a second one.

The virtual-monitor plugin lends the phone or tablet to this machine as an extra screen. It runs
`krdpserver` from [krdp](#port-krdp) when it is asked to. The build does not check for it, so krdp
is in `depends` to put the server on every machine that has KDE Connect.

The digitizer plugin turns a tablet's pen into a drawing tablet here. It installs a udev rule,
`40-kdeconnect-uinput.rules`, that tags `/dev/uinput` `uaccess`, so the user of the active session
may create the virtual pen device. The rule goes into the `udevdir` that `udev.pc` from
[eudev](#port-eudev) names, `/lib/udev`. Without `udev.pc` the configure falls back to
`/usr/lib/udev`, which is why eudev is in `depends`. The package carries the rule as
`lib/udev/rules.d/`, which is `/usr/lib/udev/rules.d` on the merged-`/usr` root.
