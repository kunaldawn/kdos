# Wireless regulatory domain

A Wi-Fi radio may use only the channels and the transmit power that the country it is in allows.
This page is for you if your Wi-Fi shows fewer networks or channels than it should, or if you run
an access point, a machine that offers a Wi-Fi network for other devices to join.

The kernel needs two things to follow a country's rules:

- The rules themselves. It reads them from the signed [wireless regulatory database]{.idx}.
- The country. The kernel calls the country it is applying its *regulatory domain*.

Until something names a country, the kernel stays in the world domain `00`. The world domain keeps
every 5 GHz channel that needs radar detection (DFS) closed, and it caps transmit power.

The page covers where the database and the country come from on KDOS, how to see and change the
country, and how to tell when the radio is stuck on the world rules.

## Installation

Five [ports](../17-appendices/glossary.md#port) take part:

| Port | Provides |
|---|---|
| [wireless-regdb](#port-wireless-regdb) | `/lib/firmware/regulatory.db` and its signature, `regulatory.db.p7s` |
| [iw](#port-iw) | `iw reg get` and `iw reg set` |
| [linux](#port-linux) | `cfg80211`, the kernel's wireless layer, built as a module |
| [kdos-settingsd](#port-kdos-settingsd) | `org.freedesktop.timedate1`, whose time zone also sets the country |
| [kdos-tools](#port-kdos-tools) | `kdos doctor`, which checks the database and the domain |

All five are part of the base system, so the live medium and every installation have them.

No service script is involved. `cfg80211` is a kernel module, a part of the kernel that is loaded
when it is needed. When it loads, it reads the country from its module options, the settings a
module is given as it loads, and it loads the database itself.

The kernel accepts `regulatory.db` only with a valid `regulatory.db.p7s` beside it, signed by a key
the kernel trusts. The port builds the database from upstream's `db.txt` and checks the result
against upstream's signature. When the two disagree it refuses to package the database, so an
edited database never ships. See [Firmware](../../kdos/02-user-guide/administration.md#firmware).

## Configuration

### The database

The port installs the database and its signature with these lines of its build script:

<!-- kfs:include ports/core/boot/wireless-regdb/build.sh lines=28-30 pin=296d0b3fbe48 -->

Leave both files as the package installed them. A database that you regenerate locally fails the
signature check in silence, and the radio stays exactly where it was, on the world domain.

### The country: `/etc/modprobe.d/kdos-regdom.conf`

This file tells `cfg80211` which country to start in. It holds one setting,
`options cfg80211 ieee80211_regdom=<CC>`, where `<CC>` is a two-letter country code. The file
kdos-settingsd writes puts a two-line comment naming the zone above the setting.

The image ships no such file. Two programs write it, and both take the country from the
[time zone]{.idx}. They look the zone up in `zone.tab`, a table that gives each zone one country.
The table belongs to tzdata, the time zone database.

The installer's lookup, `ki_zone_country()`, goes one step further. For a zone that `zone.tab` does
not list, it takes the first code of the zone's `zone1970.tab` row. The same country sets the
installed system's formats.

The installer writes the file from the zone chosen on its *Time* page:

<!-- kfs:include src/system/kinstall-core/install.c lines=3060-3068 pin=3184ffec99de -->

kdos-settingsd writes it whenever the time zone is changed later. It also runs `iw reg set`, so
the running radio follows at once. For a zone with no country, such as `UTC`, it runs
`iw reg set 00`, which returns the running radio to the world domain. Such a zone also removes the
file. This is the code, from `src/daemons/kdos-settingsd/store.c`:

<!-- kfs:include src/daemons/kdos-settingsd/store.c lines=1003-1015 pin=6f7d102e34f9 -->

The file is read when `cfg80211` loads. That happens at one of two moments:

- during boot, as the first wireless driver loads;
- on a machine with no wireless driver, when a program such as `iw` first asks for the wireless
  layer.

For that reason, a change to the file alone, made with an editor, takes effect at the next boot.
Changing the time zone changes the running kernel's country too, through `iw`. The key is
described in
[/etc/modprobe.d/kdos-regdom.conf](../../kdos/06-reference/configuration.md#etcmodprobedkdos-regdomconf).

## Usage

### Seeing the country in force

This command prints the regulatory domain the kernel is applying:

```bash
iw reg get
```

Read the output like this:

- The `global` entry is the country the kernel applies.
- An entry per wireless device (`phy#0`) follows for a driver that keeps its own.
- `country 00: DFS-UNSET` is the world domain.
- A country names its radar-detection region, as in `country DE: DFS-ETSI`.
- Each line after the country is a frequency range with its limits and flags.

### Setting the country

1. Set the time zone; the country follows it. From the desktop, choose the zone on System
   Settings → **Date & Time**. From a terminal, follow
   [Setting the time zone](time-and-ntp.md#setting-the-time-zone). Either way rewrites
   `/etc/modprobe.d/kdos-regdom.conf` and runs `iw reg set` for the running boot.

2. Check the result with `iw reg get`, and later with `kdos doctor`.

### Setting the country for this boot only

When the machine is somewhere other than its time zone says, set the country by hand. This example
sets it to `DE`, and the setting lasts until the next boot:

```bash
sudo iw reg set DE
```

Do not put such a country in the file the time zone writes. That file is rewritten, or removed, at
every change of zone, so it is not the place for a country that differs from the zone's.

### Checking with `kdos doctor`

`kdos doctor` checks the database and the domain, among its other checks:

```bash
kdos doctor
```

The *Hardware* section has one line for the database. To write it, `kdos doctor` reads both files
and the country `cfg80211` was loaded with. The line reports one of three results:

- `ok`, with that country, when the files are in place and the country is not `00`.
- `warn` when either file is missing, or when the country is `00` on a machine with a radio.
- `skip` when the country is `00` and there is no wireless device, as in a virtual machine. There
  the line reads
  `[skip] regulatory.db and signature present; no wireless device here to load them`.

The country it reads is the module's load-time value, so a later `iw reg set` does not change
the line.

### On the live medium and on an installed system

The live medium ships no `kdos-regdom.conf`, so it boots on the world domain. Setting the time zone
in the live session writes the file and sets the running radio's country. The file lasts until
the next reboot unless the medium has a [persistence store](live-persistence.md).

An installed system carries the file the installer wrote from the zone you chose, so it boots with
a country from the start. For a zone with no country, such as `UTC`, the installer writes nothing.
The disk then keeps whatever file the live session had, since the installer copies the live tree.

## Tips

- `iw list` shows, per band, which channels are open and which are `disabled` or `no IR`. `no IR`
  means no initiating radiation: the radio may answer on those channels but not start a
  transmission. The same machine shows more 5 GHz channels open once a country is set.
- A `hostapd` [access point]{.idx} carries its own `country_code` key. Set it to the same country;
  see [Access point](access-point.md).
- Some drivers adopt the country an access point announces, others never do. The module option is
  what makes the country independent of the network you join.

## Troubleshooting

**`kdos doctor` warns that the domain is `00`.**
No country was set at boot. Set the time zone, as in [Setting the country](#setting-the-country),
which sets the country for this boot and every later one. Use `sudo iw reg set <CC>` alone only
when the machine is somewhere other than its time zone says.

**`kdos doctor` warns that `regulatory.db` or `regulatory.db.p7s` is missing.**
The package's files are gone or damaged. `sudo kpkg check wireless-regdb` compares them with the
package database.

**No 5 GHz networks show, or a 5 GHz access point will not start.**
Run `iw reg get`. On `country 00` the DFS channels are closed; set the country. With the right
country set, `iw list` shows whether the card itself supports the band.

**The country is set and `iw reg get` still says `00`.**
Work through three checks:

1. Check that the file holds a line `options cfg80211 ieee80211_regdom=<CC>` with a two-letter
   code.
2. Check that the file is read: `cat /sys/module/cfg80211/parameters/ieee80211_regdom` prints the
   value the module was loaded with.
3. Run `sudo dmesg | grep -i regulatory`, which shows whether the kernel loaded the database and
   accepted its signature. It needs `sudo` because the kernel log is root's alone.

The first line of that output is
`cfg80211: Loading compiled-in X.509 certificates for regulatory database`. A missing file adds
`cfg80211: failed to load regulatory.db`. A database that fails the signature check adds
`cfg80211: loaded regulatory.db is malformed or signature is missing/invalid`.

## Known gaps

- [kdos doctor cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have):
  the database check is a `skip` with no wireless device.

## See also

- [Firmware](../../kdos/02-user-guide/administration.md#firmware): the database, its signature and
  the country
- [3. Time](../../kdos/02-user-guide/installation.md#3-time): the installer's zone, and the country
  it sets
- [Time and NTP](time-and-ntp.md): setting the time zone
- [kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor)
- [NetworkManager](networkmanager.md), [Access point](access-point.md)
- [Time and NTP](time-and-ntp.md), [Microcode and firmware](microcode-and-firmware.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 418.* Previous: [417. Access point](access-point.md) · [Contents](../README.md) · Next: [419. File sharing](file-sharing.md)
