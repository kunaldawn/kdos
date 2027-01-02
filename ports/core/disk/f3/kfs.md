## Notes

`-largp` goes in `LDFLAGS`, the only variable f3's link lines read; musl has no argp, and the
Makefile adds `-largp` only off Linux.
