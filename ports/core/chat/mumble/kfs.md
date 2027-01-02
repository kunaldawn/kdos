## About
[Mumble]{.idx} is group voice chat with low delay. The port holds the client and `mumble-server`,
which a machine on a LAN can host.

## Flags
- `-DOPENSSL_INCLUDE_DIR="$_ossl/include"` — Use the generated headers of OpenSSL 3.
- `-DCMAKE_IGNORE_PATH` — Hide OpenSSL 4's CMake package, which would win.
- `-DCMAKE_CXX_STANDARD=17` — [protobuf](#port-protobuf) needs it.
- `-DBUILD_NUMBER="${version##*.}"` — Report the right version.
- `-Dwarnings-as-errors=OFF` — On by default, a warning from a newer compiler stops the build.
- `-Duse-timestamps=OFF` — Keep the build date out.
- `-Dupdate=OFF`, `-Dcrash-report=OFF` — Contact no Mumble servers.
- `-Dbundled-speex=OFF`, `-Dbundled-json=OFF` — Use the ports.
- `-Djackaudio=OFF`, `-Dportaudio=OFF`, `-Doss=OFF` — PipeWire, PulseAudio and ALSA stay.
- `-Doverlay=OFF`, `-Dice=OFF` — No in-game overlay and no ZeroC Ice.

## Patches
- `EVIO-int.patch` — Casts `ioctl()` codes to `int`, which musl's declaration takes.
- `server-ini.patch` — Keeps the server's database in `/var/lib/mumble-server`.

## Notes
The client is Qt 5, which cannot use OpenSSL 4. [openssl3](#port-openssl3) installs no headers, so
the second source makes them. Keep its version and `./config` line the same as that port's.

The check after the install fails if a program loads OpenSSL 4. Two `libcrypto` in one process would
answer each other's calls.

The server does not start until `mumble-server -supw`, run as the `mumble-server` account, has made
the database.

In `postinstall.sh`, read accounts under `PKG_ROOT` and not with `getent`, which answers for the
running system.
