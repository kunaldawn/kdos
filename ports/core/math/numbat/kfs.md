## About

[numbat]{.idx} is a calculator whose type system knows physical units. It adds a length to a
length, converts metres per second to kilometres per hour, and refuses to add a voltage to a
resistance, which `bc` does without complaint. You can use it as an interactive shell or as a
one-shot command (`numbat -e '...'`).

The recipe writes a desktop entry for it, the file that lists a program in the application menu.
The entry opens numbat in a terminal and is named Numbat. The plain name Calculator would put it
ahead of KCalc and Kalk for anyone typing "calc".

## Flags

- `-C target-feature=-crt-static` — links the program against musl, the C library, dynamically:
  the program loads the shared library when it starts instead of carrying its own copy. Rust's
  musl target links statically unless told otherwise. Every cargo build in the tree sets the flag,
  and preflight fails one that does not (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
- `--bin numbat` — builds only the `numbat` program from the workspace, the source tree's group of
  Rust packages. Its other members are the language library and the exchange-rate crate that the
  program links.

## Notes

The crates, Rust's name for the libraries a program depends on, come from the vendor bundle,
`numbat-vendor-<version>.tar.xz`. The recipe pins the bundle with its own `sha256 =` line, and
`build.sh` unpacks it at the top of the tree. cargo then builds `--frozen --offline` from it (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The unit, constant and function definitions are Numbat source files, the `modules` tree. The
library compiles a copy into the binary, and the program also looks for modules on disk, in this
order:

1. `NUMBAT_MODULES_PATH`
2. `~/.config/numbat/modules`
3. `/usr/share/numbat/modules`, which `build.sh` fills from the same release

A module found on disk is used ahead of the compiled-in copy, so the installed tree and the binary
must come from the same version.

The default features are built, so numbat fetches the European Central Bank's daily exchange rates
over the network. The interactive shell starts the download in the background when it opens, and a
one-shot command fetches when a calculation first uses a currency. `fetching-policy` under
`[exchange-rates]` in `~/.config/numbat/config.toml` changes that, and `never` turns it off.

Upstream's release profile sets `strip = true`, so cargo builds the binary without its symbol
table, the list of function and variable names that a debugger reads.
