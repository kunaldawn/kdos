## About

Plasma Workspace is most of a Plasma session: `plasmashell`, the programs that start and end the
session, KRunner, notifications, the clipboard and many settings pages.

## Flags

- `-D WITH_X11=ON` — `ksmserver`, which every session runs, is built only with it.
- `-D INSTALL_SDDM_WAYLAND_SESSION=ON` — [sddm](#port-sddm)'s greeter runs on `kwin_wayland`; there is
  no X server for another.
- `-D GLIBC_LOCALE_GEN=OFF` — musl has no `locale-gen` to run.
- `-D GLIBC_LOCALE=OFF` — offer every region Qt knows, not only the few musl-locales installs.
- `-D BUILD_GEOTIMEZONED=OFF` — leave out the module that sends the machine's address to a web service.

## Notes

`build.sh` builds two generated headers first, because a parallel build can otherwise stop on a
missing one
([plasma-workspace#132](https://invent.kde.org/plasma/plasma-workspace/-/issues/132)).

It removes the systemd units. `startkderc`'s `systemdBoot=false` makes the session start without them,
and [kded-kdos](#port-kded-kdos) restarts plasmashell in their place.

It deletes the `oom_notifier` module, which watches systemd and would never report anything.
[kdos-oomd](#port-kdos-oomd) and [kdos-notice](#port-kdos-notice) do that work.

It links `applications.menu` to Plasma's menu. Without the link a program started outside the session,
by `sudo` for example, finds no applications.

`osk-draws-keyboard.patch` and `sandbox-badge.patch` have a second half in
[plasma-desktop](#port-plasma-desktop). Move them together.

The configure does not check for the run-time ports in `depends`, such as
[milou](#port-milou), [kde-cli-tools](#port-kde-cli-tools) and
[kactivitymanagerd](#port-kactivitymanagerd). Keep them.
