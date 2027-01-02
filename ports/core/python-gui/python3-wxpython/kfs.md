## About

[wxPython]{.idx} lets Python build windows with [wxWidgets](#port-wxwidgets). CHIRP and KiCad need it.

## Flags

- `--use_syswx` — uses the installed wxWidgets, not the copy in the source.
- `--release` — otherwise the version says `development`.
- `-Wl,--strip-debug` — its build adds `-g` to every file; `build.sh` checks that nothing of it is left.

## Patches

- `no-stacktrace.patch` — makes `GetAssertStackTrace()` return an empty string; on musl wxWidgets has no such method, and the binding would not compile.
