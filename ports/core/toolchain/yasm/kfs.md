## About
Yasm is an assembler: a program that turns assembly language, the human-readable form of
processor instructions, into object files a linker can use. It covers the x86 and AMD64
instruction sets. It is a rewrite of NASM that accepts both NASM and GAS syntax and writes ELF,
COFF, Mach-O, Win32/64 and other object formats.

In KDOS one port needs it: [veracrypt](#port-veracrypt). Its makefile sets `AS := yasm` to
assemble the x86 implementations of its ciphers and hashes.

The source is the tag archive from GitHub, which holds the tree as it is in git. That means it
has no `configure` script, no `Makefile.in`, and no generated x86 instruction tables. `build.sh`
therefore runs upstream's `autogen.sh`. That script runs `aclocal`, `autoheader`, `automake` and
`autoconf`, the tools that generate `configure` and `Makefile.in`, and then runs
`configure --enable-maintainer-mode` with the arguments given to it. This is why
[autoconf](#port-autoconf) and [automake](#port-automake) are in `depends`, the recipe's list of
packages the port needs.

## Flags
- `ac_cv_header_stdc=yes` — answers configure's "ANSI C header files" check in advance. yasm's
  `configure.ac` calls `AC_HEADER_STDC` and stops with "Standard (ANSI/ISO C89) header files are
  required" unless `ac_cv_header_stdc` is `yes`. The tree's autoconf treats `AC_HEADER_STDC` as
  obsolete and never sets that variable. Without the answer, the configure that `autogen.sh`
  generates refuses to run.
- `--enable-python` — uses Python in the build, and stops configure when no Python is found. The
  build runs `modules/arch/x86/gen_x86_insn.py` to generate `x86insn_nasm.gperf`,
  `x86insn_gas.gperf` and `x86insns.c`. Without Python the makefile copies the two `.gperf` files
  from the source tree instead and has no rule for `x86insns.c`, and the tag archive has none of
  the three. [python3](#port-python3) is in `depends` for this.
- `--disable-python-bindings` — builds no Python module for libyasm. This is configure's default,
  so the switch only states it. The bindings would also need Cython and the Python headers.
- `XMLTO=:` — sets the `xmlto` command to `:`, the shell command that does nothing. This turns
  off the rules that regenerate the manual pages from their DocBook sources. The archive carries
  the finished pages, `yasm.1` and the `yasm_*.7` pages, and they are installed as they are,
  whether or not the [xmlto](#port-xmlto) port is in the build root.
- `-j1` — builds and installs with one job at a time. The build environment exports
  `MAKEFLAGS=-j$KDOS_JOBS` (`script/env/common.env`), and a `-j` on the command line overrides
  it, for both `make` and `make install` here.

## Notes

Repology, a site that tracks package versions and their security advisories, matches 21
advisories against 1.3.0: CVE-2021-33454 to CVE-2021-33468, CVE-2023-30402, CVE-2023-31972 to
CVE-2023-31975 and CVE-2023-51258. They are crashes, leaks and overflows found by fuzzing the
assembler, which means feeding it malformed source until something breaks. Several are disputed
as bugs rather than vulnerabilities. yasm has made no release since 1.3.0, and neither Alpine nor
Debian patches them.

yasm runs only at build time, on the assembly sources of the port being built,
[veracrypt](#port-veracrypt) here. The input that triggers these faults is therefore not
untrusted.
