## Notes

`LIBDIR` must be absolute. The install rules join `$(DESTDIR)$(LIBDIR)` with no separator, so a
relative value packages headers and nothing else; the default is `lib64`.
