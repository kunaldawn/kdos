## About

SDR++ is a receiver for software-defined radio: a radio in which the computer does the tuning,
filtering and decoding in software. It shows a spectrum and a waterfall, a scrolling picture of
the spectrum over time, and it has demodulators for AM, FM, SSB, CW and more.

SDR++ draws its whole interface itself with the Dear ImGui library on OpenGL through
[glfw](#port-glfw), so it links no toolkit such as Qt or GTK. Its radio sources, audio sinks,
decoders and helpers are separate plugin modules. They are installed under
`/usr/lib/sdrpp/plugins`, and the build chooses them one by one.

## Flags

- `-DOPT_BACKEND_GLFW=ON` — selects the desktop back end, a GLFW window with OpenGL, rather than
  the Android back end (`-DOPT_BACKEND_ANDROID=OFF`).
- `-DOPT_OVERRIDE_STD_FILESYSTEM=OFF` — use the C++ library's own `std::filesystem` rather than
  the replacement under `std_replacement/`, which upstream carries for systems that lack one.
- `-DUSE_INTERNAL_LIBCORRECT=ON` — build the copy of libcorrect that comes inside the source and
  link it statically into the core. libcorrect does forward error correction, the repair of
  received data from redundancy sent with it, which the digital decoders use. libcorrect is not a
  port.
- `-DHAVE_SSE=OFF` — presets the answer to a test, so that what is built does not depend on the
  CPU of the machine that builds it. The bundled libcorrect's configure compiles a probe with
  `-march=native` to decide whether to add `-msse4.1` and its SSE code. Presetting the result to
  `OFF` skips the probe.
- `-DUSE_BUNDLE_DEFAULTS=OFF` — keep the default resource and module directories of an ordinary
  install under `/usr`. When the switch is on, they point inside a macOS `.app` bundle.
- `-DOPT_BUILD_AIRSPY_SOURCE=ON` — and every other `OPT_BUILD_*_SOURCE=ON`: each builds one
  source module, for one radio or one network protocol. The hardware modules link
  [airspy](#port-airspy), [airspyhf](#port-airspyhf), [bladerf](#port-bladerf),
  [hackrf](#port-hackrf), [limesuite](#port-limesuite), [libperseus-sdr](#port-libperseus-sdr),
  [libiio](#port-libiio) with [libad9361](#port-libad9361) for the PlutoSDR,
  [rtl-sdr](#port-rtl-sdr), [soapysdr](#port-soapysdr) and [uhd](#port-uhd). The audio source
  uses [rtaudio](#port-rtaudio). The file, Hermes, network, RFspace, RTL-TCP, SDR++ server,
  Spectran HTTP and SpyServer sources need no library. Upstream's defaults leave the bladeRF,
  LimeSDR, Perseus, SoapySDR and USRP modules off.
- `-DOPT_BUILD_RFNM_SOURCE=OFF` — no RFNM source module. It links librfnm, whose source carries
  no licence, so the library cannot be redistributed and is not a port.
- `-DOPT_BUILD_DRAGONLABS_SOURCE=OFF` — and the same for the Harogic, HydraSDR, KCSDR, SDRplay
  and Spectran sources. Each needs a vendor library (`libdlcr`, `htra_api`, `libhydrasdr`,
  `libkcsdr`, SDRplay's API, Aaronia's RTSA suite) that is not a port.
- `-DOPT_BUILD_BADGESDR_SOURCE=OFF` — no BadgeSDR source module. The top-level CMakeLists names
  a `badgesdr_source` directory that this source tree does not contain, so turning the switch on
  stops the configure.
- `-DOPT_BUILD_FOBOSSDR_SOURCE=OFF` — the RigExpert Fobos module is off. It would link
  [libfobos](#port-libfobos), which is not in this port's `depends`.
- `-DOPT_BUILD_AUDIO_SINK=ON` — sound goes out through rtaudio. With
  `-DOPT_BUILD_NETWORK_SINK=ON` it can also be streamed over the network. The two PortAudio sinks
  and the Android one are off.
- `-DOPT_BUILD_M17_DECODER=ON` — build the M17 digital voice decoder, which decodes speech with
  [codec2](#port-codec2). Upstream leaves it off by default.
- `-DOPT_BUILD_DAB_DECODER=OFF` — and the same for the Falcon 9, KG-SSTV, RyFi, VOR and
  weather-satellite decoders. These are upstream's experimental modules, and they stay off as
  upstream's defaults have them. The Falcon 9 decoder would also run `ffplay`.
- `-DOPT_BUILD_DISCORD_PRESENCE=OFF` — no Discord Rich Presence module. Upstream builds it by
  default, and it reports what the receiver is tuned to into a running Discord client.
- `-DOPT_BUILD_SCHEDULER=OFF` — no scheduler module, another of upstream's experiments and off by
  default.

## Notes

Upstream releases SDR++ on a rolling model, as a nightly build. The recipe therefore follows a
commit on the main branch, and `_commit` in `kpkgbuild` names it.

The file pickers and the frequency manager's import and export use portable-file-dialogs, which
is bundled in the source. It draws no window of its own. It runs the first of `zenity`,
`matedialog`, `qarma` and `kdialog` that it finds, and [zenity](#port-zenity) is in `depends` for
that.

The recipe writes its own desktop entry, the file that lists the program in the application
menu, over upstream's. Upstream's entry names its icon by an absolute path under
`/usr/share/sdrpp/icons`. The recipe installs the PNG icon into the hicolor theme under the name
`sdrpp`. The GLFW back end sets the Wayland app id, the name its window reports, to `sdrpp`, and
the recipe's desktop entry repeats it in `StartupWMClass`.

`build.sh` ends by checking that the RTL-SDR source plugin was installed.
