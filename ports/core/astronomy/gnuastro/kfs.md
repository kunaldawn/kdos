## Notes

Ghostscript is a build dependency: configure defines `PATH_GHOSTSCRIPT` only when it finds `gs`,
and `pdf.c` uses it unconditionally.
