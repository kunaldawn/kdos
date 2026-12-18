## About
[baresip]{.idx} is a SIP softphone, which is a telephone in the form of a program. SIP (the
Session Initiation Protocol) is the standard internet protocol for setting up calls. baresip
registers with a SIP account, then makes and takes voice and video calls.

Its features live in loadable modules: codecs (the encoders and decoders for sound and video),
audio and video devices, NAT traversal (getting a call through a home router), media encryption
and user interfaces.

baresip runs in a terminal, and its desktop entry, `Telephone`, opens it in one. It is built on
[libre](#port-libre), the SIP and media library from the same project.

## Flags
- `-DSTATIC=OFF` — build `libbaresip` and every module as shared objects, which are separate files
  that baresip loads by the names listed in its configuration. This is already upstream's default
  on every system except Windows, and the port states it explicitly.
- `-DDEFAULT_AUDIO_DEVICE=pipewire,default` — set the audio device that is compiled into the
  program (`default_audio_device()` in `src/config.c`), in place of `alsa,default`. The same value
  decides the template that baresip writes as `~/.baresip/config` on its first run. With a
  `pipewire` device, the line `module pipewire.so` is written uncommented, and `alsa.so` and
  `pulse.so` are commented out. Calls then go to
  [PipeWire](../../../../docs/kdos/03-architecture/session.md#audio), the session's sound server.
- `-DMODULES` — the list of modules to build. `build.sh` joins it from the `modules` array at its
  top into the `;`-separated list that CMake expects. Upstream's default list is every module it
  has, and each module builds whenever the library it needs is found. The set would then follow
  whatever happens to be installed in the build root. Naming the modules fixes the set. Three
  groups are left out:
  - the modules for other systems (Android, macOS, Windows, BSD);
  - modules whose library the tree does not carry: AMR, AV1, G.722 and G.722.1, ZRTP, and
    packet-loss concealment through spandsp. The `aptx` module looks for `libopenaptx`, where the
    tree has the `libfreeaptx` fork. `webrtc_aec` looks only for `webrtc-audio-processing-1`,
    which is not the API that the
    [webrtc-audio-processing](#port-webrtc-audio-processing) port installs;
  - modules whose library the tree does carry but this port does not use: `gtk`, `x11`, `pulse`,
    `jack` (PipeWire's `libjack`; see
    [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host)),
    `portaudio`, `gst`, `mqtt` and `codec2`.

## Patches
- `default-modules.patch` — changes the configuration template in `src/config.c` so that the `opus`, `avcodec`, `vp8`, `vp9` and `sdl` modules are loaded instead of commented out. baresip writes the template only when `~/.baresip/config` does not exist. Upstream comments these lines out because a `module` line for a module that is not installed is a start-up error; this port builds and installs all five, so the lines are safe here. Without them, a phone on its first run negotiates only G.711, has no video codec and has nowhere to show a picture. The camera stays a choice: `v4l2` is built, but its line is left as upstream wrote it. So are the lines for `x11`, which is not built, and `fakevideo`.

## Notes
A module named in `MODULES` is still skipped without an error when its library is missing. Each
module's own `CMakeLists.txt` returns without an error when its `find_package` call (CMake's search for a
library) fails. For that reason every library that a listed module links is in `depends`. If you
add a module to the list, add its library to `depends` too.

`build.sh` deletes upstream's `com.github.baresip.desktop` and writes `baresip.desktop` with
`Terminal=true`. The terminal is needed because the generated configuration loads the `stdio` and
`menu` modules as the interface, and they read keys from the terminal.
