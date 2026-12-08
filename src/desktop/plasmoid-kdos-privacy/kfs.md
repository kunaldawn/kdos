## About

`plasmoid-kdos-privacy` is the Privacy Lamps applet, `org.kdos.privacy`. It tells you when
something is listening or watching. It is a compiled Plasma applet that sits in the system tray.

The applet shows three lamps: microphone, camera and screen. A lamp is shown only while something
is capturing what it stands for, and it names what is capturing: "Firefox in box www". A
[box](../../../docs/kdos/06-reference/glossary.md#box) is the container an application runs in.

In the tray the applet behaves like this:

- A click on a lamp mutes every microphone capture (or unmutes them, when all already are), or
  stops every camera or screen capture that can be stopped.
- The middle button, or **Show What Is Capturing** in its menu, opens the list, with a Mute or
  Stop button for each capture.
- While nothing captures, the applet is passive and the tray keeps it out of sight.

The applet does not find the captures itself. It reads them from a helper,
`kdos privacy --watch --json`, which kdos-tools provides. The helper prints one line of JSON, a
text format for structured data, as soon as it starts, and another each time a capture starts,
stops or is muted. The helper reads

- the streams of PipeWire, the sound and video server, for the microphone;
- the holders of `/dev/video*` and PipeWire's camera nodes, for the camera;
- KWin's screencast streams, for the screen, whether Spectacle or the desktop portal asked for
  them;
- each process's box. The box comes from an `app-kdos-<box>-<n>.scope` in the process's cgroup
  path. Where the process has none, it comes from the `KDOS_BOX=<box>` in its environment, when
  the process runs in a mount namespace other than the session's. That variable names a store
  box and a pack box alike.

The applet does not poll, which would mean asking again on a timer. It keeps the helper running
and starts it again when it exits, waiting longer each time the helper fails quickly.

Muting and stopping run `kdos privacy mute|unmute|stop <id>` for a capture the helper listed. The
applet offers only what the helper says can be done to that capture.

## Flags

- `-S "$PORT_SRC"` — Tells CMake where the source code is. Here that is the port's own directory,
  because a port of KDOS's own has no tarball to unpack. The build tree is made in `$SRC`, which
  is empty for such a port.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the applet into Qt's own plugin directory,
  `/usr/lib/qt6/plugins/plasma/applets`. That is where plasmashell looks for compiled applets.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The port does have tests: a QtTest
  suite in `tests/`, which drives a stand-in `kdos` from `tests/fake`. `make plasmatest` runs that
  suite in the development container; the image build does not.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix and library directory, and ask for an optimised build. The library
  directory is named because ECM (extra-cmake-modules, KDE's CMake helpers) would otherwise put
  libraries under `lib64`.

## Notes

The applet is `EnabledByDefault` with a notification-area category. That is what puts it in every
tray without a layout naming it.

Plasma has two indicators of its own. Its microphone indicator is plasma-pa's status item
`plasmashell_microphone`, and its camera indicator is the applet
`org.kde.plasma.cameraindicator`. They name the program but never its box. Each KDOS desk's tray
configuration (the `layout.js` of the desks in [kdos-plasma-look](#port-kdos-plasma-look))
therefore hides both, and only these lamps light.

The applet checks what comes back from the helper:

- An id from the helper goes back to it as one argument of its own. An id that starts with `-`
  would be read as an option, so the applet drops such an entry. Showing it would give a button
  that cannot work.
- A line of a version the applet does not know is ignored. A helper whose fields change meaning
  then leaves the lamps dark, which is better than lamps that are wrong.
- When the helper exits 2, the `kdos` installed has no `privacy` command. The tooltip says so and
  the applet does not start the helper again.
