## About
Jinja is a template engine for Python: it fills the placeholders in a text template to produce
the finished text. Its templates have variables, loops, conditions and inheritance. Jinja
compiles each one to Python code, and escapes HTML through
[python3-markupsafe](#port-python3-markupsafe).

KDOS needs it mostly at build time, where other ports generate files with it:

- libplacebo passes every C file under its `src/shaders/`, and its `renderer.c` and
  `shaders.c`, through `tools/glsl_preproc`. That is a Python preprocessor which renders their
  GLSL blocks (shader code) into C from Jinja templates. Its own copy of Jinja,
  `3rdparty/jinja`, is an empty submodule in its release archive, so
  [libplacebo](#port-libplacebo), and through it mpv, needs this port.
- [libcamera](#port-libcamera), [fwupd](#port-fwupd) and [libei](#port-libei) generate code or
  manual pages with it as well.

[python3-sphinx](#port-python3-sphinx), [python3-flask](#port-python3-flask),
[qutebrowser](#port-qutebrowser) and [jupyterlab](#port-jupyterlab) use it at run time.

## Flags
- `--find-links=vendor` — Tells pip to look for distributions in the unpacked `vendor`
  directory. With `--no-index`, which keeps pip off the online package index, that is the only
  place pip looks. The reason is Jinja's build backend, the tool that turns its source into an
  installable package. Jinja caps the backend's version (`requires = ["flit_core<4"]`) below
  that of the tree's [python3-flit-core](#port-python3-flit-core). The line has no
  `--no-build-isolation`, so pip builds Jinja in a temporary environment, with the older
  flit_core from the bundle. The bundle also holds MarkupSafe and setuptools, and neither is
  installed: `--no-deps` keeps pip from installing MarkupSafe, which is a port of its own.
