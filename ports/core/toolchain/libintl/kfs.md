## About
GNU's libintl alone, from the [gettext](#port-gettext) source. musl has `gettext()` but not the
`libintl_` names some programs call; see
[Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).

## Flags
- `--enable-nls` — The next switch works only with this one.
- `--with-included-libintl` — Build the copy in the source, whatever the C library has.
- `--disable-java`, `--disable-csharp` — Leave out both bindings.

## Notes
- Build and install `intl/` only. The rest of `gettext-runtime` belongs to gettext, and two packages cannot own
  one path.
- Delete `libintl.h` from the package: `/usr/include/libintl.h` is musl's.
