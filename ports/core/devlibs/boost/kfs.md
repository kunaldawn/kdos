## About
Boost is the large collection of peer-reviewed C++ libraries that much C++ software is written
against. Most of it is headers only, which means a program compiles the code in and links nothing.
The rest is compiled libraries. This port builds the compiled components that the catalogue's
consumers require, as shared libraries. It also installs all the headers and Boost's CMake package
files, which are how a CMake build finds Boost.

Many kinds of port depend on it:

- KDE programs: [krita](#port-krita), [digikam](#port-digikam), [kdevelop](#port-kdevelop).
- Office software: the document-import libraries [librevenge](#port-librevenge) and
  [liborcus](#port-liborcus), [abiword](#port-abiword) and [gnucash](#port-gnucash).
- CAD and fabrication: [freecad](#port-freecad), [kicad](#port-kicad),
  [openscad](#port-openscad) and [prusaslicer](#port-prusaslicer).
- Radio: [gnuradio](#port-gnuradio) and [wsjtx](#port-wsjtx).
- Games: [wesnoth](#port-wesnoth).

## Flags
- `--with-libraries` (to `bootstrap.sh`) and the matching `--with-iostreams` … `--with-python`
  (to `b2`) — Name the compiled components to build: iostreams, system, filesystem, regex,
  date_time, test, program_options, thread, atomic, charconv, chrono, container, locale, random,
  coroutine, context, graph, process, log, nowide, serialization, stacktrace and python. These are
  the components the consumers ask for with `find_package(Boost … REQUIRED COMPONENTS …)`. The
  list appears twice because Boost builds in two steps. `bootstrap.sh` writes its list into
  `project-config.jam` as the default set. `b2`, Boost's build tool, then does the build, and any
  `--with-*` on its command line replaces that default set whole. The `b2` list is therefore the
  one that decides what is built.
- `--with-icu=/usr` — Build Boost.Regex's and Boost.Locale's ICU support against
  [icu](#port-icu), the Unicode library.
- `--with-python=/usr/bin/python3` — Build `boost_python` and `boost_numpy` for the system
  [python3](#port-python3). `boost_numpy` needs [numpy](#port-numpy).
- `--user-config=user-config.jam` — Point b2 at a configuration file that carries the compiler
  flags, because b2 reads no compiler flags from the environment. `build.sh` writes a
  `user-config.jam` whose `using gcc` line carries the tree's `$CXX`, `CFLAGS`, `CXXFLAGS` and
  `LDFLAGS`.
- `staging-prefix=$PKG/usr` — Copy the files into the package directory, while every path written
  into the installed files still names `--prefix=/usr`. Boost's CMake configuration is among those
  files.
- `boost.stacktrace.backtrace=off` — Build no `boost_stacktrace_backtrace`. That is the stack
  trace backend over libbacktrace, which it links statically. Without the flag, b2 builds it
  whenever its probe links a libbacktrace. The tree carries no libbacktrace of its own. The other
  backends (`boost_stacktrace_basic`, `_addr2line`, `_noop`) are built.
- `variant=release`, `link=shared`, `threading=multi` — Build optimised, shared, thread-safe
  libraries only.

## Notes
`b2` probes the system at configure time, and a failed probe skips the part it guards without an
error:

- It builds Boost.Regex's and Boost.Locale's ICU support only when it can link ICU.
- It builds `boost_numpy` only when the configured Python imports numpy.

Both are in `depends` for that reason. A build root that happened to lack either would produce a
different Boost without a word.

After the install, `build.sh` makes two checks. The first is that no file under `/usr/lib/cmake`
names `/var/cache/kpkg`, kpkg's work area. A staging path written into Boost's CMake configuration
then stops the build instead of reaching every consumer's `find_package(Boost)`. The second is
that `libboost_regex.so` is in the package.

Removing a component from the list breaks every consumer that asks for it, because its
`find_package(Boost … REQUIRED COMPONENTS …)` then fails at configure time.
