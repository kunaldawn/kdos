## About
ccache keeps compiler results, so the same compile need not run twice. The build uses it; see
[The compiler cache](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-compiler-cache).

## Flags
- `-DDEPS=LOCAL` — Stop on a missing library; the default downloads it.
- `-DDEP_FMT=BUNDLED` — [fmt](#port-fmt) is a later port, and a rebuild would link it.
- `-DCCACHE_DEV_MODE=OFF` — A `CI` variable would turn on `-Werror`.
- `-DREDIS_STORAGE_BACKEND=OFF` — hiredis is not a port.
- `-DENABLE_DOCUMENTATION=OFF` — See [ccache-manual](#port-ccache-manual).

## Notes
`/usr/lib/ccache` needs a link per compiler: one without a link runs uncached, with no warning.
