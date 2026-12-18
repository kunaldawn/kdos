## About
ripgrep is a search tool for the command line, and its program is `rg`. It searches a directory
tree, line by line, for a regular expression, a pattern that describes text. By default it skips
what `.gitignore` and `.ignore` files exclude, and hidden and binary files.

The port builds it with PCRE2 support, so `rg -P` takes Perl-compatible patterns with look-around
and backreferences. It generates the manual page and the bash, zsh and fish completions from the
built binary.

## Flags
- `--features 'pcre2'` — Build in the PCRE2 engine behind `-P`/`--pcre2`. ripgrep's default
  build has only its own regex engine.
- `PCRE2_SYS_STATIC=0` — Tell the `pcre2-sys` crate (a Rust library package) to link the
  system's `libpcre2-8` through pkg-config, the tool a build asks where an installed library is.
  Without the setting, its build script assumes a static build, one that copies its libraries into
  the program, on any [musl](../../../../docs/kdos/06-reference/glossary.md#musl) target. It then
  compiles the PCRE2 copy it carries into the binary. The [pcre2](#port-pcre2) port's updates
  never reach that copy.

## Notes
`rg` is built from a
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`ripgrep-vendor-<version>.tar.xz`, an archive of the Rust crates it depends on. `ports/fetch`
makes it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The installed binary NEEDs `libpcre2-8.so.0`, which means it loads that shared library when it
starts. A binary that does not has fallen back to the bundled copy.
