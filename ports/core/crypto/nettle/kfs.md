## About
The low-level cryptographic library under [gnutls](#port-gnutls). [dnsmasq](#port-dnsmasq),
[chrony](#port-chrony) and [openconnect](#port-openconnect) use it too.

## Flags
- `--disable-documentation` — At the default, `auto`, the Texinfo manual is built only when
  `makeinfo` is installed, so the package would follow build order.
- `CFLAGS="$CFLAGS"` — configure appends `-ggdb3` to the flags. A value on the `make` command line
  removes it.
