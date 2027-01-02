## About

perf is the Linux kernel's own [profiler]{.idx}: it samples where the processors spend their time, counts
events and records tracepoints. It is `tools/perf` of the [linux](#port-linux) port's tarball.

## Flags

- `LDFLAGS` — Adds `--strip-debug`, because perf's own libraries add `-g` after the tree's flags.
- `EXTRA_CFLAGS` — Carries the tree's flags, which perf's makefile does not read from `CFLAGS`.
- `prefix=/usr` — Compiled in, to find perf's helpers; the default is the build user's home.
- `BUILD_BPF_SKEL=1` — Builds the BPF programs behind `perf lock contention` and `--off-cpu`.
- `NO_LIBLLVM=1` — Keeps every LLVM library from loading at each start; libdw and capstone do its work.
- `NO_BACKTRACE=1` — musl has no `execinfo.h`.
- `NO_MYPY=1` — With `NO_PYLINT` and `NO_SHELLCHECK`, keeps the build from running a checker that
  another port installed.
- `USE_ASCIIDOCTOR=1` — The DocBook route exceeds a limit of libxslt on `perf-c2c`.

## Notes

- **The version and the hash must be linux's.** A perf from another kernel misreads records without an
  error, so preflight fails when they differ.
- **perf drops a feature when its library is missing**, and says so only in the log: slang, capstone,
  numactl, zlib, xz and zstd. Keep them in `depends`.
- **Rebuild perf when Python's minor version changes.** `perf script foo.py` imports the `perf` module,
  which is built for one version. Without setuptools perf leaves it out, so `build.sh` checks.
