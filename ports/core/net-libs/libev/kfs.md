## About
libev is a small C library that waits for events: a socket with data to read, a timer that has run
out, a child process that has ended. On Linux it asks the kernel through epoll. The one program in
the tree written over it is `indiserver`, the telescope server of [libindi](#port-libindi).

## Notes
- **`event.h` is deleted from the package.** libev installs a header of that name for programs
  written to libevent's older interface, and [libevent](#port-libevent) installs its own at the
  same path. Two packages cannot own one file. A program that wants libev includes `ev.h`.
- **There is no pkg-config file.** A build that needs libev finds it by its header and its
  library, `ev.h` and `-lev`.
