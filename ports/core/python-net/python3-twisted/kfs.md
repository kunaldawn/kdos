## About

Twisted is Python's event-driven networking library. [kajongg](#port-kajongg) runs its game server
on it, and [deluge](#port-deluge) is built on it.

## Notes

- The bundle holds one thing the build uses, `hatch-fancy-pypi-readme`. It goes into
  `$SRC_ROOT/backends`, on `PYTHONPATH`, so none of it reaches the package.
- TLS, SSH, HTTP/2 and serial ports need libraries that are not in `depends`. Twisted raises
  `ImportError` only when a program uses one.
- Do not remove the `test` packages: other Twisted modules import them.
