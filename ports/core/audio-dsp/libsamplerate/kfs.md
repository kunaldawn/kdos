## About

libsamplerate, also called Secret Rabbit Code, is the [sample-rate converter]{.idx} library from
the libsndfile project. Digital audio is a series of samples, and the sample rate is how many of
them there are per second. A converter turns audio recorded at one rate into audio at another.

The library offers:

- three band-limited sinc converters that trade quality against computation. The best of them
  has a 145 dB signal-to-noise ratio and a passband reaching 96% of the theoretical bandwidth;
- a linear converter and a zero-order-hold converter, for when speed matters more.

In KDOS [rubberband](#port-rubberband) is built against it rather than its own built-in
resampler, and [alsa-utils](#port-alsa-utils), [mpd](#port-mpd), [ardour](#port-ardour) and
[vlc](#port-vlc) are among the ports that link it.

## Flags

- `-DBUILD_SHARED_LIBS=ON` — Build `libsamplerate.so`, a shared library that programs load when
  they start. The project leaves the choice to CMake, whose default is a static archive, a
  library that is copied into each program when it is built.
- `-DLIBSAMPLERATE_EXAMPLES=OFF` — Skip the example programs, which are on by default when the
  project is built on its own. They are not installed, and they look for libsndfile and ALSA,
  neither of which this port depends on.
