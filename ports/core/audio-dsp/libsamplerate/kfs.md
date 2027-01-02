## About

libsamplerate, also called Secret Rabbit Code, is a [sample-rate converter]{.idx} library.
[rubberband](#port-rubberband), [alsa-utils](#port-alsa-utils), [mpd](#port-mpd),
[ardour](#port-ardour) and [vlc](#port-vlc) are among the ports that link it.

## Flags

- `-DLIBSAMPLERATE_EXAMPLES=OFF` — the examples are on by default and look for libsndfile and ALSA,
  which this port does not depend on.
