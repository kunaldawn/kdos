## About
libevent is a library for programs that wait on many things at once. It runs callbacks
(functions the program hands it) when a file descriptor becomes ready, a timer expires or a
signal arrives. A file descriptor is a program's handle for an open file or connection. libevent
does this over the kernel's own mechanism (epoll on Linux), and adds buffered I/O, DNS, HTTP and
RPC layers on top.

[tmux](#port-tmux), [transmission](#port-transmission), [firefox-esr](#port-firefox-esr) and
[thunderbird](#port-thunderbird) are among the ports that link it.

## Flags
- `--enable-openssl` — Build `libevent_openssl`, the TLS (encryption) layer for libevent's
  buffered events. It is the default of configure, the script that prepares the build. With it,
  configure stops with an error when it cannot find OpenSSL, through `pkg-config` or by linking
  `SSL_new`; `--disable-openssl` is the only way to build without it. [openssl](#port-openssl)
  is in `depends` because the build needs it.
- `--disable-samples` — Build none of the example programs under `sample/`.
