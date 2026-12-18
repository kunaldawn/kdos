## About

[SeqKit]{.idx} is a toolkit for FASTA and FASTQ files, two plain-text formats that hold
biological sequences such as DNA. It is one Go program that counts, filters, samples, deduplicates,
converts, locates and rewrites sequences. It is fast enough to be the tool a sequence pipeline
starts with, before anything is aligned or searched.

## Flags

- `CGO_ENABLED=0` — Build a pure-Go program, with no C compiler and no C libraries involved.
  cgo is the part of Go that calls C code, and seqkit binds no C library.
- `-mod=vendor` — Build from the `vendor/` tree that the second tarball unpacks, so Go downloads
  no modules during the build.
- `-ldflags "-s -w"` — Leave out the symbol table and the DWARF data, which is the debugging
  information. The Go linker otherwise writes both, and `kpkg` does not strip them; see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go).
- `-o out/seqkit` — Write the binary into a directory of its own. The program's source is the
  package directory `./seqkit`, which has the same name as the binary. `go build -o seqkit` would
  write the binary inside that directory rather than over it, and `install` would then find a
  directory where it expects the program.

## Notes

- **The modules are vendored.** The Go modules that seqkit depends on come with the port as a
  second tarball, so the build needs no network. The recipe sets `vendoring = go`, so
  `ports/fetch` runs `go mod vendor` against the source and packs the result as
  `seqkit-vendor-<version>.tar.xz`. That file is the second `sha256 =` line: a generated bundle is
  held to its hash like any download. The first line of `build.sh` unpacks it into the source
  tree. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
- **The bundle carries fonts.** Among the vendored modules are Go packages that embed the
  Liberation faces, built as upstream publishes them. They are one of the exemptions in
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
