## About

[mpg123]{.idx} decodes MP3: the libraries `libmpg123`, `libout123` and `libsyn123`, and the `mpg123`
player. [lame](#port-lame), [libsndfile](#port-libsndfile) and [vlc](#port-vlc) use it.

## Flags

- `--with-audio=alsa` — Builds the ALSA output only; a PulseAudio or PortAudio output would make a
  dependency cycle through [libsndfile](#port-libsndfile).
- `--with-default-audio=alsa` — Tries no output module the package does not carry.
- `--with-network=exec` — Fetches HTTPS streams by running `curl` or `wget`.
