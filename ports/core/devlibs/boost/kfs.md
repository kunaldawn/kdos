## About

Boost is the collection of C++ libraries that [krita](#port-krita), [freecad](#port-freecad),
[gnuradio](#port-gnuradio), [wesnoth](#port-wesnoth) and some sixty other ports are written against.
The port installs all its headers, its CMake package files and the compiled components those ports
ask for.

## Flags

- `--with-libraries` — The components to compile, written into `project-config.jam`. The `--with-*`
  list given to `b2` replaces it, so a change goes in both.
- `--with-icu=/usr` — Unicode support in Boost.Regex and Boost.Locale, from [icu](#port-icu).
- `--user-config=user-config.jam` — Hands `b2` the tree's compiler and flags, which it does not read
  from the environment.
- `staging-prefix=$PKG/usr` — Copies the files into the package, while the paths written in them
  stay under `/usr`.
- `boost.stacktrace.backtrace=off` — `b2` would build this backend whenever it finds a libbacktrace,
  which is not a port.

## Notes

A component taken off the list breaks every port that names it in
`find_package(Boost REQUIRED COMPONENTS …)`. A change to the list needs [libime](#port-libime)
rebuilt.

`b2` skips what its probes do not find and reports nothing. Without `icu` or `numpy` in `depends`,
Unicode support or `boost_numpy` is missing from the package.

`build.sh` stops when a file under `/usr/lib/cmake` names `/var/cache/kpkg`: every consumer's
`find_package(Boost)` would read that path.
