## About

`kdos-settingsd` is the daemon (a background program) that changes the machine's name, clock, time
zone, locale and keyboard layouts when the desktop asks. It runs as root and serves three
interfaces on the system bus, the D-Bus message bus that programs use to call system services:
`org.freedesktop.hostname1`, `org.freedesktop.timedate1` and `org.freedesktop.locale1`. systemd
defined these three for those settings, and KDE calls them instead of writing files. A fourth,
`io.kdos.Dns1`, is KDOS's own and turns encrypted DNS on and off for the *Encrypted DNS* page.

Several parts of the desktop depend on them:

- The Date & Time page of System Settings saves through timedate1 and nothing else.
- plasma-setup uses all three.
- The SDDM greeter runs `kwin_wayland --locale1`, which takes the login screen's keyboard layout
  from locale1 and follows it when it changes.
- startplasma copies that layout into each session.
- The system monitor's OS sensors read hostname1.

KDOS has no systemd, so this daemon answers for them. It has every method and property that
systemd's three interfaces have, except hostname1's `Describe`, which nothing on the system calls.

Each setting is kept in the file the rest of the machine already reads:

| Setting | Kept in |
|---|---|
| static hostname | `/etc/hostname`, set at boot by `05_hostname.sh`, with the `127.0.1.1` line of `/etc/hosts` naming whatever the kernel carries, because musl resolves the machine's own name from that file and nothing else before the DNS |
| pretty name, icon, chassis, deployment, location | `/etc/machine-info` |
| time zone | the `/etc/localtime` link, with `export TZ=':/etc/localtime'` in `/etc/profile.d/20-timezone.sh` |
| Wi-Fi country, which follows the zone | `/etc/modprobe.d/kdos-regdom.conf` |
| network time on or off | the `/etc/service.disabled/chrony` marker |
| locale | `/etc/locale.conf`, which SDDM puts into every session |
| console keymap | `/etc/keymap`, loaded by `kdos-getty`, with a copy in `/boot/efi/EFI/kdos/keymap` for the initramfs's passphrase prompt |
| graphical keyboard layout | `/etc/kdos/xkb.conf`, never under `/etc/X11`, with the same layout in `/etc/xdg/kxkbrc` |
| encrypted DNS | `/etc/kdos/encrypted-dns.toml`, the proxy's configuration, and `/etc/NetworkManager/conf.d/50-kdos-encrypted-dns.conf`, which sends lookups to it |

