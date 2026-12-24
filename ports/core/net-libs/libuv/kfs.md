## About

libuv is the cross-platform asynchronous I/O library written for Node.js. Asynchronous I/O lets
a program start many reads and writes and carry on working while it waits for them. The core of
libuv is an event loop over epoll, the Linux kernel's interface for watching many files and
sockets at once. Around the loop it offers timers, TCP and UDP sockets, pipes, child processes
and signal handling. File system operations and `getaddrinfo` lookups run on a thread pool, a
set of worker threads.

In the tree it is linked by [cmake](#port-cmake), [nodejs](#port-nodejs) (`--shared-libuv`, in place
of the copy in Node's own source tree), [neovim](#port-neovim), [libwebsockets](#port-libwebsockets)
and [fcitx5](#port-fcitx5). It is built in `30_foundation`, the phase cmake is built in. cmake
depends on it, so every CMake recipe of a later phase needs it installed.

The release tarball from `dist.libuv.org` carries `configure.ac` and `Makefile.am` but no generated
`configure` script. `build.sh` therefore first runs upstream's `autogen.sh`, which runs
`libtoolize`, `aclocal`, `autoconf` and `automake` to generate it. That is why the recipe depends
on [autoconf](#port-autoconf), [automake](#port-automake) and [libtool](#port-libtool).

## Flags

- `-g0` — tell the compiler to write no debugging information. `build.sh` adds it to the
  exported `CFLAGS`, the variable that holds the C compiler's options. libuv's `configure.ac`
  appends `-g` to its own `AM_CFLAGS`, which automake puts before the user's `CFLAGS` on every
  compile line of the library. `-g0` comes later on the line and cancels it. The tree's own
  `CFLAGS` carry no `-g`.
