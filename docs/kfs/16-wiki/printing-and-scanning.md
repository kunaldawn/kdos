# Printing and scanning

This page covers printing through [CUPS]{.idx}, adding and sharing [printers]{.idx term="printer"}, USB printers that
speak [IPP]{.idx}, and scanning through [SANE]{.idx}, both with a [scanner]{.idx} on the desk and one on the
network. Finding printers and scanners on the network depends on Avahi, which has a page of its
own, [Avahi and mDNS](avahi-and-mdns.md).

## Installation

The base the ISO carries holds the print service, the network and IPP-over-USB support, the
**Printers** page and scanning through SANE. The printer drivers (gutenprint, hplip, brlaser,
splix, foomatic-db, epson-inkjet-printer-escpr), skanlite and ptouch-print are not in it; `sudo kdos update install <port>`
adds each (see [Installing software](updating.md#installing-software)).

| Part | Ports |
|:--|:--|
| The print service | [cups](#port-cups), with [cups-filters](#port-cups-filters), [libcupsfilters](#port-libcupsfilters), [libppd](#port-libppd) and [ghostscript](#port-ghostscript) to turn a job into what a printer takes |
| Printers announced on the network | [cups-browsed](#port-cups-browsed) |
| USB printers and scanners that speak IPP | [ipp-usb](#port-ipp-usb) |
| Drivers for printers that need one | [gutenprint](#port-gutenprint), [hplip](#port-hplip), [brlaser](#port-brlaser), [splix](#port-splix), [foomatic-db](#port-foomatic-db), [epson-inkjet-printer-escpr](#port-epson-inkjet-printer-escpr) |
| Setting printers up | [print-manager](#port-print-manager): the **Printers** page of System Settings, the print queue window and the tray applet; [system-config-printer](#port-system-config-printer) |
| Scanning | [sane-backends](#port-sane-backends), [sane-airscan](#port-sane-airscan) for network scanners, [skanlite](#port-skanlite) |
| Label printers | [ptouch-print](#port-ptouch-print) |

Three service scripts are part of the base filesystem, in `fs/etc/init.d`:

| Script | Service name | Supervised process | Starts |
|:--|:--|:--|:--|
| `80_cups.sh` | `cups` | [`cupsd`]{.idx} | The print service |
| `81_cups-browsed.sh` | [`cups-browsed`]{.idx} | `cups-browsed` | Adds printers shared on the network to CUPS as they appear |
| `82_ipp-usb.sh` | [`ipp-usb`]{.idx} | `ipp-usb` | Serves each IPP-over-USB device on localhost as it is plugged in |

The live medium starts all three, and so does an installed system unless you turn printing off in
the installer: in its list of service choices, the last field of each entry is whether it starts
ticked, and CUPS starts ticked:

<!-- kfs:include src/system/kinstall-core/conf.c lines=29-35 pin=09936ab49b18 -->

Unticking it writes [`/etc/service.disabled/cups`]{.idx}, which covers the two companions as well:
`81_cups-browsed` and `82_ipp-usb` exist to hand printers to `cupsd`, so they run only while it
does. `80_cups.sh` starts each after `cupsd` unless that companion has a marker of its own, and
stops both before `cupsd`; started any other way while `cupsd` is not supervised, each prints
`[SKIP] <name>: CUPS is off` and starts nothing. A scanner that speaks IPP over USB reaches SANE only
through `ipp-usb`, so it also needs CUPS running.

## Configuration

### The service scripts

Each runs its daemon in the foreground for the supervisor. `cupsd` takes `-f`; `cups-browsed` needs
no flag; `ipp-usb` runs in `standalone` mode, which keeps it running between devices:

<!-- kfs:include fs/etc/init.d/80_cups.sh -->

<!-- kfs:include fs/etc/init.d/82_ipp-usb.sh -->

`81_cups-browsed.sh` has the same shape and the same check for a running `cupsd`, and runs
`cups-browsed` with no argument.

### Who may manage printers

CUPS is configured with [`lpadmin`]{.idx} and `root` as its administrative groups, runs filters as `lp`, and listens
on a local socket under [`/run/cups`]{.idx}:

<!-- kfs:include ports/core/printing/cups/build.sh lines=27-32 pin=f36619f7c808 -->

The `kdos` account is in `lpadmin`, in the shipped `/etc/group`:

<!-- kfs:include fs/etc/group lines=32-32 pin=7cbe296482c0 -->

A password asked for by the web interface is checked through PAM, with the file the cups port
writes:

<!-- kfs:include ports/core/printing/cups/build.sh lines=50-55 pin=06a021f5fcdc -->

### /etc/cups/

`cupsd.conf` and `cups-files.conf` are upstream's files; KDOS adds nothing there. Change
`cupsd.conf` with `cupsctl`, or edit it and restart the service. `printers.conf` holds the queues
and is written by `cupsd` itself as they are added; its first lines say not to edit it while
`cupsd` is running.

### /etc/ipp-usb/ipp-usb.conf

The ipp-usb port installs upstream's configuration unchanged, and upstream's quirks files for
particular printers under `/usr/share/ipp-usb/quirks`:

<!-- kfs:include ports/core/printing/ipp-usb/build.sh lines=16-19 pin=8b623148744b -->

Upstream's defaults serve each device on the loopback interface only, on a port from 60000 to
65535, and announce it over DNS-SD, which is how CUPS and SANE find a USB device as though it were
on the network. A quirks file of your own goes in [`/etc/ipp-usb/quirks`]{.idx}; `ipp-usb(8)` describes
the format.

### Scanners: /etc/sane.d/ and the udev rules

SANE's backends read their configuration from [`/etc/sane.d`]{.idx}; `dll.conf` there lists the backends
that are loaded, and sane-airscan adds itself through [`/etc/sane.d/dll.d/airscan`]{.idx}. The
sane-backends port writes the rules and the hardware-database file that mark each scanner a
backend supports:

<!-- kfs:include ports/core/printing/sane-backends/build.sh lines=22-25 pin=18964ba23fbe -->

The mark grants nothing by itself. KDOS's own rule turns it into the `dialout` group, and gives
the same group the USB devices of five scanner makers by vendor ID:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-scanner.rules -->

So a user scans only as a member of `dialout`. Brother P-touch label printers, which `ptouch-print`
drives over raw USB rather than through CUPS, go to `lpadmin` instead, in
[`/etc/udev/rules.d/70-kdos-ptouch.rules`]{.idx}.

## Usage

### Turning CUPS on and off (installed system)

CUPS runs on an installed system by default. If printing was turned off in the installer:

1. Enable it for every boot, and start it; `cups-browsed` and `ipp-usb` start with it:

   ```bash
   sudo service enable cups
   sudo service start cups
   ```

2. Check it:

   ```bash
   service status cups
   lpstat -r
   ```

To turn printing off, `sudo service disable cups` and `sudo service stop cups`; the stop takes
`cups-browsed` and `ipp-usb` down first, and at the next boot both skip with `CUPS is off`.

### Adding a printer from the desktop

1. System Settings → **Printers** → **Add Printer**. The wizard lists the printers CUPS finds:
   network printers announced by mDNS, USB printers and IPP-over-USB devices.
2. Select the printer. For a driverless printer, choose **IPP Everywhere** (or **driverless**) as
   the driver; for one that needs a vendor driver, pick the make and model. Those models come from
   the driver ports, gutenprint, hplip, brlaser, splix, foomatic-db and
   epson-inkjet-printer-escpr, so install the one your
   printer needs first, for example `sudo kdos update install gutenprint`.
3. Name the queue and **Finish**. **Set as Default** and **Remove** are on the printer's row.

CUPS lets a member of `lpadmin` change a queue; for anyone else the page asks for an
administrator's name and password, which CUPS checks itself. The tray's printer applet shows the
queue while a job prints.

### Adding a printer from a terminal

1. List the device URIs CUPS can reach:

   ```bash
   lpinfo -v
   ```

   A line with a full URI, such as `network ipp://printer.local/ipp/print` or
   `direct usb://…`, is a device. A line carrying only a scheme, such as `network socket` or
   `direct hp`, is a backend that found nothing by itself; with no printer reachable those are the
   only lines.

2. Add and enable a driverless queue, with a name of your choice:

   ```bash
   lpadmin -p office -v 'ipp://printer.local/ipp/print' -m everywhere -E
   ```

   `printer.local` resolves like any host name, through dnsmasq and `kdos-mdnsd`, which ask
   Avahi (see [.local names through DNS](avahi-and-mdns.md#local-names-through-dns)), so
   `ping printer.local` and the printer's web page at `http://printer.local` work as well.

   For a printer that needs a driver, find its model with `lpinfo -m` and give that name to `-m`
   in place of `everywhere`. `lpinfo -m` lists every model the installed drivers cover, which
   with the driver ports installed is many thousands of lines, so filter it:
   `lpinfo -m | grep -i laserjet`.

3. Make it the default and print a document:

   ```bash
   lpoptions -d office
   lp document.pdf
   ```

4. Follow the job:

   ```bash
   lpstat -p -d
   lpstat -o
   ```

   `cancel <job>` removes one.

`lpadmin`, `lpoptions`, `lp`, `lpstat` and `cancel` need no `sudo`: membership of `lpadmin` is
the authority CUPS checks. Root is granted the same, so the commands work under `sudo` too. `lpoptions -d` sets your own default, which `lpstat -d` then reports.

### A USB printer

1. Plug it in. A printer that speaks IPP over USB is served by `ipp-usb` on localhost and announced
   there; it appears in the Add Printer wizard and in `lpinfo -v` like a network printer.
2. An older USB printer appears in `lpinfo -v` with a `usb://` URI. Add it with that URI and, where
   it is not driverless, a driver from `lpinfo -m`.

### Sharing a printer with other machines

1. Tell CUPS to share its queues, as yourself and not with `sudo`:

   ```bash
   cupsctl --share-printers
   lpadmin -p office -o printer-is-shared=true
   ```

   `cupsctl` rewrites `cupsd.conf`, which CUPS allows only after a password, so it asks
   `Password for <user> on localhost?` and takes your own login password. `cupsctl | grep share`
   then shows `_share_printers=1`.

2. Open the `ipp` service in the firewall, which needs membership of `wheel`:

   ```bash
   kdos-power firewall ipp on
   ```

   `ipp` opens TCP 631. The other named services, and how to close one again, are on
   [Firewall](firewall.md#opening-a-named-service).

### Scanning

1. Check that you are in `dialout`:

   ```bash
   id
   ```

2. List the scanners SANE can open. A network scanner that speaks eSCL or WSD is found by
   sane-airscan, through Avahi for eSCL and its own WS-Discovery for WSD:

   ```bash
   scanimage -L
   ```

   With none found it says `No scanners were identified.` and exits 0.

3. Scan, giving the device string `scanimage -L` printed:

   ```bash
   scanimage -d '<device>' > scan.pnm
   ```

4. For a preview and a selection, install Skanlite (`sudo kdos update install skanlite`) and open
   it from the application menu.

## Tips

- CUPS's own web interface is at `http://localhost:631`, for every setting the Printers page does
  not offer.
- `lpstat -t` prints everything CUPS knows at once: the scheduler, the default, every queue and
  every job.
- An application in a box prints through the host's CUPS socket, `/run/cups`, which is shared into
  the box when the box is created. A box created while CUPS was not running cannot print until it
  is created again; see
  [Profile changes and re-creating a box](../../kdos/02-user-guide/applications.md#profile-changes-and-re-creating-a-box).
- `airscan-discover` lists the eSCL and WSD scanners on the network, with the lines that would
  name them in [`/etc/sane.d/airscan.conf`]{.idx}; with none it prints only its `[devices]`
  header.
- Programs for scanned documents, each installed with `sudo kdos update install <port>`:
  gImageReader (port `gimagereader`, program `gimagereader-qt6`) reads text out of a scan with
  Tesseract, and `ocrmypdf` adds a text layer to a scanned PDF.

## Troubleshooting

**`lpstat` says the scheduler is not running.** Either CUPS was unticked at install time or `cupsd`
is failing. `service list` shows `cups` as `[DISABLED]` for the first; see
[Turning CUPS on and off](#turning-cups-on-and-off-installed-system).
Otherwise:

```bash
cat /run/kdos-init.cups.log
sudo tail -n 40 /run/kdos-svc.cupsd.log
```

A running service reports `[ OK ] cupsd  (pid N)` to `service status cups`.

**The Printers page says the print service is not available.** The scheduler is down; the
procedure above starts it. `lpstat -r` says `scheduler is running` or `scheduler is not running`.

**Adding a discovered printer fails with `Unable to connect to <host>.local:<port>: Name does not
resolve`.** Neither the C library, through dnsmasq and `kdos-mdnsd`, nor CUPS's own question
to Avahi got an address. Check that Avahi runs (`service status avahi`), that `getent hosts
<host>.local` prints an address (see [Avahi and mDNS](avahi-and-mdns.md#troubleshooting)), and
that `avahi-resolve-host-name -4 <host>.local` does; if it does not, the printer is not answering mDNS on this network, and adding it by
address works: `lpadmin -p <name> -v ipp://<address>:<port>/ipp/print -m everywhere -E`.

**`lpadmin -m everywhere` fails.** `IPP Everywhere driver requires an IPP connection.` means the
URI is not `ipp://` or `ipps://`: the printer is on another backend and needs a driver from
`lpinfo -m`. `Unable to create PPD: Printer does not support required IPP attributes or document
formats.` means CUPS reached the address and found no driverless printer there.

**`lpadmin` is refused.** Check `id` for `lpadmin`. A user added with `useradd` is not in it unless
the `-G` list named it; add it with `sudo usermod -aG lpadmin <user>` and log in again.

**`cupsctl` says `Unauthorized` or `Forbidden`.** `Unauthorized` means no password reached CUPS:
`cupsctl` asks for one only on a terminal, so run it at a prompt rather than from a script, and
answer with your login password. `Forbidden` means the account that asked is in neither of CUPS's
system groups, `lpadmin` and `root`: run it as a member of `lpadmin`, or with `sudo`.

**A job stays in the queue.** `lpstat -t` shows the queue's state and the printer's last message.
CUPS's log is `/var/log/cups/error_log`; for more detail, run `cupsctl --debug-logging`, print
again, and read it. A job for a network printer that is still busy waits in five-second steps
until the printer is idle; see
[Known gaps](../../kdos/06-reference/known-gaps.md#a-job-for-a-busy-network-printer-waits-in-five-second-steps).

**A USB printer is not found.** Ask `ipp-usb` what it sees:

```bash
sudo ipp-usb check
sudo tail -n 40 /var/log/ipp-usb/main.log
```

`ipp-usb check` prints `Configuration files: OK` and then each device it serves, or
`No IPP over USB devices found`.

A printer that does not speak IPP over USB is not one `ipp-usb` serves; look for it in
`lpinfo -v` as a `usb://` URI.

**A network printer is not discovered.** Discovery is mDNS. Check `service status avahi` and
`avahi-browse -rt _ipp._tcp`; see [Avahi and mDNS](avahi-and-mdns.md#troubleshooting).

**`scanimage -L` lists nothing for a scanner that is plugged in.** Check the group first: a
backend cannot open a device node it has no permission for. Compare with `sudo scanimage -L`; if
root sees the scanner, add the user to `dialout` and log in again. If root does not see it either,
the backend may not support the model; `lsusb` shows its USB ID.

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal):
  no range of printers and scanners has been tested
- [Some command-line programs build after Qt](../../kdos/06-reference/known-gaps.md#some-command-line-programs-build-after-qt):
  sane-backends is among them, so a build that stops before `43_toolkits` has no scanning

## See also

- [Printing](../../kdos/02-user-guide/administration.md#printing): the user guide's section
- [KDOS settings pages](../../kdos/04-programs/kdos-settings.md): the KDOS pages of System Settings,
  beside KDE's Printers page
- [Scanning, OCR and printing](../../kdos/02-user-guide/applications.md#scanning-ocr-and-printing): the applications and drivers
- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): the scanner and label-printer rules
- [Avahi and mDNS](avahi-and-mdns.md), [udev and device groups](udev-and-device-groups.md),
  [Users and groups](users-and-groups.md), [Firewall](firewall.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 423.* Previous: [422. Bluetooth](bluetooth.md) · [Contents](../README.md) · Next: [424. Audio](audio.md)
