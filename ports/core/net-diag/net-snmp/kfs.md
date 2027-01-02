## About
The SNMP library, tools and agent, with which a UPS, a switch or a printer is read over the network.
nut's SNMP driver, hplip and powerman link the library.

## Flags
- `LDFLAGS=` — configure writes its `LDFLAGS` into `net-snmp-config` and the `.pc` files, so every
  program built against the library would inherit them. `make` gets the tree's flags instead.
- `--with-defaults` — configure otherwise asks questions at the terminal.
- `--enable-blumenthal-aes` — Offer AES-192 and AES-256.
- `--with-nl` — Without libnl, `snmpd` answers `ipDefaultRouterTable` empty.
- `--without-pcre` — configure looks for PCRE 1, which is not a port.
- `--without-perl-modules`, `--disable-embedded-perl`, `--without-python-modules`,
  `--disable-scripts` — No Perl or Python binding, and no Perl scripts.

## Notes
- configure drops OpenSSL and libnl without an error. The two `grep` lines after it stop the build.
- Keep `-j1` for the install, whose rules race.
- `71_snmpd.sh` starts nothing until `/etc/snmp/snmpd.conf` exists. The package does not ship one.
