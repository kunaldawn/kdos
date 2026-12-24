## About

`ksystemstats-kdos` adds KDOS's own figures to System Monitor and to the meters in the panel. The
figures cover boxes, energy use by application and the system slots. A box is a container that
one application, or one working environment, runs in. A slot is one of the two root filesystems
on an installed disk.

ksystemstats is the Plasma service that collects readings for System Monitor. Each reading is
called a sensor. This port installs three things System Monitor reads:

- a ksystemstats sensor plugin, `/usr/lib/qt6/plugins/ksystemstats/ksystemstats_plugin_kdos.so`,
  which supplies the sensors;
- a sensor face, KDOS Meters (`org.kdos.meters` under `/usr/share/ksysguard/sensorfaces`), which
  is the widget that draws them;
- two System Monitor pages: the KDOS page, `/usr/share/plasma-systemmonitor/kdos.page`, and the
  Overview page System Monitor opens on, `kdos-overview.page`.

The plugin publishes one container, `kdos`. A container here is a named group of sensors:

| Sensors | What they read |
|---|---|
| `kdos/box/<box>/{name,icon,cpu,memory,memoryLimit,ioRead,ioWrite,processes,energy}` | Each box's cgroup scope, `app-kdos-<box>-<n>.scope`, a stopped box's too while its scope is kept, in a login's `delegated` subtree or under `user@<uid>.service/app.slice`, or, for a box with none, its processes: the session's uid's, in a mount namespace other than the plugin's, with `KDOS_BOX=<box>` in their environment; the name and icon of the launcher whose `X-KDOS-Box` names the box |
| `kdos/box/all/{boxes,cpu,memory,ioRead,ioWrite,processes}` | The same, summed over every box; `boxes` counts only the boxes with a process in them |
| `kdos/energy/<app>[@<box>]/{name,app,box,impact,cpuTime,gpu}` and `kdos/energy/all/…` | kdos-energyd's `report-json` on `/run/kdos-energyd.sock` |
| `kdos/slot/{status,running,runningVersion,runningState,other,otherVersion,otherState,next,trial,attempts}` | `/run/kdos/bootstate.json`, the copy of `kdos-bootctl status --json` every user may read; with none, the live medium (`/` an overlay in `/proc/mounts`) or one root, said as which, and `/etc/os-release`'s `VERSION_ID` as the running version |
| `kdos/look/phosphor` | kwinrc `[Plugins] kdos_crtEnabled`, 1 while Phosphor mode is on |
| `kdos/look/phosphorState` | The same as "On" or "Off", for the KDOS page's System card |

**KDOS Meters** draws one row per sensor. A row holds the sensor's name, a sparkline (a small
line chart of recent values) in the accent colour, and the figure in the monospace face. While
`kdos/look/phosphor` reads 1, the rows sit over a faint scanline ground. A text sensor has no
sparkline, and its text wraps after the name.

In a horizontal panel a meter's sensors stand side by side. A download or read figure is marked ↓
and an upload or write figure ↑. The sparklines get only the room the panel's other applets
leave, down to none, before any figure narrows.

A meter can also give up its place in a narrow panel. When its `stepOutBelow` setting is above 0,
the meter shrinks to one pixel and draws nothing while its panel is narrower than that many grid
units of logical width, so the task manager keeps its launchers' size. The KDOS desk sets this on
its network meter. The width is read again whenever the panel is resized, and so is the setting,
from the applet's configuration. The face's property map follows that configuration only when the
applet reloads it, so a value written after the face loaded takes effect at the next change of
panel width.

Opened from a panel, the face is a popup chart whose sparklines share the popup's height.

The face's `sensorPattern` setting makes it follow every sensor whose id matches a regular
expression, as sensors come and go. This is how the KDOS page gives each box and each application
a row of its own.

**The pages.** The KDOS page has four parts:

- Overview: this machine, all boxes, the system;
- Boxes: CPU, memory and disk per box;
- Energy: impact per application and the ledger;
- Slots: the running slot and the other one.

`kdos-overview.page` is upstream's Overview with only the sensors every machine has: the disk and
network totals, and a KDOS Meters face following `gpu/gpu<n>/usage` for the graphics cards. The
stock page's per-disk, per-interface and GPU sensors would put a "missing some sensors" banner
over it on the live medium and in a virtual machine.

## Flags
- `-S "$PORT_SRC"` — Tells CMake that the sources are the port's own directory. A port of KDOS's
  own has no tarball to unpack, and the build tree is made in the empty `$SRC`.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the plugin into Qt's own plugin directory,
  `/usr/lib/qt6/plugins`. That is where ksystemstats looks for `ksystemstats/`.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The QtTest suite in `tests/` is run
  by `make plasmatest` in the development container, not by the image build.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix (the directory everything installs under) and its library directory, and
  ask for an optimised build. Without the second flag ECM, KDE's set of CMake modules, would put
  libraries under `lib64`.

