## About

The Printers page of System Settings, the print queue window and the printer applet, over
[cups](#port-cups).

## Flags

- `-D SCP_INSTALL=OFF` — no "Install It" button, which needs PackageKit.

## Notes

- [system-config-printer](#port-system-config-printer) must stay in `depends`. Its D-Bus service
  recommends the drivers; without it the page shows a warning.
- configure reports a missing `smb` backend. That is expected: nothing links samba's `smbspool` into
  CUPS, so a printer shared from Windows cannot be added.
- kded loads the new-printer module, and nothing calls it: system-config-printer is built without its
  udev rules. A printer you plug in gets no notice; add it on the Printers page.
