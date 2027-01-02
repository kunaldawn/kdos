# Printing and scanning

[CUPS]{.idx} prints and [SANE]{.idx} scans. Most recent [printers]{.idx term="printer"} speak
[IPP]{.idx}, the Internet Printing Protocol, and need no driver, on the network or on USB.

## Installation

The print service, the **Printers** page and scanning are on the image. Printer drivers are not.

| Part | Ports |
|:--|:--|
| The print service | [cups](#port-cups), [cups-filters](#port-cups-filters), [cups-browsed](#port-cups-browsed) |
| USB printers and [scanners]{.idx term="scanner"} that speak IPP | [ipp-usb](#port-ipp-usb) |
| The **Printers** page and the tray applet | [print-manager](#port-print-manager) |
| Scanning | [sane-backends](#port-sane-backends), [sane-airscan](#port-sane-airscan) for the network, and the program [skanpage](#port-skanpage) |

Install the driver for a printer that needs one:

```bash
sudo kdos update install hplip
```

| Port | For |
|:--|:--|
| [hplip](#port-hplip) | HP |
| [foo2zjs](#port-foo2zjs) | Small HP LaserJets that hplip drives only with HP's closed plug-in, and other host-based lasers |
| [gutenprint](#port-gutenprint) | Many inkjets |
| [brlaser](#port-brlaser), [splix](#port-splix) | Brother and Samsung lasers |
| [epson-inkjet-printer-escpr](#port-epson-inkjet-printer-escpr) | Older Epson inkjets |
| [foomatic-db](#port-foomatic-db) | The rest |
| [ptouch-print](#port-ptouch-print) | Brother P-touch label printers, without CUPS |
| [skanlite](#port-skanlite) | Another scanning program |

### The services

| Service | Starts |
|:--|:--|
| `cups` | `cupsd`, the print service |
| [`cups-browsed`]{.idx} | Adds printers shared on the network as they appear |
| [`ipp-usb`]{.idx} | Serves each USB printer and scanner that speaks IPP |

The last two run only while `cups` does, so a USB scanner that speaks IPP needs CUPS too. The installer
offers printing, on by default. Unticking it writes [`/etc/service.disabled/cups`]{.idx}.

## Configuration

### Who may manage printers and scanners

CUPS lets root and the group [`lpadmin`]{.idx} add and change printers. The group `dialout` opens
scanners, and `lpadmin` the P-touch label printers. The first account is in both groups.

### /etc/cups/

`cupsd.conf` is upstream's. Change it with `cupsctl`, or edit it and restart `cups`. `printers.conf`
holds your printers, and `cupsd` writes it: do not edit it while CUPS runs.

### /etc/ipp-usb/ipp-usb.conf

Upstream's defaults serve each device on this machine only, on a port from 60000 up, and announce it, so
CUPS and SANE find it as if it were on the network. A workaround for one model goes in
[`/etc/ipp-usb/quirks`]{.idx}; see `ipp-usb(8)`.

### /etc/sane.d/

`dll.conf` in [`/etc/sane.d`]{.idx} lists the scanner drivers that are loaded. Name a network scanner
that is not found by itself in [`/etc/sane.d/airscan.conf`]{.idx}.

## Usage

### Turning CUPS on and off

```bash
sudo service enable cups
sudo service start cups
lpstat -r
```

The last command says whether the scheduler runs. `disable` and `stop` turn printing off, with both
other services.

### Adding a printer from the desktop

1. Open System Settings → **Printers** → **Add Printer**. It lists network and USB printers.
2. Choose the printer, then its driver: **IPP Everywhere** or **driverless** where it is offered, else
   the make and model.
3. Name it and choose **Finish**.

For a small HP LaserJet, install `foo2zjs` and choose the driver named "Foomatic/foo2…". The one that
"requires proprietary plugin" does not print.

[Some models](../../kdos/06-reference/known-gaps.md#hp-printers-and-scanners-that-need-hps-closed-plug-in)
also need HP's firmware file, which KDOS may not ship. Convert it, here for a LaserJet 1020, then switch
the printer off and on:

```bash
arm2hpdl sihp1020.img | sudo tee /usr/lib/firmware/hp/sihp1020.dl >/dev/null
```

A P1007 uses the P1005's file, and a P1008 the P1006's. Do this again after an update through the other
slot. When the file is missing, `/var/log/messages` names it.

### Adding a printer from a terminal

1. List the printers CUPS can reach. A line with a whole address, `ipp://…` or `usb://…`, is a printer:

   ```bash
   lpinfo -v
   ```

2. Add it, here under the name `office`:

   ```bash
   lpadmin -p office -v 'ipp://printer.local/ipp/print' -m everywhere -E
   ```

   For one that needs a driver, put its model in place of `everywhere`. Find it with
   `lpinfo -m | grep -i laserjet`.

3. Make it the default, print, and follow the job:

   ```bash
   lpoptions -d office
   lp document.pdf
   lpstat -p -d -o
   ```

   `cancel <job>` removes a job.

A member of `lpadmin` needs no `sudo` for any of this.

### Sharing a printer with other machines

1. Tell CUPS to share. The first command asks for your own login password, so do not use `sudo`:

   ```bash
   cupsctl --share-printers
   lpadmin -p office -o printer-is-shared=true
   ```

2. Open TCP port 631 in the [firewall](firewall.md#opening-a-named-service):

   ```bash
   kdos-power firewall ipp on
   ```

### Scanning

1. List the scanners, on USB and on the network:

   ```bash
   scanimage -L
   ```

2. Open Skanpage, or scan from the terminal with the name it printed:

   ```bash
   scanimage -d '<device>' > scan.pnm
   ```

## Tips

- `http://localhost:631` is CUPS's own page, for settings the Printers page does not have.
- A [box](../17-appendices/glossary.md#box) prints through the host's CUPS. One created while CUPS was
  off cannot print until it is
  [created again](../../kdos/02-user-guide/applications.md#profile-changes-and-re-creating-a-box).
- `airscan-discover` lists the network scanners, with the lines for `airscan.conf`.
- `gimagereader` reads the text of a scan, and `ocrmypdf` adds it to a PDF.

## Troubleshooting

**The print service is not available, or the scheduler is not running.** If `service list` shows `cups`
as `[DISABLED]`, turn it on as above. Otherwise read why it fails:

```bash
cat /run/kdos-init.cups.log
sudo tail -n 40 /run/kdos-svc.cupsd.log
```

**`Name does not resolve` when you add a printer.** Check `service status avahi` and
`getent hosts <host>.local`; see [Avahi and mDNS](avahi-and-mdns.md#troubleshooting). Adding the printer
by its address also works: `lpadmin -p <name> -v ipp://<address>:<port>/ipp/print -m everywhere -E`.

**`lpadmin -m everywhere` fails.** `requires an IPP connection` means that the address is not `ipp://`
or `ipps://`, and `does not support required IPP attributes` that the printer is not driverless. Both
need a driver.

**`lpadmin` is refused, or `cupsctl` says `Forbidden`.** Your account is not in `lpadmin`. Add it, then
log in again:

```bash
sudo usermod -aG lpadmin <user>
```

**`cupsctl` says `Unauthorized`.** It got no password. Run it at a prompt, not from a script.

**A job stays in the queue.** `lpstat -t` shows the printer's last message, and
`/var/log/cups/error_log` has the rest. `cupsctl --debug-logging` makes that log say more.

**A USB printer is not found.** `sudo ipp-usb check` lists the ones that speak IPP. Any other is in
`lpinfo -v` with a `usb://` address. The log is `/var/log/ipp-usb/main.log`.

**A network printer is not found.** Run `avahi-browse -rt _ipp._tcp`, and see
[Avahi and mDNS](avahi-and-mdns.md#troubleshooting).

**`scanimage -L` does not show a scanner that is plugged in.** If `sudo scanimage -L` does, join
`dialout` and log in again. If it does not either, SANE may not support the model.

## Known gaps

- [HP printers and scanners that need HP's closed plug-in](../../kdos/06-reference/known-gaps.md#hp-printers-and-scanners-that-need-hps-closed-plug-in)
- [A printer shared from Windows or Samba cannot be added](../../kdos/06-reference/known-gaps.md#a-printer-shared-from-windows-or-samba-cannot-be-added)
- [Plugging in a printer shows no notice](../../kdos/06-reference/known-gaps.md#plugging-in-a-printer-shows-no-notice)
- [A job for a busy network printer waits in five-second steps](../../kdos/06-reference/known-gaps.md#a-job-for-a-busy-network-printer-waits-in-five-second-steps)
- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)

## See also

- [Printing](../../kdos/02-user-guide/administration.md#printing), and
  [Scanning, OCR and printing](../../kdos/02-user-guide/applications.md#scanning-ocr-and-printing)
- [udev and device groups](udev-and-device-groups.md), [Firewall](firewall.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 429.* Previous: [428. Bluetooth](bluetooth.md) · [Contents](../README.md) · Next: [430. Audio](audio.md)
