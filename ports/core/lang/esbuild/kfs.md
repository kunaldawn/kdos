## About
[esbuild]{.idx} bundles and minifies JavaScript and TypeScript. Bundling joins many source files
into one, and minifying rewrites the code to take fewer bytes.

It is one Go program. The recipe builds it with cgo (Go's way of calling C code) off, from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle).

[chromium](#port-chromium) is the reason for the port. Its build deletes every ELF file in its
source tree, ELF being the format of compiled programs and libraries on Linux. It then links
`/usr/bin/esbuild` into the DevTools front end's `third_party/esbuild` in place of the deleted
one.

## Flags
- `-mod=vendor` — Build from the `vendor/` directory that the vendor bundle unpacks into the
  source, never from the module cache or the network.
- `-trimpath` — Leave the build directory's paths out of the binary. The tree's exported
  `GOFLAGS` carries it already; see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go).
- `-ldflags "-s -w"` — Leave the symbol table and the DWARF debugging information out of the
  binary. Both are data a debugger reads, and the program runs without them. The Go linker
  writes both by default, and `kpkg` does not strip them.

## Notes
`series` holds the port at one exact release. It is the release that the DevTools front end's
`DEPS` file in the Chromium source pins its esbuild to (the `infra/3pp/tools/esbuild` package).
The version checker offers no other release while `series` names it (see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering)).
A Chromium release that moves the pin needs `version` and `series` moved to match.
