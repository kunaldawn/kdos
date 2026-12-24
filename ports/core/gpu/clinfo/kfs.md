## About

clinfo is a command-line program that reports on OpenCL, the standard interface for running
calculations on a graphics card or a processor. It lists every OpenCL platform (an installed
implementation) the ICD loader finds and every property of every device on it. The ICD loader is
the library that finds the installed implementations at run time.

In KDOS, [kinfocenter](#port-kinfocenter) runs clinfo at run time to fill its OpenCL page, which is
empty without it. clinfo links `libOpenCL` from [ocl-icd](#port-ocl-icd) and compiles against the
headers of [opencl-headers](#port-opencl-headers).

## Notes

The `Makefile` puts `-g -pedantic -Werror` into `CFLAGS` only when `CFLAGS` is unset. The tree
always exports `CFLAGS`, so the build takes the release flags and produces no debug information.

`MANDIR` is named on the install line because upstream's default, `$(PREFIX)/man`, is not where
`man` looks. With it, the manual page goes to `/usr/share/man/man1`.

Upstream installs the program with mode `0555` and the page with mode `0444`. Both are modes the
[package lint](../../../../docs/kfs/17-appendices/glossary.md#package-lint) accepts.

`LICENSE` is a CC0 waiver that refers to the full legal code in `legalcode.txt`. `kpkg` copies
only files whose names begin with `LICENSE`, so `build.sh` installs `legalcode.txt` beside it.