## Notes

The plugin is built against libksysguard's `SensorPlugin`, which has no stable API. That means
the interface may change between releases, so the plugin must be rebuilt, and its tests rerun,
whenever Plasma moves to a new minor release.

**Sensor paths and titles.** ksystemstats splits a sensor path at its first and last `/`. The
object of `kdos/box/www/cpu` is therefore `box/www`, and the sensor tree shows KDOS ▸ Boxes ▸ Box
www. A tree node takes its title only from an object at its exact path. The plugin adds two
objects with no sensors, `box` and `energy`, which title the `kdos/box` and `kdos/energy` nodes;
without them the sensor picker names those groups by their raw paths.

A box name or an application name never carries a `/` into a path. A scope whose unescaped name
holds one, or a `KDOS_BOX` value that does, is not taken for a box. An energy row's id keeps only
letters, digits, `.`, `_`, `-` and `@`.

**A box with a scope.** A cgroup (control group) is the kernel's way of grouping processes so
that it can count and limit what they use together. A box's scope is a cgroup of its own. Its
figures are that scope's own `cpu.stat`, `memory.current`, `io.stat` and `pids.current`.
cgroup v2 counts every descendant in them, so podman's `libpod-<id>` and conmon children are
inside the totals without the plugin walking them. A limit is enforced per cgroup and not summed,
and podman puts a box's `--memory` on its `libpod-<id>` child with the scope left at `max`, so
`memoryLimit` is the tightest finite `memory.max` of the scope and its `libpod-*` children; a
limit on another child, such as the D-Bus proxy's, holds only that child. Only scopes the
session's own uid owns are read: another user's boxes are theirs.

A box's scopes are merged by `kdosReadBoxScopes`, and only those that hold a process count while
one does: a scope whose `cgroup.events` says `populated 0` has no process anywhere below it. An
empty scope left at `max` beside a box made again would otherwise make the merged limit
unlimited, because one `max` among the scopes leaves the box unlimited. A box whose every scope
is empty is a stopped box, and its newest scope is read alone: the largest `<n>` of
`app-kdos-<box>-<n>.scope`, which kdos-appbox names by the time it made it. Merged instead, the
stopped box's counters would jump by every old scope's lifetime totals, one sample of full CPU and
a huge disk rate. A stopped box holds no limit while nothing runs: podman removes the
`libpod-<id>` child that carries it when the box stops. Its `memory`, `memoryLimit` and
`processes` therefore read 0 until it runs again, and only its processor and disk counters carry
on. The box stays listed, but `kdos/box/all/boxes` counts only the boxes whose scope, or whose
processes, still hold a process. A scope with no `cgroup.events` counts as holding processes.

**A box without one.** Only a pack box created in a login the user owns has a scope. A store box,
and a pack box created anywhere else, runs in a cgroup `crun` names by its container's ID, or in
its caller's. Such a box is found by its processes instead (`kdosBoxesByProcess`).
`kdos-appbox` sets `KDOS_BOX` in every box's container and podman passes it to every exec. A
mount namespace is a process's own view of which filesystems are mounted; the mount namespace
test keeps out a host program that inherited the variable from a `kdos-box enter` shell.

The figures of such a box are its processes' sums:

- `utime`, `stime`, `cutime` and `cstime` from `/proc/<pid>/stat`, so a child reaped inside the
  box (one that exited and was collected by its parent) keeps its time in the sum;
- `Pss` from `smaps_rollup`, which does not count a page shared between two of its processes
  twice, or the resident set from `statm` where that file cannot be read;
- `read_bytes` and `write_bytes` from `/proc/<pid>/io`;
- a `memoryLimit` of 0.

A box with a scope is never counted twice: its name is passed to the process walk to skip. See
[known gaps](../../../docs/kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).

**Energy sensors.** ksystemstats starts when its first client asks for sensors, and an
application's energy sensors exist only once a report has named them. The plugin therefore reads
the first report before ksystemstats answers anyone, waiting at most a second. After that it asks
kdos-energyd every ten seconds while an energy sensor is watched and every minute while none is,
so a page opened later still finds the applications. The ledger is root's and wheel's alone; for
anyone else the status sensor says so and no application sensors exist.

**Why the pages use KDOS Meters.** A pattern in a face's sensor list is resolved once, when the
face loads, so a box started later would never be shown by a stock face. KDOS Meters matches its
`sensorPattern` against the live sensor tree instead. That is why the KDOS page's per-box and
per-application faces are KDOS Meters with an empty sensor list.
