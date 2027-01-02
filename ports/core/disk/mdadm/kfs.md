## Notes

The Makefile assigns `CFLAGS` with `=`, so extra flags go in `CXFLAGS`; `CWFLAGS` stays as it is,
carrying the `-fwrapv` and `-fno-delete-null-pointer-checks` the code relies on.
