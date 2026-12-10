## About

MARISA (Matching Algorithm with Recursively Implemented StorAge) is a static, compressed trie:
a string dictionary built once and then searched by exact key, prefix, predictive completion or
id, at a fraction of the size of a hash table. [librime](#port-librime) keeps the compiled form
of each Rime dictionary in one. The tools, `marisa-build` and the lookups, read and write the
same files from a shell.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — `libmarisa.so`; upstream's default is a static archive.
- `-D BUILD_TESTING=OFF` — no tests.
- `-D ENABLE_TOOLS=ON` — the command-line tools, upstream's default, named.
- `-D ENABLE_NATIVE_CODE=OFF` — no `-march=native`, so the library runs on any x86-64 and not
  only on the CPU of the machine that built it.

## Notes

Upstream installs its targets for the `Release` configuration only, so a build type other than
`Release` installs the headers and no library.
