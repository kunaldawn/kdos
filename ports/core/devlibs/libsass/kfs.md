## About

libsass compiles Sass stylesheets to CSS. [sassc](#port-sassc) links it, and
[breeze-gtk](#port-breeze-gtk) and [kde-gtk-config](#port-kde-gtk-config) run sassc at build time.
Nothing uses it at run time.

## Notes

The archive has no `configure` and no `VERSION` file. `LIBSASS_VERSION` must be set while
`autoreconf` runs, or `libsass.pc` and `libsass_version()` report the version as `[na]`.
