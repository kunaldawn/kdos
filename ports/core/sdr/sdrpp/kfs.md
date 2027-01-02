## About
SDR++ is a receiver for software-defined radio, with a spectrum and a waterfall. It plays AM, FM,
SSB, CW and more. It draws its own interface with OpenGL. Each radio, sound output and decoder is a
plugin under `/usr/lib/sdrpp/plugins`.

## Flags
- `-DUSE_INTERNAL_LIBCORRECT=ON` — Use the copy in the source, because libcorrect is not a port.
- `-DHAVE_SSE=OFF` — Skip a test that would fit the program to the build machine's processor.
- `-DOPT_BUILD_LIMESDR_SOURCE=ON` — Like the bladeRF, Perseus, SoapySDR and USRP switches, turns on
  a radio that is off by default.
- `-DOPT_BUILD_M17_DECODER=ON` — Decode M17 digital voice, off by default.
- `-DOPT_BUILD_RFNM_SOURCE=OFF` — Its library carries no licence, so it cannot be a port.
- `-DOPT_BUILD_BADGESDR_SOURCE=OFF` — The source does not contain this module, so `ON` stops the
  configure step.
- `-DOPT_BUILD_DISCORD_PRESENCE=OFF` — On by default, it tells Discord what you are tuned to.

## Notes
Upstream has no releases. `_commit` in `kpkgbuild` names the commit.

Keep [zenity](#port-zenity) in `depends`. SDR++ runs it to ask for a file.

Upstream's desktop entry names its icon by full path. `build.sh` writes its own, and
`StartupWMClass` must stay `sdrpp`.
