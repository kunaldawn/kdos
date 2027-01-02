# Wireless regulatory domain

Each country allows different Wi-Fi channels and transmit power. Until the kernel knows your country it
uses the world domain, `00`, which closes the 5 GHz channels that need radar detection and limits the
power. Read this page if 5 GHz networks are missing or an access point will not start.

## Installation

Everything needed is on every image:

| Part | Port |
|---|---|
| The [wireless regulatory database]{.idx}, `/lib/firmware/regulatory.db`, and its signature `regulatory.db.p7s` | [wireless-regdb](#port-wireless-regdb) |
| `iw reg get` and `iw reg set` | [iw](#port-iw) |
| The [time zone]{.idx} service, which also sets the country | [kdos-settingsd](#port-kdos-settingsd) |

Do not replace or rebuild the database. The kernel refuses one without upstream's signature and stays on
the world domain.

## Configuration

### The country: `/etc/modprobe.d/kdos-regdom.conf`

The file holds one setting, a two-letter country code:

```text
options cfg80211 ieee80211_regdom=DE
```

You do not write it. The installer makes it from the time zone you choose, and every later change of zone
writes it again. A zone with no country, such as `UTC`, removes it. The kernel reads the file when the
Wi-Fi driver loads, so an edit by hand takes effect at the next boot and lasts until the zone changes.

The live medium has no such file, and starts on the world domain until you set the zone. Without a
[persistence store](live-persistence.md), you set it again at each boot.

## Usage

### Seeing the country in force

```bash
iw reg get
```

The `global` entry is the country in force. `country 00` is the world domain. A card whose driver keeps
its own rules has an entry of its own, such as `phy#0`.

### Setting the country

Set the time zone, and the radio follows at once:

```bash
kdos timezone Europe/Berlin
iw reg get
```

System Settings → **Date & Time** does the same.

### Setting the country for this boot only

When the machine is somewhere other than its time zone says:

```bash
sudo iw reg set DE
```

## Tips

- `iw list` shows each channel. `disabled` is closed, and `no IR` means the radio may not start
  transmitting there.
- An [access point]{.idx} run with `hostapd` has its own `country_code` key. Set it to the same country;
  see [Access point](access-point.md).
- Some drivers take the country from the access point they join. Others never do.

## Troubleshooting

**`kdos doctor` warns that the domain is `00`.** No country was set at boot.
[Set the time zone](#setting-the-country). `kdos doctor` reports the country the driver loaded with, so the
warning goes at the next boot.

**`kdos doctor` warns that a database file is missing.** Compare the package with its record:

```bash
sudo kpkg check wireless-regdb
```

**No 5 GHz networks show, or a 5 GHz access point will not start.** Run `iw reg get` and set the country if
it says `00`. If the country is right, `iw list` shows whether the card has the band.

**The country is set and `iw reg get` still says `00`.** See what the driver was loaded with, and whether
the kernel accepted the database:

```bash
cat /sys/module/cfg80211/parameters/ieee80211_regdom
sudo dmesg | grep -i regulatory
```

`failed to load regulatory.db` means the file is missing. `malformed or signature is missing/invalid` means
it was changed.

## Known gaps

- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)

## See also

- [Firmware](../../kdos/02-user-guide/administration.md#firmware): a card that does not work at all
- [The reference entry](../../kdos/06-reference/configuration.md#etcmodprobedkdos-regdomconf) for the file
- [Time and NTP](time-and-ntp.md), [NetworkManager](networkmanager.md),
  [Microcode and firmware](microcode-and-firmware.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 424.* Previous: [423. Access point](access-point.md) · [Contents](../README.md) · Next: [425. File sharing](file-sharing.md)
