## About
fd finds files by name. It is a faster and simpler `find` that skips hidden files and what
`.gitignore` excludes.

## Flags
- `--features use-jemalloc` — allocate with the crate's own copy of jemalloc; musl's `malloc` takes
  one global lock, which slows the parallel search.
