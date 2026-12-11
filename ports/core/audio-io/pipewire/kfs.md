## About
PipeWire carries sound and video between programs and devices. It arranges them as a graph: each
program, sound card or camera is a node, and PipeWire passes the streams along the links between
them. Every sound and every captured screen on KDOS goes through that graph.

It does two jobs:

- **It is the sound server.** `pipewire-pulse` stands in for PulseAudio and PipeWire's own
  `libjack.so.0` stands in for JACK, so PulseAudio, JACK and plain ALSA programs all land in the
  same graph.
- **It carries video.** This is how a screencast reaches a recorder: KWin publishes the screen as
  a node, and Spectacle, OBS or a browser asks the ScreenCast portal for it.

The session starts `pipewire`, then [wireplumber](#port-wireplumber), then `pipewire-pulse`, once
per user; see [Audio](../../../../docs/kdos/03-architecture/session.md#audio). Many ports depend
on it, from [kpipewire](#port-kpipewire), [plasma-pa](#port-plasma-pa) and the portals to the
browsers and the music software.

The KDOS build differs from a distribution's in three ways:

- It builds no session manager of its own. The session manager is the program that discovers
  devices and connects streams to them, and on KDOS it is WirePlumber, a separate port.
- It carries no systemd or X11 code, and takes logind, the service that tracks login sessions,
  from [elogind](#port-elogind).
- It names every optional feature on or off instead of leaving it to `auto`. A meson feature left
  on `auto` turns itself off without a word when its library is missing, and the resulting
  PipeWire then lacks a codec or a module with nothing to say why. The `depends` line is the list
  of those libraries.

## Flags
- `-frandom-seed=pipewire` — Fixes the number GCC names each object's link-time optimisation
  sections with. That number is otherwise random, so with the flag an object built twice comes
  out the same. Each of the media and drawing libraries built with LTO adds it; see the LTO rule
  in [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-Db_lto=true` — Builds with link-time optimisation (LTO), where the compiler optimises across
  the whole program at link time. PipeWire is one of the few hot libraries the tree gives LTO to,
  because the desktop spends much of its time in it.
- `-Ddocs=disabled`, `-Dman=enabled` — Builds the manual pages and not the HTML API reference.
  The manual pages are generated with doxygen and python3, which is why those two are in
  `depends`. With either missing, `-Dman=enabled` stops the configure step.
- `-Dtests=disabled`, `-Dexamples=disabled` — Builds neither upstream's tests nor its example
  programs.
- `-Dffmpeg=enabled` — Builds the SPA plugin that decodes and encodes compressed audio with
  [ffmpeg](#port-ffmpeg)'s libraries. SPA is PipeWire's own plugin interface.
- `-Dpw-cat-ffmpeg=enabled` — Lets `pw-cat`, `pw-play` and `pw-record` read and write any format
  ffmpeg knows, not only those libsndfile does.
- `-Dalsa=enabled` — Builds the SPA plugin that drives sound cards through
  [alsa-lib](#port-alsa-lib).
- `-Dpipewire-alsa=enabled` — Builds the ALSA plugin that lets a plain ALSA program play into
  PipeWire. PipeWire installs its configuration drop-ins where alsa-lib does not look, so KDOS
  reaches the plugin through `/etc/alsa/conf.d/99-kdos-pipewire.conf`; see
  [Reaching the graph from a plain ALSA program on the host](../../../../docs/kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).
- `-Dcompress-offload=enabled` — Builds the ALSA compress-offload sink, which hands compressed
  audio to a sound card's own decoder where the hardware has one.
- `-Dudev=enabled` — Finds sound cards and cameras through [eudev](#port-eudev).
- `-Ddbus=enabled` — Builds the parts that talk over D-Bus, the message bus programs use to call
  one another: the Bluetooth plugin's link to BlueZ, real-time scheduling through RealtimeKit,
  the portal module and `pw-reserve`'s device reservation.
- `-Dlibusb=enabled` — Links [libusb](#port-libusb) into the Bluetooth plugin, which uses it for
  adapter quirks.
- `-Dselinux=disabled` — Builds no SELinux integration. KDOS runs no SELinux.
- `-Dbluez5=enabled` — Builds the Bluetooth audio plugin, over [bluez](#port-bluez), with SBC
  from [sbc](#port-sbc) always present.
- `-Dbluez5-codec-aptx=enabled`, `-Dbluez5-codec-ldac=enabled`, `-Dbluez5-codec-aac=enabled`,
  `-Dbluez5-codec-lc3=enabled`, `-Dbluez5-codec-opus=enabled`, `-Dbluez5-codec-g722=enabled` —
  Builds the Bluetooth codecs: aptX from [libfreeaptx](#port-libfreeaptx), LDAC from
  [ldacbt](#port-ldacbt), AAC from [fdk-aac](#port-fdk-aac), LC3 for LE Audio from
  [liblc3](#port-liblc3), Opus from [opus](#port-opus), and G.722. They are named one by one
  because each is `auto` upstream, and a headset whose codec was quietly left out falls back to
  SBC.
- `-Dbluez5-codec-lc3plus=disabled`, `-Dbluez5-codec-ldac-dec=disabled`,
  `-Dbluez5-plc-spandsp=disabled` — Leaves out the LC3plus codec, LDAC decoding and SpanDSP's
  packet loss concealment. Their libraries are not in the tree.
- `-Dreadline=enabled` — Gives `pw-cli`'s interactive mode line editing, with
  [readline](#port-readline).
- `-Dlibpulse=enabled` — Builds `module-pulse-tunnel`, which sends a stream to a PulseAudio server
  on another machine. [libpulse](#port-libpulse) is the client library only; the server on this
  machine stays `pipewire-pulse`.
- `-Dfftw=enabled` — Gives the filter-chain convolver [fftw](#port-fftw)'s single-precision
  transforms, for room correction and headphone impulse responses. Without it the convolver uses
  its bundled pffft.
- `-Dopus=enabled` — Uses [opus](#port-opus) for the Bluetooth codec above and, through Opus's
  custom modes, for the NetJack2 streaming modules.
- `-Dgstreamer=enabled` — Builds the GStreamer elements, `pipewiresrc` and `pipewiresink`. The
  first is how anything reads a PipeWire node from a GStreamer pipeline, a screencast included.
  The cost is that every image with sound also carries [gstreamer](#port-gstreamer) and
  [gst-plugins-base](#port-gst-plugins-base), because a port is one package.
- `-Dgstreamer-device-provider=enabled` — Builds the GStreamer device provider, which lists
  PipeWire's nodes to a GStreamer application as devices.
- `-Djack=disabled` — Builds no SPA plugin that makes PipeWire a client of a separate JACK
  server. There is no JACK server.
- `-Dpipewire-jack=enabled`, `-Djack-devel=true`, `-Dlibjack-path=/usr/lib` — Builds PipeWire's
  own `libjack.so.0` and installs it, with JACK's headers and `jack.pc`, in `/usr/lib`. A JACK
  program then loads it from the default search path and needs no `pw-jack`; see
  [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host).
- `-Dpipewire-v4l2=disabled` — Builds no `pw-v4l2` shim. The shim is an `LD_PRELOAD` library, one
  loaded into a program ahead of the others so that it can intercept calls. It looks up
  `openat64` and `mmap64` with `dlsym`.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, exports
  no such large-file aliases, so both lookups return NULL, the shim calls them anyway, and every
  process started under it crashes on its first `open`.
- `-Dv4l2=enabled` — Builds the SPA plugin that puts a V4L2 camera on the graph, which
  WirePlumber's `api.v4l2.*` rules manage.
- `-Dlibcamera=enabled` — Builds the SPA plugin for cameras driven through
  [libcamera](#port-libcamera).
- `-Dvulkan=disabled` — Builds no Vulkan compute source or blit filter. No graph or session
  configuration on KDOS loads them.
- `-Droc=disabled` — Builds no ROC network streaming modules. roc-toolkit is not in the tree.
- `-Dlv2=enabled` — Lets a filter chain host LV2 plugins through [lilv](#port-lilv).
- `-Dsndfile=enabled`, `-Dpw-cat=enabled` — Builds `pw-cat`, `pw-play` and `pw-record`, which need
  [libsndfile](#port-libsndfile), and `spa-resample`, which resamples a sound file with
  PipeWire's own resampler. The filter chain also reads its convolver's impulse-response files
  through libsndfile.
- `-Davahi=enabled` — Builds local-network announcement and discovery through
  [avahi](#port-avahi). `pipewire-pulse` publishes its sinks and sources as a PulseAudio server
  does. The RTP session module announces its own sessions and finds its peers. Further modules
  find PulseAudio servers, AirPlay receivers and Snapcast servers to play to.
- `-Draop=enabled` — Builds the RAOP sink, which plays to an AirPlay receiver. Its encryption
  comes from [openssl](#port-openssl).
- `-Decho-cancel-webrtc=enabled` — Builds the echo canceller for calls, on top of
  [webrtc-audio-processing](#port-webrtc-audio-processing).
- `-Dlibmysofa=enabled` — Builds the filter chain's `sofa` spatializer, which places a sound
  around a listener on headphones from a SOFA head-related transfer function file, read with
  [libmysofa](#port-libmysofa).
- `-Debur128=enabled` — Builds the EBU R128 loudness meter and normaliser, from
  [libebur128](#port-libebur128).
- `-Donnxruntime=disabled` — Builds no neural-model filter node. No graph on KDOS loads one.
- `-Dlibffado=disabled` — Builds no FireWire audio driver module. libffado is not in the tree.
- `-Dlibsystemd=disabled`, `-Dsystemd-system-service=disabled`,
  `-Dsystemd-user-service=disabled` — Builds no systemd code and installs no unit files. KDOS has
  no systemd, and the user's services start PipeWire.
- `-Dlogind=enabled` — Used with `-Dlogind-provider=libelogind`. Together they link
  [elogind](#port-elogind)'s `libelogind` into the V4L2 plugin. The plugin then rechecks whether
  it may open each camera whenever a session starts, ends or changes, instead of watching each
  device node with inotify. Access to a camera follows the seat's active session, so after a user
  switch the camera appears in the session that now holds the seat. The provider defaults to
  `libsystemd`, so without the second flag the enabled feature looks for a library KDOS does not
  have and stops the configure step.
- `-Dsdl2=disabled` — SDL 2 is used only by example video players. `-Dexamples=disabled` leaves
  out all of them but `pipewire-jack`'s `video-dsp-play`, which is built whenever SDL 2 is found,
  so this switch is what keeps SDL 2 out of the build.
- `-Dx11=disabled`, `-Dx11-xfixes=disabled`, `-Dlibcanberra=disabled` — Builds no X11 bell module
  and nothing else that serves an X session. The desktop is Wayland, and libcanberra feeds only
  that X11 bell.
- `-Dflatpak=disabled`, `-Dsnap=disabled` — Builds no sandbox detection for Flatpak or Snap,
  neither of which KDOS uses. Boxed applications reach PipeWire through the shared runtime
  directory.
- `-Dgsettings=disabled`, `-Dgsettings-pulse-schema=disabled` — Builds no GSettings module and
  installs no GNOME schema for it.
- `-Davb=enabled` — Builds the AVB module, which streams audio over Ethernet with IEEE 1722.
- `-Drlimits-install=true` — Installs `/etc/security/limits.d/25-pw-rlimits.conf`, a file of
  resource limits. `pam_limits` applies it to every PAM session: SDDM's, a console login's and
  the one `turnstiled` opens for the user's services, which is where PipeWire runs. The file
  grants real-time priority 95, above PipeWire's server and client threads at 88 and 83, and
  nice -19 (upstream's defaults). Without it `module-rt` cannot promote a thread, the graph runs
  at nice 0, and a cycle missed under load is heard as a gap. KWin's own real-time request reads
  the same limit.
- `-Drlimits-match=@audio` — Gives those limits to the `audio` group, which every KDOS user
  account is in. Upstream's `@pipewire` names a group that does not exist here, which would make
  the file match no one.
- `-Drlimits-memlock=4096` — Lets a process of the group lock 4 MiB of memory, which covers
  PipeWire's locked buffer pool. The option is in kilobytes, and upstream's default of 4194304
  would let an unprivileged session pin 4 GiB.
- `"-Dsession-managers=[]"` — Builds no session manager as a meson subproject. Upstream's default,
  `['wireplumber']`, builds WirePlumber from a git checkout inside this build, which an offline
  build cannot fetch. KDOS builds it as its own port, [wireplumber](#port-wireplumber).

## Notes
`jack.pc` is the file that tells other builds JACK is installed. Once it is in place, any port
that leaves JACK support on auto-detection gets it or not according to whether it happens to
build after this one. Every port that can link JACK therefore names it on or off. A port this one
depends on, such as ffmpeg, cannot have it at all. The list is in
[JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host).

The daemon routes nothing by itself. Without WirePlumber running, devices are not discovered and
no stream reaches a sink.
