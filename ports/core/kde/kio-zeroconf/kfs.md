## About

kio-zeroconf lists the services that machines on the local network advertise: file shares,
printers, SSH and web servers. They are advertised over DNS-SD (mDNS), a way of announcing
services that needs no central server. The port is the `zeroconf:/` KIO worker: KIO is the KDE
library that reaches files by URL, and a worker is the helper process that handles one kind of
location.

Dolphin's Network place shows it. A kded module watches for services coming and going, so an open
folder refreshes. kded is the KDE daemon, a background program, that hosts such modules.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

Discovery goes through [kdnssd](#port-kdnssd), which is built against [avahi](#port-avahi). The
worker therefore sees nothing unless `avahi-daemon` is running. KDOS starts it at boot.

The `dnssdwatcher` module runs inside `kded6` from [kded](#port-kded), which the Plasma session
starts. Answers to mDNS queries arrive on UDP port 5353, which the shipped firewall admits (see
[The firewall](../../../../docs/kdos/02-user-guide/administration.md#the-firewall)).
