## About
[Mumble]{.idx} is group voice chat with low latency, which means a short delay between speaking
and being heard. The port installs two programs: the `mumble` client and `mumble-server`, the
server that the client connects to (Murmur, in upstream's build options). A machine on a LAN can
host the server for its own group. Both programs are built from the one source.

The client is a Qt 5 application, and that decides how the port links OpenSSL. The Notes explain
why.

## Flags
- `-DOPENSSL_INCLUDE_DIR="$_ossl/include"` — with `-DOPENSSL_SSL_LIBRARY=/usr/lib/libssl.so.3` and
  `-DOPENSSL_CRYPTO_LIBRARY=/usr/lib/libcrypto.so.3`, tell CMake's FindOpenSSL exactly where
  OpenSSL 3 is. The headers are the ones generated in the second source (see Notes), and the two
  libraries are the [openssl3](#port-openssl3) slot's, given by path.
- `-DCMAKE_IGNORE_PATH="/usr/lib/cmake/OpenSSL;/usr/lib64/cmake/OpenSSL;/lib/cmake/OpenSSL;/lib64/cmake/OpenSSL"` — hide OpenSSL 4's CMake
  package. Mumble's dependency search tries a CMake configuration package before FindOpenSSL, and
  a package it finds there wins over the `OPENSSL_*` paths above.
- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — install `mumble-server.ini` as `/etc/mumble/mumble-server.ini`.
- `-DCMAKE_CXX_STANDARD=17` — compile as C++17 instead of Mumble's default of C++14. The
  [protobuf](#port-protobuf) package that Mumble links requires C++17 of the programs that use it
  (`cxx_std_17`), and the Abseil headers it includes stop with an error under anything older.
- `-DBUILD_NUMBER="${version##*.}"` — pass the last part of the version as the build number.
  Mumble's version is `1.5.<build number>`. Without the switch upstream sets the number to 0, so
  the program would report the wrong version.
- `-Dclient=ON` — build the client. `-Dserver=ON` builds the server, `-Dplugins=ON` builds the
  positional-audio plugins and `-Dmanual-plugin=ON` builds the built-in manual one. All are
  upstream's defaults, stated explicitly.
- `-Dtests=OFF` — no test suite and, with `-Dbenchmarks=OFF`, no benchmarks.
- `-Dwarnings-as-errors=OFF` — let the build continue past compiler warnings. Upstream's default
  is on, so any warning the tree's compiler raises that upstream's did not would stop the build.
- `-Duse-timestamps=OFF` — keep the build's clock out of the output. With the switch on, upstream
  compiles the current year into the client's copyright line and writes the day of the build as
  the release date in the generated AppStream metadata. Two builds of one recipe on different
  days would then differ. Upstream's default is on.
- `-Dupdate=OFF` — the client does not check for a newer version by default.
  Upstream's default is on.
- `-Dcrash-report=OFF` — leave out the crash reporter that sends reports to the Mumble developers.
  Upstream's default is on.
- `-Dtranslations=OFF` — only the English interface. `-Dbundle-qt-translations=OFF` adds no copy
  of Qt's translations either. The tree's
  [language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
  would remove the catalogues in any case.
- `-Dbundled-speex=OFF` — link the [speex](#port-speex) and [speexdsp](#port-speexdsp) ports
  instead of the copies under `3rdparty/`. `-Dbundled-json=OFF` does the same with the
  [nlohmann-json](#port-nlohmann-json) port. Upstream's default for both is the bundled copy.
- `-Dbundled-gsl=ON` — use the copy of Microsoft's Guidelines Support Library under
  `3rdparty/gsl`, which is upstream's default. That library is not a port (the tree's `gsl` is
  the GNU Scientific Library).
- `-Drenamenoise=ON` — machine-learning noise suppression with ReNameNoise. With
  `-Dbundled-renamenoise=ON` the build uses the copy under `3rdparty/`, because ReNameNoise is
  not a port. Both are upstream's defaults.
- `-Dalsa=ON` — the ALSA audio backend. `-Dpipewire=ON` is the PipeWire backend and
  `-Dpulseaudio=ON` the PulseAudio one. A backend is the part of the program that talks to one
  sound system. These are upstream's defaults on Linux, stated.
- `-Djackaudio=OFF` — no JACK backend. The JACK library on the system is PipeWire's own, so a JACK
  switch left to detection would follow build order. Every port that can link JACK therefore
  names its choice; see
  [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host).
  Upstream's default is on.
- `-Dportaudio=OFF` — no PortAudio backend, and with `-Doss=OFF` no OSS one. Both are on by default
  upstream.
- `-Dspeechd=ON` — read chat events aloud (text-to-speech) through
  [speech-dispatcher](#port-speech-dispatcher), upstream's default on Linux. `-Dqtspeech=OFF`,
  also the default, keeps that choice rather than Qt Speech.
- `-Dxinput2=ON` — link the X Input 2 extension (`X11::Xi`), which the client's global shortcuts
  use under X11. This is upstream's default on Linux. `-Dg15=OFF`, the default, leaves out the
  Logitech G15 keyboard display.
- `-Dzeroconf=ON` — find servers on the local network over mDNS through [avahi](#port-avahi),
  and announce `mumble-server` there. This is upstream's default.
- `-Dqssldiffiehellmanparameters=ON` — let the server use custom Diffie-Hellman parameters,
  upstream's default.
- `-Doverlay=OFF` — no in-game overlay, which upstream builds with the client by default. With
  `-Doverlay-xcompile=OFF` there is no 32-bit build of it either.
- `-Dice=OFF` — no remote control of the server over ZeroC Ice RPC, which the tree does not carry.
  Upstream's default is on.

## Patches
- `EVIO-int.patch` — casts the `EVIOCGVERSION`, `EVIOCGNAME`, `EVIOCGBIT` and `EVIOCGRAB` request codes to `int` in the `ioctl()` calls of `src/mumble/GlobalShortcut_unix.cpp`, the file that reads keyboards from `/dev/input` for global shortcuts. musl, the C library KDOS uses, declares `ioctl()` with an `int` request, and the codes of the read requests are larger than `INT_MAX`. Without the cast the compiler stops with an overflow-in-conversion error.
- `server-ini.patch` — sets `database=` in the shipped `mumble-server.ini` to `/var/lib/mumble-server/mumble-server.sqlite`. That file is in the state directory the package creates, and it is the path the init script checks. Upstream leaves the setting empty, which makes the server search its default locations for the file and create it there if none is found.

## Notes
**OpenSSL 3 for a Qt 5 program.** The tree's `openssl` is version 4, and Qt 5 cannot be built
against it. A Qt 5 program therefore links the `openssl3` slot, which installs `libssl.so.3` and
`libcrypto.so.3` and no headers (see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first)).
Headers are the files a compiler reads to learn what a library offers, so the build has to get
them from somewhere else.

The recipe's second source is that OpenSSL release, pinned in `_openssl`. `build.sh` runs its
`./config` with the slot's own configuration line, word for word. It then runs
`make build_generated`, which writes the generated headers and sources without compiling the
library. The configuration has to match, because the generated
`include/openssl/configuration.h` records which algorithms the library was built with. Nothing
from that tree is installed.

**The check after the install.** `build.sh` reads the dynamic section of `mumble` and
`mumble-server`, which is the part of a program that lists the shared libraries it loads. The
build fails unless each needs `libssl.so.3` and neither needs an OpenSSL 4 library. The reason is
that musl's loader has one symbol namespace, so two `libcrypto` sonames in one process would
resolve each other's calls.

**The server as a service.** KDOS has no systemd. `build.sh` deletes the unit file, the
`sysusers.d` and `tmpfiles.d` entries, and the per-user `mumble-server-user-wrapper` script that
upstream installs with them. The port ships its own init script instead,
`/etc/init.d/75_mumble-server.sh`:

- It runs the server under `supervise` as the `mumble-server` account, through `setpriv`.
- It skips with a message while there is no account or no database yet. A database is made by
  running `mumble-server -supw` as that account.

`postinstall.sh` creates the account and group in the root being installed into, `PKG_ROOT`. It
makes the account the owner of `/var/lib/mumble-server` (mode 0750). It gives the `.ini` to root
and the account's group, so that apart from root only that group may read it. It reads
`/etc/passwd` and `/etc/group` under `PKG_ROOT` directly, because `getent` answers for the
running system and not the tree being installed. See
[postinstall.sh](../../../../docs/kdos/05-developer/writing-ports.md#postinstallsh).
