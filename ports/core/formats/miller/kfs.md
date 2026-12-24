## About
Miller (`mlr`) is a command-line tool like awk, sed, cut, join and sort for name-indexed data: CSV,
TSV, JSON, and other record formats. You address a field by its name instead of its column number.
So `mlr --icsv --opprint sort -nr price then head -n 5 shop.csv` does in one line what awk needs a
script for. Miller also converts between the formats as it goes.

It is a single Go binary, built without cgo, Go's bridge to C code.

## Notes
`go build` is pointed at `./cmd/mlr`, the main package, because the top of the source tree holds
only the regression test. The manual page is upstream's pre-generated `man/mlr.1`, installed as it
is.

The Go modules that Miller depends on come from the vendor bundle,
`miller-vendor-<version>.tar.xz`. The bundle is made by `go mod vendor` and pinned by its own
`sha256 =` line in the recipe (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
