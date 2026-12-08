## About

Plasma System Monitor is the desktop's resource monitor. It has editable pages of sensor faces
(line and bar charts, gauges, tables) for CPU, memory, disks, network and GPUs, a History page
and the process table. Each face can be exported to the panel or desktop as a widget.

The sensors come from the [ksystemstats](#port-ksystemstats) daemon over D-Bus, read through
[libksysguard](#port-libksysguard), which also kills and renices processes through its KAuth
helper. To renice a process is to change its scheduling priority.

Meta+Esc opens the program: the install puts a copy of the desktop entry under
`/usr/share/kglobalaccel`, whose `X-KDE-Shortcuts` the global shortcut daemon reads.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Kirigami=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6QuickCharts=ON`: make [kirigami](#port-kirigami) and
  [kquickcharts](#port-kquickcharts) required at build time. Upstream looks for them only as
  run-time dependencies, and a build without them succeeds. The whole interface is Kirigami QML
  and every chart face is a QuickCharts item, so both are required here and their absence stops
  the configure.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The Applications page, and the Applications table on the Overview page, group processes by the
cgroup each application was started in. A cgroup, or control group, is a named set of processes
that the kernel tracks together. The grouping comes from [libksysguard](#port-libksysguard)'s
application model. Its KDOS patches root the model at the login's cgroup and count a box's
container processes with its scope, so each running box is one application.

The KDOS defaults for the sidebar are in `/usr/share/kdos/xdg/systemmonitorrc`:

- `startPage=kdos-overview.page` — the window opens on KDOS's Overview, from
  [ksystemstats-kdos](#port-ksystemstats-kdos), whose sensors exist on every machine.
- `pageOrder` — `kdos-overview.page`, `kdos.page` (each box's use, energy and the two A/B slots),
  `applications.page`, `history.page`, `processes.page`, `overview.page`. `pageOrder` only sorts;
  a page left out of it is still shown, after the listed ones.
- `hiddenPages=overview.page` — takes upstream's Overview off the sidebar. It asks for per-disk
  and GPU sensors that the live medium, a virtual machine or an unreadable graphics card lack, and
  there it opens under a "missing some sensors" banner.

The file is `systemmonitorrc`, the name the program's `.kcfg` gives, and it is read through
`XDG_CONFIG_DIRS`, so a person's own `~/.config/systemmonitorrc` overrides it.

The "Get New Pages…", "Get New Presets…" and "Get New Display Styles…" actions are KNewStuff
downloads (`plasma-systemmonitor.knsrc`, `systemmonitor-presets.knsrc` and
`systemmonitor-faces.knsrc`). KDOS turns KNewStuff off with `ghns=false` under
`[KDE Action Restrictions]` in `/usr/share/kdos/xdg/kdeglobals`. KNewStuff's QML action is then
disabled and hidden.

Two entries that open the download do not follow that action. The File menu's "Get New Pages…"
calls the download dialog directly and stays visible, doing nothing when clicked. The sidebar's
context menu shows the action greyed out. `kiosk-get-new.patch` makes both entries take the
visibility KNewStuff's own kiosk check gives, and collapses the hidden context-menu row to no
height. The menus then offer none of the downloads and nothing is fetched.

[ksystemstats](#port-ksystemstats) is in `depends` for run time. The configure only looks for its
program, and reports it missing in a build root without it. The session bus starts it on the first
sensor request.

[python3](#port-python3) is in `depends` for `plasma-systemmonitor-replace-vmpss.py`. This is the
`kconf_update` script that rewrites an older configuration's memory column, and `kconf_update`
runs it once per account.
