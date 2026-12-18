## About

Ruby is a programming language, and this port is its interpreter, the program that runs Ruby
code. It installs `ruby` with `gem`, `irb`, `erb`, `rdoc`, `bundler` and the standard library.

In KDOS it is mostly a build tool:

- `asciidoctor`, which many ports generate their manual pages with, is a Ruby program.
- `mkvtoolnix` builds with Ruby's `rake` (its `drake` wrapper).
- `weechat` embeds it for Ruby scripts.
- `webkitgtk`, `webkitgtk6` and `ocl-icd` name it in `depends`.

It is built in `31_compilers`, after `rust`, which it needs for YJIT.

## Flags

- `--enable-shared` — build `libruby.so` and link `ruby` against it, so programs that embed Ruby,
  `weechat`'s plugin among them, share the interpreter's library. On Linux upstream's default is a
  static `libruby`, linked into `ruby` itself.
- `--disable-rpath` — do not embed a run path, a library search path recorded inside a binary, in
  `ruby` and the extension libraries. They find `libruby.so` in `/usr/lib` like any other library.
- `--disable-install-doc` — do not generate the rdoc and ri indexes, Ruby's own reference
  documentation. `make install` would build them by running rdoc over the whole standard library.
  The manual pages under `man/` still install.
- `--enable-yjit` — build [YJIT]{.idx}, Ruby's just-in-time compiler, written in Rust. A
  just-in-time compiler turns code into machine code while the program runs. `configure` turns
  YJIT on by itself whenever it finds a recent enough `rustc`, so naming the flag makes the
  interpreter the same whether or not `rust` happens to be in the chroot; `rust` is in `depends`,
  so it always is. YJIT is off at run time until `ruby --yjit` or `RUBY_YJIT_ENABLE=1` turns it on
  for a process.
- `--disable-zjit` — leave out ZJIT, Ruby's experimental method JIT, also written in Rust.
  `configure` would otherwise build it whenever the `rustc` it finds compiles Rust's 2024 edition
  and `make` is GNU make.
- `--with-gmp` — use the GMP library to speed up arithmetic on large integers (`Integer` values
  beyond a machine word). This is the default, but `configure` uses GMP only if it finds `gmp.h`.
  Without the header it builds Ruby's own bignum code with no warning, so the `gmp` port is in
  `depends`. The build log shows `checking for library containing __gmpz_init... -lgmp`.
- `--with-mantype=man` — write the manual pages as `man(7)` macros, converted from the `mdoc`
  sources by Ruby's installer. Without it, `configure` chooses between `man` and `doc` by probing
  the `nroff` it finds.

## Patches

- `pc-libs-no-ldflags.patch` — removes `${DLDFLAGS}` from the `Libs:` line of `ruby-<major>.<minor>.pc`, the file that tells `pkg-config` how to link against Ruby. With the patch, `pkg-config --libs ruby-<major>.<minor>` gives a program that embeds Ruby the library and its dependencies only, not the linker flags Ruby itself was built with (the tree's `LDFLAGS` and `--compress-debug-sections=zlib`).
- `musl-main-stack.patch` — on a Linux C library that is not glibc, measures the main thread's stack from the `[stack]` line of `/proc/self/maps`, bounded by `RLIMIT_STACK` (at most 100 MB) and by the mapping below it, instead of asking `pthread_getattr_np()`. The patch is needed because musl answers that call with the part of the stack mapped so far, a few pages at start-up, and Ruby takes it as the whole stack. A recursion that re-enters the interpreter from C, such as a block called by `map` or a nested parse, then raises `SystemStackError` short of a thousand levels under an 8 MB limit.

## Notes

`build.sh` checks, after the install, that the `openssl`, `psych`, `zlib` and `fiddle` extensions
were built. An extension is a part of the standard library written in C, and each of these four
wraps a library from another port. When that library is missing, the extension build prints only
a warning, and the installed system then fails with a `LoadError`: without `yaml.h` there is no
`psych` (and so no YAML), without `ffi.h` no `fiddle`. Each extension the `depends` line pays for
must exist, or the build stops.

Ruby compiles its own code with `-ggdb3`, which `configure` adds as `debugflags` after the tree's
flags. `build.sh` therefore passes `libruby.so` through `strip --strip-debug`, to keep the tree's
rule that no package ships debug information.

The rest of `build.sh` tidies the manual pages and the gems:

- The installer compresses `ruby.1` and `erb.1` with `gzip` whenever `gzip` is on `PATH`, so the
  package's file names would depend on the build host. `build.sh` decompresses them, matching
  every other page on the image.
- The pages `bundler`, `irb` and `rdoc` carry sit inside their library trees, where `man` never
  looks. `build.sh` copies them into `/usr/share/man`.
- The gem cache is a second copy of every bundled gem as a `.gem` archive, which only
  `gem pristine` reads. `build.sh` deletes it.
