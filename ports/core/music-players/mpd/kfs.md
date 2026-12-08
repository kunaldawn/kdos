## About

mpd, the Music Player Daemon, is the half of a music player that plays the music. A daemon is a
program that runs in the background and has no window. mpd holds the music library and the queue
of songs, and it drives the sound card. You control it from a separate client program such as
[rmpc](#port-rmpc), which connects to mpd's socket, the address mpd listens on for clients.

The port ships no configuration file. The per-user service
`/etc/kdos/user-services/25_mpd.sh` starts mpd and keeps it running from a user's first login to
the last logout. It starts mpd only when a configuration exists in one of the places mpd itself
reads. Plasma's media controls and the media keys reach mpd over MPRIS, the D-Bus interface that
desktops use to control media players. They do so through `kdos-mpctl mpris`, described in
[kdos-mpctl](../../../../docs/kdos/04-programs/kdos-command.md#kdos-mpctl).

mpd is built with meson, the build system that configures the source before it is compiled. A
meson feature option is a build switch that is `enabled`, `disabled` or `auto`. The recipe names
every feature option on or off. A feature option left at its default is `auto`, which builds the
plugin when its library happens to be in the build root, the tree the port is built in. Naming
each one keeps the plugin set the same on every build, and it turns a missing library into a
failed configure. Several bullets below say a library is "not in `depends`": `depends` is the
line of the recipe that lists the ports this one is built against.

## Flags

- `--wrap-mode=nofallback` — never build a dependency from the wrap files in `subprojects/`
  (fmt, curl, expat, SQLite and others). A wrap file tells meson how to download a library's
  source and build it inside this build. With the flag, a library missing from the build root
  fails the configure instead.
- `-Dpipewire=enabled` — Builds the PipeWire output plugin. PipeWire is the sound server of the
  session, the program that mixes every application's sound.
- `-Dalsa=enabled` — Builds the ALSA output plugin. ALSA is the kernel's sound interface, and this
  plugin is for a configuration that writes to a card directly.
- `-Djack=enabled` — Builds the JACK output plugin. JACK is a sound server for audio production.
  No JACK port exists; the plugin builds against the `libjack` and `jack.pc` that
  [pipewire](#port-pipewire) installs with `-Dpipewire-jack=enabled` and `-Djack-devel=true`, so
  its output goes to PipeWire's JACK graph.
- `-Dpulse=disabled` — Leaves out the PulseAudio output plugin. Its client library,
  [libpulse](#port-libpulse), is a port but not in `depends`. The PulseAudio server on KDOS is
  PipeWire's, and the PipeWire plugin reaches PipeWire directly.
- `-Dsndio=disabled`, `-Doss=disabled`, `-Dtinyalsa=disabled`, `-Dsolaris_output=disabled` —
  Leave out four more output plugins: the ones for sndio and tinyalsa, which are not ports, the
  one for OSS, and the one for Solaris `/dev/audio`.
- `-Dao=disabled`, `-Dopenal=disabled` — Leave out the libao and OpenAL output plugins. Both
  libraries are ports ([libao](#port-libao), [openal-soft](#port-openal-soft)) but neither is in
  `depends`.
- `-Dshout=disabled` — Leaves out the Icecast/Shoutcast streaming output, which sends what is
  playing to a streaming server. Its library, libshout, is not a port.
- `-Dhttpd=false`, `-Dsnapcast=false` — Leave out the HTTP streaming and Snapcast outputs. These
  are two boolean options that upstream builds by default. With both off, the daemon opens no
  streaming listener of its own.
- `-Dnlohmann_json=disabled` — Builds without the JSON library,
  [nlohmann-json](#port-nlohmann-json), which is a port but not in `depends`. With it off the
  Qobuz client, which needs it, cannot be built either.
- `-Dffmpeg=enabled` — Builds the FFmpeg decoder plugin, which plays every format FFmpeg reads.
  That includes the AAC, WavPack and Musepack files the dedicated decoders below would otherwise
  cover.
- `-Dflac=enabled`, `-Dvorbis=enabled`, `-Dopus=enabled`, `-Dsndfile=enabled`, `-Dmpg123=enabled`,
  `-Did3tag=enabled`, `-Dmikmod=enabled` — Build these decoders and the ID3 tag reader, which
  reads the title and artist stored in an MP3 file. Each is built against its port in `depends`.
- `-Dfluidsynth=enabled` — Builds the MIDI decoder, through [fluidsynth](#port-fluidsynth). A MIDI
  file holds notes and no sound, so the decoder needs a soundfont, a file of instrument samples.
  Its default soundfont is `/usr/share/sounds/sf2/FluidR3_GM.sf2`, which
  [fluidr3-gm-sf3](#port-fluidr3-gm-sf3) provides as a link, so a MIDI file plays with no
  `soundfont` line in `mpd.conf`.
- `-Dmad=disabled`, `-Dfaad=disabled`, `-Dwavpack=disabled`, `-Dadplug=disabled`,
  `-Daudiofile=disabled`, `-Dgme=disabled`, `-Dmodplug=disabled`, `-Dopenmpt=disabled`,
  `-Dsidplay=disabled` — Leave out decoders whose libraries are ports but not in `depends`
  ([libmad](#port-libmad), [faad2](#port-faad2), [wavpack](#port-wavpack), [adplug](#port-adplug),
  [audiofile](#port-audiofile), [libgme](#port-libgme), [libmodplug](#port-libmodplug),
  [libopenmpt](#port-libopenmpt), [libsidplayfp](#port-libsidplayfp)).
- `-Dmpcdec=disabled`, `-Dtremor=disabled`, `-Dwildmidi=disabled`, `-Dpsgplay=disabled`,
  `-Dvgmstream=disabled` — Leave out the decoders for Musepack, fixed-point Vorbis, WildMIDI,
  Atari SNDH and video-game audio streams. Their libraries are not ports.
- `-Dchromaprint=enabled` — Builds AcoustID fingerprinting, through
  [chromaprint](#port-chromaprint). A fingerprint is a short code computed from the sound of a
  track, which the AcoustID service uses to identify it.
- `-Dlame=enabled`, `-Dvorbisenc=enabled`, `-Dtwolame=enabled` — Build the MP3, Vorbis and MP2
  encoders. The recorder output uses them to write what is playing to a file.
- `-Dshine=disabled` — Leaves out the shine fixed-point MP3 encoder, which is not a port.
- `-Dsoxr=enabled`, `-Dlibsamplerate=enabled` — Build both resamplers. A resampler converts audio
  from one sample rate to another.
- `-Dsqlite=enabled` — Builds the sticker database, which stores the name/value pairs clients
  attach to songs.
- `-Dicu=enabled` — Builds Unicode collation (sorting text in the order a language expects), case
  folding and character-set conversion through [icu](#port-icu).
- `-Diconv=disabled` — Turns off the `iconv()` conversion path. mpd's build reads this option only
  when ICU is absent, so with ICU enabled it has no effect.
- `-Dpcre=enabled` — Builds support for regular expressions in filter expressions, through
  [pcre2](#port-pcre2).
- `-Dexpat=enabled` — Builds XML parsing through [expat](#port-expat), which the XSPF, ASX and RSS
  playlist plugins need.
- `-Dzlib=enabled` — Builds gzip compression of the database file, through [zlib](#port-zlib).
- `-Dbzip2=disabled`, `-Dzzip=disabled` — Leave out the bzip2 and ZIP archive plugins, which read
  music from inside an archive. Both libraries are ports but not in `depends`.
- `-Diso9660=enabled`, `-Dcdio_paranoia=enabled` — Build support for reading music from ISO 9660
  images and audio CDs, through [libcdio](#port-libcdio) and
  [libcdio-paranoia](#port-libcdio-paranoia).
- `-Dcurl=enabled` — Builds the HTTP input plugin, for internet radio and remote files.
- `-Dupnp=disabled`, `-Dlibmpdclient=disabled` — Leave out the UPnP database and the proxy
  database. The libraries they need, pupnp, npupnp and libmpdclient, are not ports.
- `-Dnfs=disabled`, `-Dsmbclient=disabled`, `-Dwebdav=disabled` — Leave out NFS, SMB and WebDAV
  storage, three ways to read music from another machine. [libnfs](#port-libnfs) and
  [samba](#port-samba) are ports but not in `depends`. Upstream itself leaves `smbclient` off by
  default and documents in `meson_options.txt` that libsmbclient crashes mpd.
- `-Dqobuz=disabled` — Leaves out the Qobuz streaming client.
- `-Dudisks=disabled`, `-Ddbus=disabled` — Leave out support for removable media through udisks2,
  and the D-Bus support it needs. D-Bus is the message bus desktop programs use to call each
  other. The daemon talks to no bus.
- `-Dzeroconf=disabled` — Turns off announcing the daemon on the network over Avahi or Bonjour.
- `-Dio_uring=enabled` — Reads files through io_uring, a Linux kernel interface for asynchronous
  input and output, with [liburing](#port-liburing).
- `-Dsyslog=enabled` — Builds logging to syslog, the system log, which `log_file "syslog"` in
  `mpd.conf` chooses. A configuration with no `log_file` line does not log to syslog: mpd writes
  its log to standard error, and points that at `/dev/null` once it has started, unless it runs
  with `--stderr`.
- `-Dsystemd=disabled` — Installs no systemd unit files and builds no socket activation. KDOS has
  no systemd ([principles](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-Ddocumentation=enabled` — Builds the documentation with Sphinx, from
  [python3-sphinx](#port-python3-sphinx) in `depends`. As `enabled` rather than `auto`, a missing
  `sphinx-build` fails the configure instead of silently dropping the manual pages.
- `-Dhtml_manual=false` — Skips the HTML manual Sphinx would install under `/usr/share/doc/mpd`.
- `-Dmanpages=true` — Builds and installs `mpd.1` and `mpd.conf.5`.
