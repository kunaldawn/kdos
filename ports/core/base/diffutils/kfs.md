## About
GNU diffutils is `diff`, `cmp`, `diff3` and `sdiff`. Configure scripts run `diff`, and some builds
check their own output with `cmp`, so `20_selfhost` already rebuilds it as a package. Without it
[bzip2](#port-bzip2)'s build stops.

## Flags
- `--enable-threads=posix` — Name POSIX threads, which configure also picks by itself on Linux.
