## About
The network protocol analyser: the Qt window, `tshark`, `dumpcap` and the file tools.
[termshark](#port-termshark) runs its `tshark`. Only root can capture, so the window from the menu
opens saved captures and lists no interfaces; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).

## Flags
- `-DBUILD_androiddump=OFF` — The Android capture helper.
- `-DBUILD_sdjournal=OFF` — The systemd journal helper.
- `-DENABLE_ZLIBNG=OFF`, `-DENABLE_MINIZIPNG=OFF` — Both are installed but not in `depends`. Left on,
  the package links a library it does not declare.
- `-DENABLE_CPUINFO=OFF` — Its library is not a port. The same holds for `ILBC`, `SPANDSP`, `BCG729`,
  `AMRNB` and `AMRWB`, the codecs of the RTP player.
- `-DENABLE_WERROR=OFF` — Upstream's default is on, and one warning in the documentation would fail
  it too.

## Notes
- cmake drops a feature without an error when its library is missing. `build.sh` therefore checks
  `config.h` and `CMakeCache.txt` after it. Add a check there with each new library.
- Run `ninja docs` before the install, which stops on the first missing manual page. Help > Manual
  Pages opens the HTML ones.
- The install includes manual pages of programs this build leaves out. `build.sh` removes them.
