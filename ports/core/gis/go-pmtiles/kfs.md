## About

go-pmtiles is the reference tool for PMTiles. PMTiles is an archive format that holds map tiles,
the small square pieces a map is cut into, in a single file. The port installs one program,
`pmtiles`. Its subcommands include these:

- `show` and `verify` inspect an archive.
- `tile` reads one tile out of an archive.
- `convert` turns an MBTiles database into an archive.
- `extract` cuts a region or a range of zoom levels out of a larger archive.
- `serve` serves the tiles over HTTP.

KDOS carries it for what it does with a file already on the disk. Running `extract` against a
hosted planet archive is its network use, and that is not why it is here.

The build is the plain Go shape of
[writing-ports.md](../../../../docs/kdos/05-developer/writing-ports.md#go), with every switch
canonical.

## Notes

The build does not download the Go modules, the libraries the program depends on. `ports/fetch`
runs `go mod vendor` against the release and packs the module `vendor/` tree into
`go-pmtiles-vendor-<version>.tar.xz`. That archive has its own `sha256 =` line in the recipe,
which holds it like any other source. `build.sh` unpacks it into the source tree and builds with
`-mod=vendor`, which tells Go to use that tree (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The program is built as `out/pmtiles`, not `pmtiles`. The source tree has a `pmtiles/` package
directory, and `go build -o pmtiles` would write the binary inside it.
