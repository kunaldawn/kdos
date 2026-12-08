## About

qBittorrent is a BitTorrent client, a program that downloads and shares files over the BitTorrent
protocol. It is built on Qt 6 and [libtorrent-rasterbar](#port-libtorrent-rasterbar), and has a
built-in web interface for remote control.

The port builds the source twice. The first build is the desktop client, `qbittorrent`. The second
has no GUI and is called `qbittorrent-nox`: it runs on a machine with no display and is driven
through its web interface.

## Flags

- `-D GUI=$_gui` — chooses which of the two programs a build produces. `build.sh` loops over `ON`
  and `OFF`, configuring into `build-gui-ON` and `build-gui-OFF`. With `GUI=ON` the build is the
  desktop client; with `GUI=OFF` it is `qbittorrent-nox`. The whole install is taken from the GUI
  build, and only the `qbittorrent-nox` binary and its manual page are added from the other.
- `-D WEBUI=ON` — builds the HTTP server for remote control into both programs. This is
  upstream's default, and it is `qbittorrent-nox`'s only interface.
- `-D STACKTRACE=OFF` — leaves out the crash handler that prints a backtrace, the list of
  function calls that led to the crash, to the terminal and into a dialog. On by default
  upstream.
- `-D TESTING=OFF` — leaves out the internal test suite, upstream's default.
- `-D SYSTEMD=OFF` — does not install the systemd service file for `qbittorrent-nox`; KDOS has no
  systemd (see [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).

## Notes

`build.sh` deletes every directory under `/usr/share/man` that is not a `man<N>` section. That
removes upstream's translated manual pages; kpkg's
[size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
removes the same directories from every package.

The recipe writes its own desktop entry, the file that puts the program in the application
launcher. qBittorrent sets its desktop file name to `org.qbittorrent.qBittorrent`, and that is
the Wayland app id, the name a window gives the desktop so it can be matched to its entry. The
recipe's entry names that id in `StartupWMClass`, where upstream's entry carries `qbittorrent`.

The entry claims `application/x-bittorrent`, the file type of a torrent file, and `magnet:`
links. [Transmission](#port-transmission)'s entry claims neither.
