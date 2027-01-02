## About

lm-sensors reads temperatures, fan speeds and voltages: the `sensors` command, and `libsensors`,
which [htop](#port-htop), [libksysguard](#port-libksysguard) and [mesa](#port-mesa) link.

## Flags

- `BUILD_STATIC_LIB=0` — Builds no static library.
- `LIBICONV=` — musl has iconv built in.
- `EXLDFLAGS="$LDFLAGS"` — Leaves out the makefile's `-rpath`.

## Patches

- `iconv-probe.patch` — Lets the command line set `LIBICONV`, so make does not run `ldconfig` to look for the library.

## Notes

Give both `make` lines the same variables. `ETCDIR` is compiled into the library as the place of
`sensors3.conf`.

`build.sh` removes `sensors-detect`, which probes I/O ports and SMBus addresses. udev loads the
drivers instead. `fs/etc/modules-load.d/kdos-hwmon.conf` names the three that declare no modalias,
and udev never loads such a driver.
