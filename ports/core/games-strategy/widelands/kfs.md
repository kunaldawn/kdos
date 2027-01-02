## Notes

gettext's `libintl.h` maps its calls to `libintl_*` symbols musl does not carry, so `-lintl` ends
every link line.
