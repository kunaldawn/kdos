## About

xhost edits the list of who may connect to an X server. GParted's launcher uses it to let root draw
on [Xwayland](#port-xwayland), and removes the entry afterwards.

## Flags

- `--disable-secure-rpc` — Those entries need libtirpc, and nothing here uses them.
- `--with-localedir=no` — Keeps gettext off. With GNU gettext's `libintl.h`, the calls become
  `libintl_gettext`, which the link does not find.
