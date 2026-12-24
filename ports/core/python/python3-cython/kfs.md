## About
[Cython]{.idx} is a compiler. It takes Python code with optional C type declarations and turns
it into C extension modules, which are compiled code that Python can import. Many of the tree's
Python packages with C code need it to build, [numpy](#port-numpy), [pandas](#port-pandas),
[scipy](#port-scipy), [python3-lxml](#port-python3-lxml) and
[python3-debugpy](#port-python3-debugpy) among them.

It is a port, not a member of each consumer's vendor bundle. Each consumer builds with
`--no-build-isolation`, so it uses the Cython that is already installed. With isolation, pip
would fetch Cython and the rest of the backend chain from PyPI, the Python Package Index, into
a temporary environment for every build. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

## Notes
The Cython release here decides what the consumers' `.pyx` sources, the files Cython compiles,
must accept. Two ports show the effect:

- [python3-debugpy](#port-python3-debugpy) carries a patch for it.
- [python3-meshtastic](#port-python3-meshtastic) skips dbus-fast's optional Cython build,
  because dbus-fast declares a Cython older than this one.
