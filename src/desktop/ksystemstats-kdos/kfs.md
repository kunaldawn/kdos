## About

`ksystemstats-kdos` adds KDOS's figures to System Monitor: a ksystemstats plugin with the `kdos/…`
sensors, the KDOS Meters face, the KDOS page and an Overview page. The sensors and settings are in
[System Monitor](../../../docs/kdos/04-programs/plasma-shell.md#system-monitor).

## Notes

- **Rebuild it, and run its tests, at every Plasma release.** libksysguard's `SensorPlugin` has no
  stable interface.
- **A group of sensors needs an object of its own to have a title.** That is why the plugin adds `box`
  and `energy`, which hold no sensors. Without them the sensor picker shows the raw paths.
- **No name may carry a `/` into a sensor path.** ksystemstats splits a path at its first and last `/`.
- **A box's memory limit is on its `libpod-*` child**, where podman puts it, and not on its scope. Read
  the tightest of the two.
- **Leave a box's empty scopes out.** An old scope with no process has no limit, and merged in, it would
  make the box unlimited. Its counters would also show as one burst of full CPU. With every scope empty,
  only the newest is read.
- **A box with no scope is found by `KDOS_BOX` in its processes' environment.** The process must also be
  in another mount namespace, or a host program started from a `kdos-box enter` shell would count.
- **The first energy report is read before the plugin answers anyone**, for at most a second. An
  application's sensors exist only once a report has named it, and a page that asks for them earlier
  stays empty.
- **The KDOS page's box and application rows must be KDOS Meters with a `sensorPattern`.** A stock face
  resolves a pattern once, when it loads, and would never show a box started later.
- **The face reads `stepOutBelow` from the applet's configuration**, because its property map does not
  follow a value written after it loaded.
- **`kdos-overview.page` names only sensors that every machine has.** One that is missing puts a banner
  over the page.
