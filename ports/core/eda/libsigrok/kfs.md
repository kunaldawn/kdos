## Notes

`60-libsigrok.rules` only marks supported devices with `ID_SIGROK`;
`fs/etc/udev/rules.d/70-kdos-sigrok.rules` turns the mark into the `dialout` grant. VXI-11 is built
only when configure links `clnt_create`, which needs libtirpc's flags and `-D_DEFAULT_SOURCE`; the
build checks `HAVE_RPC`.
