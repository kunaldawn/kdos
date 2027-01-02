## About

Baloo indexes your files and answers searches by name, tag and content. KRunner and
[dolphin](#port-dolphin) search through it. The indexer, `baloo_file`, starts with the session
unless `baloofilerc` has `Indexing-Enabled=false`.

## Flags

- `-D BUILD_INDEXER_SERVICE=ON` — Upstream's default, named: without it nothing fills the index.

## Notes

Without `sys/inotify.h`, the configure leaves out the indexer, the KIO workers and the tools in
silence, and no CMake switch can require it. `build.sh` therefore checks for `baloo_file`.

`build.sh` removes the systemd unit, and its CPU and memory limits with it. `baloo_file` sets its
own nice 19 and idle I/O class.
