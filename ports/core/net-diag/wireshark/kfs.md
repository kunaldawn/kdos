## About
[Wireshark]{.idx} is the network protocol analyser. It captures the traffic on a network and
dissects it, protocol by protocol, into fields you can read. The package holds:

- the Qt window `wireshark`;
- the command-line analyser `tshark`;
- the capture program `dumpcap`;
- the file tools (`editcap`, `mergecap`, `capinfos`, `text2pcap` and the rest);
- the extcap helpers, separate programs that capture from somewhere other than a local
  network interface.

[termshark](#port-termshark) drives `tshark` and dissects nothing itself.

`dumpcap` is installed with no setuid bit and no file capability. Either one would give the
program more rights than the user who starts it. Without them, only root can capture. The
window started from the menu runs as you, so it opens a saved capture but lists no interfaces (see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).

## Flags
- `-DBUILD_wireshark=ON` — build the Qt window alongside the command-line tools. This is
  upstream's default, written out in the recipe: the window and `tshark` are one package.
- `-DBUILD_androiddump=OFF` — leave out `androiddump`, the extcap that captures an Android
  device's logcat and interfaces through `adb`. Upstream's default is on.
- `-DBUILD_sshdump=ON` — with `-DBUILD_ciscodump=ON` and `-DBUILD_wifidump=ON`: build the three
  extcaps that capture on a remote host over SSH, through [libssh](#port-libssh). The first runs
  `tcpdump` there. The second uses the Embedded Packet Capture of a Cisco IOS, IOS-XE or ASA
  device. The third captures Wi-Fi frames in monitor mode. These are upstream's defaults, written
  out in the recipe.
- `-DBUILD_sdjournal=OFF` — leave out `sdjournal`, the extcap that reads the systemd journal.
  KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). Upstream's default
  on Linux is on, and it builds the extcap whenever it finds libsystemd.
- `-DBUILD_mmdbresolve=ON` — build `mmdbresolve`, the helper that looks addresses up in a MaxMind
  GeoIP database through [libmaxminddb](#port-libmaxminddb). This is upstream's default, written
  out in the recipe.
- `-DENABLE_ZLIBNG=OFF` — link [zlib](#port-zlib) only, not zlib-ng's native API. Upstream looks
  for zlib-ng as well as zlib and uses it wherever it is found. [zlib-ng](#port-zlib-ng) is
  installed in an earlier phase, but it is not in this port's `depends`. Left on, the package
  would link a library it does not declare.
- `-DENABLE_MINIZIPNG=OFF` — the same for ZIP support. Upstream tries minizip-ng first and falls
  back to minizip only when minizip-ng is not found. With this flag off, `-DENABLE_MINIZIP=ON`
  links the [minizip](#port-minizip) port, which is in `depends`.
  [minizip-ng](#port-minizip-ng) is installed in an earlier phase without being in `depends`.
- `-DENABLE_CPUINFO=OFF` — no CPU detection through the cpuinfo library, which is not a port.
- `-DENABLE_ILBC=OFF` — with `-DENABLE_SPANDSP=OFF`, `-DENABLE_BCG729=OFF`, `-DENABLE_AMRNB=OFF`
  and `-DENABLE_AMRWB=OFF`: no iLBC, G.722/G.726, G.729, AMR-NB or AMR-WB decoding in the RTP
  player, which plays back the audio of a captured call. Their libraries, libilbc, spandsp,
  bcg729 and opencore-amr, are not ports (see
  [Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port)).
  `-DENABLE_SBC=ON` and `-DENABLE_OPUS=ON` keep the Bluetooth SBC and Opus decoders, through
  [sbc](#port-sbc) and [opus](#port-opus).
- `-DENABLE_PCAP=ON` — and the remaining `ENABLE_` switches set on (`LUA`, `KERBEROS`, `GNUTLS`,
  `PKCS11`, `NGHTTP2`, `NGHTTP3`, `BROTLI`, `ZLIB`, `ZSTD`, `LZ4`, `XXHASH`, `NETLINK`, `CAP`,
  `SMI`, `MINIZIP`, `SNAPPY`, `PLUGINS`). Together they turn on capture through libpcap, Lua
  dissectors, Kerberos and TLS decryption, PKCS#11 keys, HTTP/2 and HTTP/3 header decompression,
  the compressed payload and file formats, libnl for Wi-Fi monitor mode, POSIX capabilities in
  `dumpcap`, SNMP MIBs through libsmi, and the bundled plugins. Each is upstream's default.
  Upstream turns one off without an error when its library is missing, which is why `build.sh`
  checks the result (see Notes).
- `-DENABLE_WERROR=OFF` — do not turn compiler warnings into errors. Upstream's default is on, and
  a newer compiler's new warnings would then fail the build. When on, it also passes asciidoctor
  `--failure-level WARN`, so one documentation warning would fail `ninja docs`.

## Notes
Wireshark's configuration finds each optional library or skips it without an error, so a missing library
does not stop `cmake`. `build.sh` therefore checks the result itself, after `cmake` has run:

- It greps `config.h` for the `HAVE_` macro of each optional library the port depends on, from
  `HAVE_LIBPCAP` to `HAVE_SNAPPY`.
- It greps `CMakeCache.txt` for `Qt6Multimedia_DIR`, which the RTP player's audio output needs.

A library that was not found stops the build with its name, so no package ships without the
feature.

`ninja docs` has to run before `ninja install`. With [asciidoctor](#port-asciidoctor) present, the
install rule names every manual page in roff and HTML, and it stops on the first one missing. The
HTML pages ship, because the window's Help > Manual Pages opens them (see
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).

After the install, `build.sh` removes the Stratoshark release notes. It also removes every section
1 manual page, roff and HTML, whose program is not in the package. Upstream installs the pages of
programs this build leaves out, such as `androiddump` and `stratoshark`.

`build.sh` writes its own `org.wireshark.Wireshark.desktop` over upstream's. This is the desktop
entry, the file that puts the program in the application menu. The KDOS file keeps upstream's
`Exec`, `TryExec`, `Icon` and the `MimeType` list of capture formats. It drops upstream's
translated names and comments, writes its own `Comment`, and adds `StartupWMClass` and search
keywords.