Every method works in the same order. It checks its arguments, then asks polkit (the service that
decides whether a caller may do a privileged action) under systemd's own action ids, or
`io.kdos.dns.set` for encrypted DNS, and only then writes. The root daemons share this pattern, which is described in
[The shape they share](../../../docs/kdos/04-programs/daemons.md#the-shape-they-share).

The port is KDOS's own C with no upstream source. `build.sh` compiles the daemon together with the
sources of `libkbase` and links [basu](#port-basu) and nothing else. It links no glib and no Qt,
because everything a root daemon links is code running as root.

## Notes

- **Three kinds of file beside the binary, and no activation file.**
  - The D-Bus policy `/usr/share/dbus-1/system.d/kdos-settingsd.conf` lets root alone own the
    four names and lets anyone call them. [dbus](#port-dbus) reads it, which is why dbus is in
    `depends`.
  - The polkit actions are four `.policy` files under `/usr/share/polkit-1/actions/`. Three carry
    systemd's ids, because plasma-setup's rule and the Date & Time page name them. Without
    [polkit](#port-polkit) every call from anyone but root is refused.

    `set-time` implies `set-timezone` and `set-ntp`, and those two are allowed to the active
    local session without a password. The Date & Time page authorises `set-time` before it saves
    anything, so it asks for the password on every Apply, a zone-only one included, and that one
    prompt covers its three calls.

    hostname1's `get-product-uuid` and `get-hardware-serial` guard the two values that identify
    the machine, which the kernel makes root's alone.
  - The init script `/etc/init.d/43_settingsd.sh` starts the daemon under `ksvc`, the supervisor
    that restarts a service when it stops. It starts after polkitd and before the display
    manager. The script comes from the base file tree under `fs/`, not from this port's
    `build.sh`.

  An activation file is what lets the bus start a service on its first call. A supervised daemon
  ships none, or an early caller would make the bus start a second, unsupervised copy.
- **What it runs, and what it reads.** The daemon runs other programs to apply a change to
  the running system:
  - `service start|stop chrony` from [kdos-tools](#port-kdos-tools) turns network time on and
    off now.
  - `loadkeys` from [kbd](#port-kbd) loads a new console keymap.
  - `iw` from [iw](#port-iw) applies a new Wi-Fi country, or the world domain `00` for a zone
    with none, so the running radio never keeps the previous zone's country.
  - `service restart|stop encrypted-dns` starts and stops [dnscrypt-proxy](#port-dnscrypt-proxy).

  Each is run as an argument vector (a program and its list of arguments, with no shell), found
  through `PATH` and skipped when it is missing, so none is a dependency. `CanNTP` is true when
  chrony's init script and `chronyd` from [chrony](#port-chrony) are both there.

  The daemon checks a value before it accepts it: a zone against the zone tree of
  [tzdata](#port-tzdata), a console keymap against kbd's keymaps, and an XKB layout against
  [xkeyboard-config](#port-xkeyboard-config)'s `rules/evdev.lst`, each where it is installed.

  The hardware properties come from DMI, the firmware's description of the machine, in the files
  under `/sys/class/dmi/id`. A vendor's placeholder for "unset" is read as no value. The chassis
  is machine-info's, else `vm` in a virtual machine, else DMI's, ACPI's or the device tree's, in
  systemd-hostnamed's order.
- **A kernel with no name gets the default.** `05_hostname.sh` names the kernel from
  `/etc/hostname` and leaves it `(none)` when the file is gone, which is what
  `SetStaticHostname("")` does to it. When the daemon starts and finds such a kernel, it gives it
  the default name (`DEFAULT_HOSTNAME=` in os-release, else `kdos`), as systemd's init would.
- **An empty layout follows the console.** The installer writes the console keymap alone, and the
  shipped `xkb.conf` leaves `XKBLAYOUT` empty. locale1's `X11Layout` is then the layout nearest
  `/etc/keymap`. The daemon finds it through a table of the console names whose first two letters
  are not their XKB layout. This gives the login screen the installed keyboard from the first
  boot. A derived layout is given only when xkeyboard-config carries it, because KWin falls back
  to US for a layout it cannot compile and says so only in its log.
- **Every layout change rewrites `/etc/xdg/kxkbrc`.** KWin and the lock screen read the kxkbrc
  cascade before the `XKB_DEFAULT_*` environment that startplasma builds from `xkb.conf`. A
  system `kxkbrc` naming a layout therefore outranks locale1 in every session of an account with
  no `kxkbrc` of its own. The installer writes the file from its Keyboard page. On an OEM machine
  that is the preparer's layout, and plasma-setup's Keyboard page sets the owner's through
  `SetX11Keyboard`. So two methods write the file whole, in the installer's shape:
  `SetX11Keyboard`, and `SetVConsoleKeyboard` when `convert` changes the layout. The shape is
  `[Layout]`, `LayoutList`, `VariantList`, `Model` and `Options` with `ResetOldOptions=true` when
  set, and `Use=true`. An empty layout removes the file, as the installer does when no layout was
  named. Without this rewrite the session and the lock screen type the installer's layout while
  the login screen types the owner's, and a password with keys the two lay out differently cannot
  unlock the screen.
- **The console keymap is copied to the ESP.** The
  [ESP](../../../docs/kdos/06-reference/glossary.md#esp) is the small partition the firmware
  boots from. The
  [initramfs](../../../docs/kdos/06-reference/glossary.md#initramfs) types the disk passphrase
  before any root is open, so it loads the map named in `/boot/efi/EFI/kdos/keymap`. Every keymap
  the daemon writes is written there too, and an empty one removes it. At start the copy is
  rewritten from `/etc/keymap` when it differs or is missing. All of this happens only where
  `/boot/efi/EFI/kdos` exists. The file is written the way `kdos-bootctl` writes the boot state:
  a temporary file, its `fsync`, the rename, the file's `fsync` and a `syncfs`, without an
  `fchmod`, which vfat refuses. Without the copy a passphrase set on any layout but US cannot be
  typed at boot.
- **A layout's console map comes from `libkbase`'s table, never from the layout's name.** kbd's
  bare `de`, `dk`, `no`, `fr`, `sg` and `fr_CH` are the 7-bit ISO-646 maps, with no ü ö ä ß, and
  a map named after a layout can type its punctuation on other keys, so a name guessed from the
  layout types a passphrase differently from the session. `convert` takes the map
  `kb_keymap_for` gives the first layout and variant (German `de-latin1-nodeadkeys`, see
  [Console keymaps](../../../docs/kdos/05-developer/c-libraries.md#console-keymaps)), and leaves
  the console as it was for a pair the table does not hold or a map that is not installed.
- **The RTC is UTC.** The RTC is the real-time clock, the hardware clock that keeps time while
  the machine is off. The kernel reads the RTC as UTC at boot and writes it back every eleven
  minutes while chrony has the clock synchronised. For that reason `LocalRTC` is false and
  `SetLocalRTC(true)` is refused. A clock set by hand is not synchronised, so `SetTime` writes
  the RTC itself.
- **`/etc/locale.conf` is bare `NAME=value` lines.** SDDM splits each line at `=` and passes the
  field after the first one on verbatim. A quoted value would reach the session with its quotes,
  and a comment holding an `=` would become a variable, so the daemon writes neither. `SetLocale`
  writes only `C`, `C.UTF-8`, `POSIX` or `ll[_CC][.UTF-8|.utf8][@modifier]` whose language has a
  file in `<share>/i18n/locales/musl` or a directory in `<share>/locale`, so a typo cannot reach
  every session. It does not demand a musl-locales file for the whole name. plasma-setup's
  language page sends `LANG=<ll_CC>.UTF-8` for every language Plasma has translations for, and a
  refusal there leaves the system language English with only a warning in its log.
- **Encrypted DNS moves in one order.** Turning it on starts the proxy, then writes
  NetworkManager's file and asks NetworkManager over D-Bus to read its configuration again.
  Turning it off does the same in reverse. In any other order every lookup between the two steps
  would go to an address nobody answers. A step that fails puts back the service that was on, or
  off. It reads as on only while NetworkManager's file exists, because that file is what moves the
  lookups. Turning it on also removes the marker `service disable encrypted-dns` leaves, which would
  keep the proxy down at the next boot with the lookups still pointed at it.
- **The DNS services are a file.** `/usr/share/kdos/dns-providers`, from `dns-providers` beside the
  sources, holds an id, a name, an IPv4 and an IPv6 stamp and a sentence for each. A stamp encodes
  a server's address, host name and path, so reaching one needs no lookup of its name in the
  clear. A line that is not well formed is left out, because its stamps are written into the
  proxy's configuration.
- **The test tree.** Four environment variables point the daemon at a test directory in place of
  the real system. `KDOS_SETTINGSD_ETC`, `KDOS_SETTINGSD_SHARE` and `KDOS_SETTINGSD_SYS` replace
  `/etc`, `/usr/share` and `/sys`, and `KDOS_SETTINGSD_ESP` replaces `/boot/efi`. The first also
  keeps the daemon off the machine it runs on: with it set the kernel hostname, the clock and the
  RTC are left alone, and no ESP is written unless `KDOS_SETTINGSD_ESP` names one.
  `testing/selftest.sh` drives every method that way, over a private bus, against a polkit
  stand-in (`testing/fixtures/settingsd/`).
