## About
[ZLS]{.idx} is the Zig language server: a program an editor starts in the background and asks
about the Zig code you are editing.

ZLS parses Zig with the parser in Zig's standard library (`std.zig.Ast`). A tagged ZLS release
names the Zig release of the same number as both its minimum build and its minimum run-time
version (`minimum_zig_version` in `build.zig.zon`, `minimum_runtime_zig_version` in
`build.zig`).

The port builds it with the installed [zig](#port-zig), so the recipe's version and the zig
port's move together. The phase list's comment says that a mismatch reports syntax errors in
correct code.

## Flags
- `ZIG_GLOBAL_CACHE_DIR` — Zig's global cache, which holds compiled artifacts and, under `p/`,
  unpacked packages named by their hash. The recipe sets it to a directory under `$SRC_ROOT`,
  inside the build.
- `--system "$ZIG_GLOBAL_CACHE_DIR/p"` — Take every package from that directory and fetch none.
  `build.zig.zon` names four dependencies by URL and hash (known-folders, diffz, lsp-kit and
  tracy). In system mode zig reports "remote package fetching disabled" instead of reaching for
  the network.
- `-Doptimize=ReleaseSafe`, `-Dcpu=baseline` — The first asks for an optimised build with the
  safety checks kept. The second asks for code for the baseline x86-64 rather than the build
  machine's processor. Every zig port names an optimise mode and the baseline processor; see
  [zig](../../../../docs/kdos/05-developer/writing-ports.md#zig).
- `-Dpie=true` — ZLS's own option for a position-independent build, one whose code can be loaded
  at any address in memory. Upstream applies it only to the modules' `pic` setting. With
  `pie.patch` it makes the executable a PIE (position-independent executable) as well, like
  every other program in the tree (see
  [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)).
- `--strip-debug` — Run on the installed `zls`: remove the DWARF debugging information zig
  writes into the executable and keep its symbol table.

## Notes
The four dependencies are extra `source =` lines in the recipe, named `zlsdep-<name>.tar.gz`.
`unpack_zig_dep` in `build.sh` unpacks each into `$ZIG_GLOBAL_CACHE_DIR/p/<hash>`, where zig
looks for it.

The hashes in `build.sh` are copied from `build.zig.zon`. A version bump that changes a
dependency therefore changes both the recipe's URL and its hash in `build.sh`; otherwise zig
does not find the package.
