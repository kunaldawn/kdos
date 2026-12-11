## About
PyYAML reads and writes YAML from Python. YAML is a plain-text format for structured data that
many programs keep their configuration in. This port builds PyYAML against the C library libyaml,
the [yaml](#port-yaml) port, so it adds the `yaml._yaml` extension. That extension's `CLoader` and
`CDumper` are much faster than the pure-Python parser and emitter.

Many build systems read YAML through it: [mesa](#port-mesa) and [libcamera](#port-libcamera)
depend on it. [freecad](#port-freecad), [gnuradio](#port-gnuradio), [astropy](#port-astropy),
[picard](#port-picard), [qutebrowser](#port-qutebrowser) and [python3-sphinx](#port-python3-sphinx)
use it at run time.

## Flags
- `PYYAML_FORCE_LIBYAML=1` — Makes the libyaml extension mandatory. PyYAML's `setup.py` builds
  the extension when it can. When the compile or link fails, it falls back to pure Python with
  only a warning. With the variable set, that failure stops the build, so a package without
  `CLoader` cannot be produced by accident. See [Python modules](../../../../docs/kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).
- `--find-links=vendor` — Tells pip, Python's package installer, to look for packages in the
  unpacked `vendor` directory, which holds the port's
  [vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle). With
  `--no-index` it is the only place pip looks. The line has no `--no-build-isolation`, so pip
  builds PyYAML in a temporary environment. It installs PyYAML's build requirements, setuptools
  and Cython, there from the bundle.

## Notes
The extension is written in Cython, a Python-like language whose compiler translates it into C.
The source distribution ships the extension only as Cython source, `yaml/_yaml.pyx`, with no
generated `_yaml.c`, so the extension cannot be built without Cython.

The tree's Cython port, [python3-cython](#port-python3-cython), is built in `40_lang`, after this
one. That is why Cython comes from the vendor bundle and not from `depends`.
