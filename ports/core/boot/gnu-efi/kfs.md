## Notes

`-Wl,` is stripped from `LDFLAGS` because its makefiles link with `ld` itself, which rejects the
compiler-driver spelling.
