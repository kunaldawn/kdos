## About
libstoragemgmt manages RAID controllers, storage arrays and local disks of any maker, with the `lsmcli`
command and the `lsmd` daemon. [udisks2](#port-udisks2) uses it.

## Flags
- `--without-test` — The tests need `check` and `chrpath`, which are not ports.
- `--without-smispy`, `--without-ledmon` — pywbem and ledmon are not ports; the default stops without ledmon.
- `--with-bash-completion-dir=/usr/share/bash-completion/completions` — Otherwise it can fall back to
  `/etc/bash_completion.d`.
- `--with-systemdsystemunitdir=no`, `--with-systemd-sysusersdir=no`, `--with-systemd-tmpfilesdir=no` — No
  systemd files.

## Notes
- **The service script makes `/run/lsm/ipc`**, which systemd's file would have made. `lsmd` exits when it
  cannot write there. The script must run after `01_udev.sh`, whose database the local-disk plugin
  reads.
- **`postinstall.sh` makes the `libstoragemgmt` account.** Without it `lsmd` runs every plugin as root.
- **`-Wno-error` goes in `CFLAGS`**, which comes after the `-Werror` that `configure.ac` puts in
  `CPPFLAGS`.
