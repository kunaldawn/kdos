## About
ixion is a library that does the calculating for a spreadsheet. It parses formulas, tracks which
cells depend on which, and recalculates them, using several threads.

In KDOS it is the calculation half of [liborcus](#port-liborcus), the spreadsheet import library,
and [labplot](#port-labplot) uses it too. The package installs the library, the `ixion-parser`,
`ixion-formula-tokenizer` and `ixion-sorter` tools, and a Python module.

## Flags
- `--with-boost=/usr` — Where boost.m4, the configure macro that finds Boost, looks for
  [boost](#port-boost)'s headers and libraries.
- `boost_cv_rpath_link_ldflag=-L` — Answers boost.m4's check for a run-path linker flag in
  advance. A run path (`RPATH`) is a list of directories, stored in a library, where the loader
  looks for the libraries it needs. boost.m4 otherwise adds `-Wl,-R/usr/lib` to every link against
  a Boost library, which writes `/usr/lib` into the library's `RPATH`. With `-L` the flag becomes
  a second `-L/usr/lib` and no `RPATH` is written. The
  [package lint](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
  warns on a `/usr/lib` entry. [liborcus](#port-liborcus) passes the same answer.
- `--enable-threads` — Calculate formula cells on several threads. It is configure's default.
- `--enable-python` — Build the `ixion` Python module, which installs into site-packages beside
  the library. It is the default, and the reason [python3](#port-python3) is in `depends`.
- `--disable-vulkan` — Build no Vulkan compute engine. It is configure's default.
- `--disable-debug-utils` — Build without the extra checks meant for development; also the
  default.

## Patches
- `boost-1.89.patch` — In `m4/boost.m4`, look only for the header `boost/system/error_code.hpp` when Boost is 1.70 or newer, instead of linking a `boost_system` library: Boost.System is header-only there, and Boost 1.89 and later install no library for configure to find.

## Notes
The patch changes an m4 macro, one of the sources that `configure` is generated from. `build.sh`
therefore runs `autoreconf -fi` after it to regenerate `configure`. That is why `autoconf`,
`automake` and `libtool` are in `depends`.

`series = 0.20` holds the port on ixion 0.20, the API that [labplot](#port-labplot) 2.12 finds:
its `FindOrcus.cmake` searches for `libixion-0.20` and older and stops the configure without
it. [liborcus](#port-liborcus) and [mdds](#port-mdds) are held with it, because ixion 0.21
requires `mdds-4.0`. The three move together once labplot names the newer APIs.
