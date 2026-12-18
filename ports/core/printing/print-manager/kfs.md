## About

print-manager is how you manage printers from the Plasma desktop. It is a graphical front end
over [cups](#port-cups), the printing system, and it is made of these parts:

- the Printers page of System Settings, which adds, configures and removes printers and sets the
  server's options;
- the print queue window (`plasma-print-queue`);
- the printer options dialog (`configure-printer`);
- the tray applet that shows active jobs;
- a module of the KDE daemon that announces a newly plugged-in printer and offers to set it up.

Each part reaches CUPS through the port's own `libkcups`.

## Flags

- `-D SCP_INSTALL=OFF` — Do not offer to install system-config-printer. Upstream's option adds an
  "Install It" button that asks PackageKit, a package-installing service, for the package. KDOS
  installs it with this port instead (see Notes), and PackageKit is not a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — Tell CMake not to search for PackageKit,
  which the installer above would use. Refusing the search means a stray copy in the build root
  cannot be picked up.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**system-config-printer is needed when the program runs.**
[system-config-printer](#port-system-config-printer) is in `depends` for run time. Its
`scp-dbus-service` answers to the name `org.fedoraproject.Config.Printing` on the session bus,
the message bus that the programs of one login use to call each other. print-manager calls it
for these things:

- to group the device URIs (addresses) one physical printer reports (`GroupPhysicalDevices`);
- to recommend a driver for a new printer (`GetBestDrivers`);
- to list the programs a driver lacks (`MissingExecutables`).

The Printers page checks whether the name is activatable, meaning the bus can start the service
on demand, and shows a warning header when it is not.

**The configure step reports a missing `smb` backend.** It looks for CUPS's `smb` backend under
`/usr/lib/cups/backend` and reports it missing. samba installs `smbspool`, but nothing in the
tree links it into CUPS as the `smb` backend, so a printer shared from a Windows or Samba machine
cannot be added. The check only prints a message; the build is the same either way.

**The new-printer module loads but is never called.** [kded](#port-kded) is in `depends` for run
time, for the new-printer module that `kded6` loads at login. The module claims
`com.redhat.NewPrinterNotification` on the system bus, the message bus shared by the whole
machine, and waits for system-config-printer's udev helper to call it when a USB printer appears.
system-config-printer is built without its udev rules, so that call never comes. A plugged-in
printer is added from the Printers page instead.
