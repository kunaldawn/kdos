## About

Plasma System Monitor shows graphs of the machine and its processes. The values come from
[ksystemstats](#port-ksystemstats). Meta+Esc opens it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Kirigami=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6QuickCharts=ON`
  — The window is made of both, but a build without them succeeds.

## Notes

- **KDOS's page order** is in `/usr/share/kdos/xdg/systemmonitorrc`. It opens the Overview of
  [ksystemstats-kdos](#port-ksystemstats-kdos) and hides upstream's, which warns about missing
  sensors on a virtual machine.
- **The Applications page** groups processes by cgroup. That one box is one application there is the
  work of [libksysguard](#port-libksysguard)'s patches.
- **`kiosk-get-new.patch`** hides two menu entries that still offer downloads although `ghns=false`
  turns them off.
- **python3** is in `depends` for a script that updates older settings at login.
