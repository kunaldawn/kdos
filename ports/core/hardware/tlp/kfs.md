## About

TLP manages power on a laptop, and it is written in shell. It reads the settings in
`/etc/tlp.conf` and `/etc/tlp.d/` and writes them into `/sys`, the directory through which the
kernel exposes its devices and their settings. It does so at boot, on every change between mains
and battery, and around suspend. The settings cover:

- CPU and platform profiles;
- disk and PCIe power management;
- USB autosuspend;
- radio switching, which turns radios such as Wi-Fi and Bluetooth on and off;
- battery charge thresholds.

TLP is not a daemon, a program that stays running in the background. `55_tlp.sh` runs it once at
boot, and its udev rules run it on every power-source change. udev is the service that reacts to
hardware events, and a rule tells it what to run for one. `tlp-rdw` switches radios when a cable or
dock is connected, through a NetworkManager dispatcher script.

The power profiles Plasma shows are served by [tlp-pd](#port-tlp-pd), a second build of this
source that maps each profile to `tlp power-saver`, `tlp balanced` or `tlp performance`.

## Flags

- `TLP_WITH_SYSTEMD=0` — Install no systemd unit and no systemd sleep hook. KDOS has no systemd.
- `TLP_WITH_ELOGIND=1` — Install `49-tlp-sleep` into `TLP_ELOD`, the directory of hooks that
  [elogind](#port-elogind) runs before and after a suspend. The hook runs `tlp suspend` and
  `tlp resume`, which save and restore the radios' state and reapply the settings for the power
  source the machine wakes on. Without it, a machine that resumes on the other power source keeps
  the profile it went to sleep with.
- `TLP_ELOD=/usr/lib/elogind/system-sleep` — elogind's hook directory, which is `system-sleep`
  under the `libexecdir` that elogind's recipe sets. This is TLP's default, and it is named anyway
  so that the two recipes are seen to agree.
- `TLP_NO_INIT=1` — Install no SysV `/etc/init.d/tlp` boot script. KDOS's own `55_tlp.sh` runs
  TLP at boot.
- `TLP_SBIN=/usr/sbin` — With `TLP_BIN`, `TLP_TLIB`, `TLP_ULIB`, `TLP_CONFDIR` and
  `TLP_CONFDEF`: TLP's install paths. They are given on both `make` lines, because the first line
  substitutes them into the scripts and the second installs to them.

## Notes

`tlp-stat` decides whether [tlp-pd](#port-tlp-pd), tuned and power-profiles-daemon are running by
searching the output of `ps` for their command lines, which is all it can do without systemd.
procps cuts each line of `ps aux` to the terminal's width, so in an 80-column console, the serial
line or a narrow window, the Python interpreter's path fills what is left of the line, and
`tlp-stat -s` would report `tlp-pd = installed, not running` while `ksvc` runs it.
`ps-full-width.patch` reads `ps auxww`, which prints each command line whole.

The targets `install-tlp` and `install-rdw` with their manual pages are the whole package.
`install-pd` is left to [tlp-pd](#port-tlp-pd), which needs Python's GObject bindings from a later
phase. Both recipes carry `group = tlp`, so the version checker offers them as one bump.

The sleep hook runs after NetworkManager has taken its devices down and before it brings them
back. The order of a suspend is:

1. elogind emits `PrepareForSleep(true)`, the signal that tells programs a suspend is coming.
2. It waits for the delay inhibitor NetworkManager holds, a lock that lets a program hold the
   suspend back for a moment while it gets ready (NetworkManager is built
   `-Dsuspend_resume=elogind`).
3. It runs the `pre` hooks and suspends.
4. On waking, it runs the `post` hooks.
5. `PrepareForSleep(false)` wakes NetworkManager.

The radios TLP restores are therefore back before NetworkManager rescans. A hook cannot stop a
suspend; one that fails is a hook that did not run.

Charge thresholds have two possible owners on a Plasma desktop: TLP and PowerDevil's battery page.
On KDOS TLP owns them. polkit is the service that decides who may carry out an administrative
action, and KDOS's rules file for it, `/etc/polkit-1/rules.d/50-kdos.rules`, refuses PowerDevil's
two threshold writes to everyone. The reason is that TLP sets the thresholds from `/etc/tlp.d` at
boot and on every profile change, and would overwrite a limit set on the battery page. To change a
threshold, set it in `/etc/tlp.d`.
