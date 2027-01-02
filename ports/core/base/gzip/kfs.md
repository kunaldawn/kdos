## About
GNU gzip reads and writes `.gz` files. The package also holds `gunzip`, `zcat`, `zgrep`, `zless` and
the other `z` tools. It replaces the copy that [the bootstrap](#03-bootstrap-060-gzip) built.

## Notes
Keep [less](#port-less) in `depends`. configure installs `zless` only when it finds `less`, so a
`--port-jobs` run could build the package without it.

`zgrep` has the path of the `grep` that configure found compiled in, and tests that it is GNU's.
