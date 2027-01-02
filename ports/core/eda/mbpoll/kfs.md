## About

mbpoll reads and writes the registers of a Modbus device, over a serial line or TCP, from the
command line. It is built on [libmodbus](#port-libmodbus).

## Flags

- `-DMBPOLL_CUSTOM_RTS_GPIO=OFF` — On, the default, it would install the program setuid root if
  libpiduino were ever a port.
- `-DMBPOLL_VERSION_OVERRIDE=$version` — Sets the version the patch lets through.

## Patches

- `version-override.patch` — Uses a given version before asking git; from a tarball mbpoll would call itself 1.0.
