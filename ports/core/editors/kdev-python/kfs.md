## About

kdev-python is KDevelop's Python 3 language plugin: a parser built on CPython's own, a semantic
model (KDevelop's DUChain, its store of every declaration and where it is used) with type
inference, highlighting by meaning, code completion, navigation, a pdb
debugger front end, style checking, and documentation files that describe the standard library
and common modules to the completion.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, which kpkg's
  English-only rule would remove from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Notes

The parser links `libpython` from [python3](#port-python3) and requires a Python between 3.4.3
and 3.16, exclusive, with its development headers; a bump of python3 past that window stops the
configure until kdev-python follows.

The plugin asks for the KDevPlatform and KDevelop CMake packages, from
[kdevelop](#port-kdevelop), at its own major and minor version, 6.0. KDevelop promises binary
compatibility only between patch releases, so kdev-python is built from the same KDE Gear release
as kdevelop and the two move together. Because a port depends on it, kdevelop is built in
`43_toolkits`, ahead of `44_apps`, which holds this plugin.

Style checking runs the bundled `codestyle.py`, which imports `pycodestyle`; that module is not a
port, so the check reports it missing and does nothing.
