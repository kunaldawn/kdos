## About
[Dino]{.idx} is a chat client for XMPP (also called Jabber), an open standard for instant
messaging. It is written in Vala for GTK 4 and libadwaita. It offers one-to-one and group chats,
file transfer, end-to-end encryption with OMEMO or OpenPGP, and voice and video calls.

Most of those features are plugins in `/usr/lib/dino/plugins`. The build switches below decide
which of them exist.

## Flags
- `-Dset-install-rpath=false` — install the program and plugins without an RPATH to the library
  directory. An RPATH is a library search path stored inside a binary. This is upstream's default,
  stated explicitly.
- `-Dplugin-http-files=enabled` — file upload over HTTP (XEP-0363). This and the next four are
  `auto` features upstream, which means they are built when their libraries are found. With
  `enabled`, a missing library is a configure error instead of a smaller program.
- `-Dplugin-ice=enabled` — peer-to-peer connections through ICE, with [libnice](#port-libnice).
  ICE is a standard way for two machines behind routers to find a route to each other.
- `-Dplugin-omemo=enabled` — OMEMO end-to-end encryption, with [libomemo-c](#port-libomemo-c) and
  [libgcrypt](#port-libgcrypt).
- `-Dplugin-openpgp=enabled` — OpenPGP encryption through [gpgme](#port-gpgme).
- `-Dplugin-rtp=enabled` — voice and video calls, carried over GStreamer.
- `-Dplugin-rtp-webrtc-audio-processing=enabled` — echo cancellation and noise suppression for
  calls, with [webrtc-audio-processing](#port-webrtc-audio-processing). Without the library,
  upstream leaves the voice processor out. With this switch the configure stops instead.
- `-Dplugin-rtp-vp9=enabled` — offer the VP9 video format in video calls, through GStreamer's
  `vp9enc` and `vp9dec`. It is off by default upstream. VP8 is compiled in whatever the switches
  say.
- `-Dplugin-rtp-h264=disabled` — no H.264 in calls (`x264enc` and the H.264 decoders). This is
  upstream's default, stated.
- `-Dplugin-rtp-msdk=disabled` — no Intel Media SDK encoders and decoders (`msdk…` elements).
  With `-Dplugin-rtp-vaapi=disabled` there are no VA-API ones either (`vaapi…` elements, from
  gstreamer-vaapi, which the tree does not carry). Both are upstream's defaults, stated.
- `-Dplugin-notification-sound=enabled` — play a sound for incoming messages through
  [libcanberra](#port-libcanberra). It is off by default upstream.

## Notes
The VP9, H.264, Media SDK and VA-API switches only compile in a codec and the names of the
GStreamer elements that handle it. The elements themselves come from the GStreamer plugin ports
at run time. Dino checks each one (`is_element_supported` in `plugins/rtp/src/codec_util.vala`)
before it offers the codec.

`build.sh` uses `rsvg-convert` to render the scalable icon to PNGs at four sizes. It also writes
its own `im.dino.Dino.desktop` over the one that upstream installs. Like upstream's, this desktop
entry registers Dino for `xmpp:` links.
