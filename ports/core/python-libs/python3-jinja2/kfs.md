## About
Jinja fills in text templates from Python. [libplacebo](#port-libplacebo), and through it mpv,
generates its shader code with it at build time, and [python3-sphinx](#port-python3-sphinx) and
[qutebrowser](#port-qutebrowser) use it at run time.

## Notes
Do not add `--no-build-isolation`. Jinja accepts only a flit_core older than the tree's, and the vendor
bundle carries it for pip to use during the build.
