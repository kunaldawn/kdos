## Notes

`--with-localedir=no` keeps gettext off. configure finds musl's gettext in libc while the gettext
port's `libintl.h` renames every call, and `cxpm` then fails to link. `sxpm` and `cxpm` are built
only when libXt and libXext are found.
