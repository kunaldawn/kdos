## About
[Dino]{.idx} is an XMPP chat client for GTK 4, with group chats, file transfer, OMEMO and OpenPGP
encryption, and voice and video calls. Most of this is in plugins, which the switches below choose.

## Flags
- `-Dplugin-http-files=enabled`, `-Dplugin-ice=enabled`, `-Dplugin-omemo=enabled`,
  `-Dplugin-openpgp=enabled`, `-Dplugin-rtp=enabled` — Stop on a missing library. Under `auto` the
  plugin is left out.
- `-Dplugin-rtp-webrtc-audio-processing=enabled` — The same for echo cancellation in calls.
- `-Dplugin-rtp-vp9=enabled` — Offer VP9 video, which is off by default. VP8 is always there.
- `-Dplugin-notification-sound=enabled` — Play a sound for a message, which is off by default.

## Notes
The codec switches compile in only the names of GStreamer elements. Dino offers a codec when a
GStreamer plugin provides it at run time.
