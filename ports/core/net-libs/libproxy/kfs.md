## About

libproxy tells a program which proxy to use for a URL. It reads the environment, Plasma's proxy
settings or a PAC script. [signon-ui](#port-signon-ui) links it.

## Flags

- `-Drelease=true` — without it configure tries to install a git hook into the source.
- `-Dconfig-gnome=false` — needs GNOME's schemas.
- `-Dconfig-xdp=false` — asks the Flatpak portal.
- `-Dpacrunner-duktape=true` — run PAC scripts with [duktape](#port-duktape).

## Notes

Keep `-Dcurl=true`. Without it a PAC script is never fetched, and every request goes direct.
