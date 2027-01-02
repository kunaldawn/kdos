## Notes

With the tests off, configure never defines the `HAVE_VALGRIND` conditional and refuses to finish;
the two values on the configure line settle it. The makefiles put `-Werror` ahead of `CFLAGS`, so
`-Wno-error` is required.
