## About

Net-SNMP is the [SNMP]{.idx} toolkit. SNMP, the Simple Network Management Protocol, is how a
program reads and sets values on a network device. A MIB (Management Information Base) file
describes the values a device offers. The package holds:

- the `libnetsnmp` library;
- the command-line tools (`snmpget`, `snmpwalk`, `snmpset`, `snmptrap` and the rest);
- the agent `snmpd`, the program that answers SNMP requests about the machine it runs on;
- the trap receiver `snmptrapd`, which listens for the notices (traps) that devices send;
- the MIB files.

On KDOS it is how a network UPS card, a managed switch or a printer is read. nut's SNMP driver,
hplip and powerman link the library.

## Flags

- `LDFLAGS=` — runs configure with an empty `LDFLAGS`, the variable that holds options for the
  linker, and `build.sh` passes the tree's flags to both `make` calls instead. The configure
  script writes its `LDFLAGS` into `net-snmp-config --ldflags` and `--libs` and into the
  `Libs.private` lines of `netsnmp.pc` and `netsnmp-agent.pc`. Other programs read those to learn
  how to link the library, so a program built against the installed library would inherit the
  tree's linker flags. Given to `make`, the flags apply to this build alone.
- `--with-defaults` — takes the default for every value configure would otherwise prompt for at
  the terminal. An unattended build cannot answer a prompt. The prompted values the recipe does
  set are given beside it: `--with-default-snmp-version=3`, `--with-sys-contact=root@localhost`,
  `--with-sys-location=unknown`, `--with-logfile=/var/log/snmpd.log` and
  `--with-persistent-directory=/var/lib/net-snmp`.
- `--with-openssl` — does the USM authentication and encryption of SNMPv3 with OpenSSL's
  libcrypto. USM is SNMPv3's User-based Security Model.
- `--enable-blumenthal-aes` — offers AES-192 and AES-256 privacy as well as AES-128, following the
  Blumenthal draft. Privacy is SNMP's word for encryption.
- `--enable-ipv6` — builds the IPv6 transports.
- `--with-nl` — builds the netlink code that depends on libnl. Netlink is the kernel interface a
  program uses to read network state. Of the default MIB modules, IP-MIB's `ipDefaultRouterTable`
  is read from the kernel's routing table this way; without libnl, `snmpd` answers that table
  empty.
- `--without-pcre` — builds without PCRE, a regular expression library. `snmpd.conf`'s `proc`
  directive then takes no regular expression, and the interface and filesystem filters fall back
  to the C library's POSIX `regex.h`. KDOS passes the flag because the configure script looks for
  PCRE1's `pcre.h`, which is not a port; [pcre2](#port-pcre2) installs `pcre2.h`, which Net-SNMP
  does not use.
- `--without-elf` — links no libelf. On Linux configure's ELF check does nothing anyway: Linux is
  among the hosts that do not use `nlist()`, the one thing it would link libelf for.
- `--without-rpm` — together with `--without-mysql`, `--without-libwrap` and `--without-systemd`,
  builds no RPM package table in the host MIB, no MySQL trap storage, no TCP wrappers and no
  systemd notification. None of those is a port, and KDOS has no systemd; see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd).
- `--without-perl-modules` — together with `--disable-embedded-perl`, `--without-python-modules`
  and `--disable-scripts`, builds no Perl or Python binding, no Perl interpreter inside `snmpd`,
  and none of the Perl scripts (`mib2c`, `snmpconf`, `tkmib` and others).

## Notes

A configure script can drop an optional feature without stopping when it does not find the library
the feature needs. To catch that, `build.sh` checks `net-snmp-config.h` after configure for
`HAVE_LIBCRYPTO` and `HAVE_LIBNL3`, so a build that silently lost OpenSSL or libnl stops there.

The install runs with `make -j1`, which means one job at a time, because its rules race each other
under a parallel make.

The recipe writes a service script, `/etc/init.d/71_snmpd.sh`. The script skips the agent until
`/etc/snmp/snmpd.conf` exists and is not empty. The file is not shipped, and an agent with no
access lines answers nobody. Once started, `snmpd` runs in the foreground (`-f`) under the
supervisor and logs to syslog's daemon facility (`-Lsd`); see
[rcS and the service scripts](../../../../docs/kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts).
`snmptrapd` has no script.
