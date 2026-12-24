## About
[Typst]{.idx} is a markup-based typesetting system. You write a document as a `.typ` text file,
and one program compiles that source to PDF, PNG, SVG or HTML. When the source has an error,
Typst reports it with the line it is on. It is a single small program, where
[TeX Live](#port-texlive) is gigabytes to install.
[kdos-kfs](#port-kdos-kfs), the port that ships this book, needs it to typeset the book's PDF.

Typst finds the system's fonts through the configuration of fontconfig, the library that lists
the fonts installed on a Linux system. The `fontdb` crate (a crate is a Rust library) reads that
configuration itself, and typst does not link libfontconfig. As a result typst sees the font
directories the rest of the system does, plus the few fonts it embeds.

`typst` links the system [openssl](#port-openssl) (`libssl.so`, `libcrypto.so`) for its HTTPS
downloads of Typst Universe packages. A document asks for one of those packages with an
`@preview/` import.

## Flags
- `--bin typst` — Build only the `typst` executable of the workspace, which is the set of
  Rust packages the source tree holds.
- `--no-default-features`, `--features embedded-fonts,http-server` — Name the features, which
  are the optional parts of a Rust package, instead of taking the defaults. The two named are
  `typst-cli`'s default set. `http-server` is the local live-reload server behind `typst watch`
  and HTML export. `embedded-fonts` builds in typst's own fonts; `typst-cli` also asks
  `typst-kit` for them directly, so they are in the binary either way. Two features stay off:
  `self-update`, which lets the program replace itself, and `vendor-openssl`, which compiles a
  private OpenSSL. Any feature upstream adds to its defaults also stays off until the recipe
  names it.
- `GEN_ARTIFACTS="$PWD/gen"` — When this variable is set, `typst-cli`'s build script writes the
  manual pages and the bash, zsh and fish completions into the directory it names. The install
  lines in `build.sh` take them from there.

## Notes
`-C target-feature=-crt-static` matters here beyond the usual reason. The flag makes the
program link dynamically, so its libraries are loaded when it starts. Without it the musl target
links statically, with the libraries copied into the program. Linked statically, `openssl-sys`,
the crate that binds OpenSSL, takes `libcrypto.a`, whose compression code calls zlib. A static
archive records no dependency of its own, so the link fails on zlib's symbols. Linked
dynamically, `libcrypto.so` names `libz` itself. See
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
