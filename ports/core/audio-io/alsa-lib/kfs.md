## About

ALSA, the [Advanced Linux Sound Architecture]{.idx}, is how Linux talks to sound cards. The
drivers live in the kernel; alsa-lib is the half that runs in user space, which means in ordinary
programs. It provides two things:

- `libasound`, the library through which a program opens a sound card's PCM (digital audio
  playback and capture), mixer, MIDI and timer devices.
- A configuration language, read from `/usr/share/alsa/alsa.conf`, that defines virtual devices
  on top of the real ones.

On KDOS, every program that plays or records sound without a sound-server library of its own goes
through alsa-lib, which is why so many ports depend on it. PipeWire, the sound server, uses it in
both directions: it drives the cards through alsa-lib, and it offers itself back to plain ALSA
programs as a device.

## Notes

- **The defaults are the build.** `configure`, the script that prepares the source for
  compiling, is given only the prefix. alsa-lib builds shared libraries only by default
  (`AC_DISABLE_STATIC`). The configuration directory, `/usr/share/alsa`, and the plug-in
  directory, `/usr/lib/alsa-lib`, both follow from `/usr`. A different prefix moves both
  directories, and every ALSA plug-in that another port installs has to land in that plug-in
  directory, because that is where the library loads plug-ins from.
- **Its two dependencies are data.** `alsa-ucm-conf` installs the use-case files under
  `/usr/share/alsa/ucm2`, which `libasound` reads at run time to set up a card's mixer paths.
  `alsa-topology-conf` installs the DSP topology sources under `/usr/share/alsa/topology`.
  Naming them as dependencies makes installing the library pull them in.
- **Where the default device goes is not decided here.** `alsa.conf`'s `@hooks` read
  `/etc/alsa/conf.d`, and the file KDOS ships there makes `pcm.!default`, the device a program
  gets when it asks for none in particular, PipeWire. See
  [Reaching the graph from a plain ALSA program on the host](../../../../docs/kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).
