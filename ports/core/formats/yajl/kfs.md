## About
YAJL (Yet Another JSON Library) is a small C library that reads and writes JSON. Its parser is
event-driven: a program gives it callbacks and it reports each value as it reads it, so a document
need not fit in memory at once. It also carries a tree API, and installs the `json_reformat` and
`json_verify` tools. In this tree [raptor2](#port-raptor2) uses it for its JSON parser; its JSON
serializer does not need it.

## Patches
- `cmake4-target-file.patch` — In `reformatter/CMakeLists.txt` and `verify/CMakeLists.txt`, replaces the read of each tool's `LOCATION` target property, which CMake 4 refuses, with the generator expression `$<TARGET_FILE:…>` in the post-build command that copies the tool into the build's output directory. Without the patch, configuring stops.

## Notes
The release declares `CMAKE_MINIMUM_REQUIRED(VERSION 2.6)`, the oldest CMake it claims to
support. The tree's CMake refuses a value that old unless `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`
raises the floor, so `build.sh` passes it.

The project always builds and installs both libraries: the shared `libyajl.so` and the static
`libyajl_s.a` the two tools link. It has no switch to leave the archive out.

Its `yajl.pc`, the file pkg-config reads to find the library, is installed in
`/usr/share/pkgconfig`, not `/usr/lib/pkgconfig`. pkg-config searches both.
