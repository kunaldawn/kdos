## About

Speech Dispatcher lets programs speak text aloud. A program hands its text to the Speech Dispatcher
server, and the server passes it to a synthesiser, the software that turns text into sound.

On KDOS it is the common speech interface of the desktop. Orca, KMouth, Dasher, Okular's Read Aloud
and every Qt TextToSpeech program talk to it, and it speaks with
[espeak-ng](#port-espeak-ng), its only synthesiser. Each user runs a server of their own, which
starts when the first client connects.

The package installs the server, its output module `sd_espeak-ng`, the client library
`libspeechd`, `spd-say`, the Python module `speechd` and `spd-conf`, which writes a per-user
configuration. See
[Speech and the sound card](../../../../docs/kdos/02-user-guide/accessibility.md#speech-and-the-sound-card).

## Flags
- `--with-espeak-ng` — builds `sd_espeak-ng`. An output module is the helper program that drives
  one synthesiser, and this is the one output module that speaks.
- `--without-espeak` — together with `--without-flite`, `--without-pico`, `--without-ivona`,
  `--without-ibmtts`, `--without-voxin`, `--without-baratinoo` and `--without-kali`, builds no
  module for an engine this tree does not carry.
- `--with-alsa` — plays sound through ALSA, the standard Linux sound interface, whose default device
  is the session's PipeWire. `--without-libao`, `--without-pulse`, `--without-pipewire`,
  `--without-nas` and `--without-oss` turn every other audio interface off.
- `--disable-ltdl` — builds without libltdl, a library for loading plugins while a program runs.
  The output modules are separate programs, and the one plugin, the ALSA audio backend
  `spd_alsa.so`, is loaded with `dlopen`, the C library's own loader.
- `--without-systemdsystemunitdir` — together with `--without-systemduserunitdir`, installs no
  unit files, the service descriptions that systemd reads. KDOS has no service manager that reads
  them.
- `--enable-python` — installs the `speechd` Python module and `spd-conf`. `spd-conf` imports that
  module and finds its files through [python3-pyxdg](#port-python3-pyxdg).

## Notes

The build makes `sd_cicero`, `sd_dummy`, `sd_festival`, `sd_generic` and `sd_openjtalk` whatever
options are passed to configure, the script that prepares the build. With
`--with-espeak-ng` it also makes `sd_espeak-ng-mbrola`. It installs a module configuration for
every engine it knows.

The `speechd.conf` that ships has no `AddModule` line, and a server configured that way starts
every `sd_*` program it finds. Each of the extra modules would start beside `sd_espeak-ng` on every
login and fail because its engine is missing, and `sd_dummy` would stay running.

So `build.sh` deletes those programs, and every module configuration but `espeak-ng.conf`, after
the install. That leaves espeak-ng the only module the server finds.

Two things remain, and neither changes what speaks:

- After the modules it found, the server still adds `espeak-ng-fallback`, a second `sd_espeak-ng`
  with no configuration.
- The server logs that it cannot load `sd_dummy`, its last fallback.
