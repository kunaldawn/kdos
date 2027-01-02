## About

Valkey is an in-memory key-value store, the BSD-licensed fork of Redis 7.2. It speaks the same
protocol and also installs the `redis-*` names.

## Flags

- `MALLOC=libc` — uses musl's allocator, not the bundled jemalloc.
- `-DUSE_MALLOC_USABLE_SIZE` — counts memory with musl's `malloc_usable_size`.
- `-Wno-error=deprecated-declarations` — `tls.c` calls a function that OpenSSL 4.1 deprecates, and upstream makes that warning an error.
