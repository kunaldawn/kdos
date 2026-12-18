## About
POCO is a family of C++ class libraries for networked applications. A class library is a set of
ready-made building blocks that a program links against, so that its authors do not have to write
them again. The base library is `Foundation` (threads, streams, logging, Unicode, regular
expressions). On top of it sit Encodings, XML, JSON, Util, Net, Crypto, NetSSL, JWT and Zip.

In KDOS, [mumble](#port-mumble) is the port that needs POCO. It uses `Poco::XML` and `Poco::Zip`.
This build installs the libraries listed above and no others.

## Flags
- `-DPOCO_UNBUNDLED=ON` — POCO keeps its own copies of several other projects' source under
  `dependencies/`; these are called bundled copies. This flag links the system
  [zlib](#port-zlib), [pcre2](#port-pcre2), [utf8proc](#port-utf8proc) and [expat](#port-expat)
  instead of compiling those copies. The configure step, where CMake checks the system before
  anything is compiled, fails when one of them is missing. The flag also switches SQLite and
  libpng to the system copies, for the components this build leaves out. It is off by default.
- `-DENABLE_FASTLOGGER=OFF` — Build no `FastLogger`. That component compiles in the bundled Quill
  logging library. It is on by default on Linux, and POCO has no switch to link a system Quill. With
  it on, `POCO_UNBUNDLED` would still compile POCO's copy.
- `-DENABLE_TRACE=OFF` — Put no stack traces in exceptions. A stack trace is the list of function
  calls that led to an error, and producing one would compile in the bundled cpptrace. Off is the
  default.
- `-DENABLE_ENCODINGS=ON` — Build `PocoEncodings`, the extra character encodings. This flag and
  `-DENABLE_XML=ON`, `-DENABLE_JSON=ON`, `-DENABLE_UTIL=ON`, `-DENABLE_NET=ON`, `-DENABLE_ZIP=ON`
  are on by default. `-DENABLE_CRYPTO=ON`, `-DENABLE_NETSSL=ON` and `-DENABLE_JWT=ON` default on
  only when OpenSSL is found. Naming them stops a missing OpenSSL from dropping them without an error.
- `-DENABLE_DATA=OFF` — Build none of the database layer. `-DENABLE_DATA_SQLITE=OFF`,
  `-DENABLE_DATA_MYSQL=OFF`, `-DENABLE_DATA_POSTGRESQL=OFF`, `-DENABLE_DATA_ODBC=OFF`,
  `-DENABLE_ACTIVERECORD=OFF` and `-DENABLE_ACTIVERECORD_COMPILER=OFF` go with it, because any of
  them left on turns `ENABLE_DATA` back on. SQLite and both ActiveRecord components are on by
  default, so they have to be switched off by name.
- `-DENABLE_MONGODB=OFF` — Build no MongoDB client. The flags beside it leave out the Redis
  client (`-DENABLE_REDIS=OFF`), the Prometheus client (`-DENABLE_PROMETHEUS=OFF`), the web server
  page compilers (`-DENABLE_PAGECOMPILER=OFF`, `-DENABLE_PAGECOMPILER_FILE2PAGE=OFF`) and the
  Apache module (`-DENABLE_APACHECONNECTOR=OFF`). Nothing in the tree uses them.
- `-DENABLE_PDF=OFF` — Build no PDF library, which compiles the bundled libharu. The flags beside
  it leave out `SevenZip` (`-DENABLE_SEVENZIP=OFF`), which compiles the bundled 7-Zip code, DNS-SD
  (`-DENABLE_DNSSD=OFF`), which finds services on a network through DNS records, and the C++
  parser and documentation generator (`-DENABLE_CPPPARSER=OFF`, `-DENABLE_POCODOC=OFF`). All five
  are off by default.
- `-DENABLE_SAMPLES=OFF` — Build no samples. `-DENABLE_TESTS=OFF` builds no tests and
  `-DENABLE_BENCHMARK=OFF` builds no benchmarks.

## Notes
Even unbundled, `libPocoFoundation` compiles two files of POCO's own PCRE2 copy, `pcre2_ucd.c`
and `pcre2_tables.c`. It does so whenever the system PCRE2 is a shared library. POCO's
`Unicode.cpp` reads PCRE2's internal Unicode property tables, and `libpcre2-8.so` does not export
them, so code outside that library cannot reach them. Those tables therefore come from POCO's
PCRE2 version, not from the [pcre2](#port-pcre2) port's.

`POCO_UNBUNDLED` covers only the libraries that have a system build to find. The copies under
`dependencies/v8_double_conversion`, `dependencies/pdjson` and `dependencies/tessil` have no
unbundled path. They are built into the libraries that use them in every build.
