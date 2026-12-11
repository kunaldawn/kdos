## About

mpv is a media player that you start from a command line or by opening a file. It uses no
toolkit, the kind of library most programs draw their buttons and menus with. It draws video
with its own GPU renderer straight onto a Wayland surface, and its controls, statistics overlay
and console are Lua scripts built into the binary.

The port builds two more things that other packages need:

- `libmpv`, the playback engine as a library. Front ends such as [haruna](#port-haruna) draw
  their windows around it. ([smplayer](#port-smplayer) runs the `mpv` program itself inside its
  window instead.)
- Support for loading C plugins, extensions written in C. One is
  [mpv-mpris](#port-mpv-mpris), which puts mpv on the session bus for the media keys and the panel.

Nearly every optional part is named on or off. A meson feature left at `auto` is built when its
library happens to be in the build root, the directory tree the package is built in. Naming each
one keeps the player the same on every build and turns a missing library into a failed
configure.

## Flags

- `-Dlibmpv=true`, `-Dcplayer=true` — Build both the shared library and the `mpv` program.
- `-Dbuild-date=false` — Leave the compile time out of the binary. With it in, two builds of the
  same source differ
  ([Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages)).
- `-Dcplugins=enabled` — Load C plugins from `~/.config/mpv/scripts` and the system script
  directory; [mpv-mpris](#port-mpv-mpris) is one.
- `-Dwayland=enabled`, `-Dgl=enabled`, `-Degl=enabled`, `-Degl-wayland=enabled` — The Wayland
  output, and OpenGL on it through Mesa's EGL. This is the default path on the desktop.
- `-Degl-drm=enabled`, `-Dgbm=enabled`, `-Ddrm=enabled` — Video straight to the display through
  KMS, the kernel's display interface, with no compositor running (`--vo=gpu --gpu-context=drm`,
  or `--vo=drm`).
- `-Ddmabuf-wayland=enabled` — `--vo=dmabuf-wayland`, which hands decoded frames to the compositor
  as DMA-BUFs (buffers shared with the graphics driver) instead of drawing them.
- `-Dvulkan=enabled` — The Vulkan rendering context. The renderer itself is
  [libplacebo](#port-libplacebo), a required dependency built with its Vulkan and OpenGL backends,
  so `--vo=gpu-next` runs on Vulkan where a device answers and on OpenGL through EGL where none
  does.
- `-Dshaderc=disabled`, `-Dspirv-cross=disabled` — Leave out two shader tools. shaderc is a
  second GLSL compiler beside the [glslang](#port-glslang) libplacebo uses. SPIRV-Cross is not a
  port.
- `-Dx11=enabled`, `-Degl-x11=enabled`, `-Dx11-clipboard=enabled` — A second output for a front
  end that embeds mpv by X11 window id, as SMPlayer does with `--wid`; without an X11 output such a
  front end plays the sound with no picture. The window is drawn with OpenGL through EGL, and the
  clipboard is the X11 one. The libraries are the X client libraries, served by Xwayland; no X
  server is involved on the login path
  ([principles](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)).
- `-Dgl-x11=disabled`, `-Dxv=disabled`, `-Dvdpau=disabled`, `-Dvdpau-gl-x11=disabled` — Leave out
  GLX, the XVideo output and VDPAU decode. That leaves EGL as the only OpenGL route on X11 and
  VA-API as the only hardware decoder.
- `-Dvaapi-x11=disabled` — Leave out VA-API on an X11 window. It needs a libva built with its X11
  backend, and [libva](#port-libva) is built with `-Dwith_x11=no`.
- `-Dvaapi=enabled`, `-Dvaapi-drm=enabled`, `-Dvaapi-wayland=enabled` — Hardware decoding, where
  the graphics card decodes the video, through [libva](#port-libva), presented on DRM and on
  Wayland.
- `-Dcuda-hwaccel=disabled`, `-Dcuda-interop=disabled` — Leave out NVIDIA CUDA decoding, whose
  toolkit is not a port.
- `-Dsixel=enabled` — `--vo=sixel`, video drawn as sixel pictures in a terminal that supports
  them, Konsole among them. Sixel is a way to send a picture to a terminal as text. The output
  reaches a terminal where no compositor runs: a serial line, an ssh login or a console terminal.
  mpv builds its other terminal outputs, `--vo=tct` and `--vo=kitty`, with no switch.
- `-Dcaca=disabled` — Leave out the libcaca text-art output; libcaca is not a port.
- `-Dpipewire=enabled`, `-Dalsa=enabled`, `-Djack=enabled` — The PipeWire and ALSA sound outputs,
  and JACK, which builds against the `libjack` that [pipewire](#port-pipewire) provides.
- `-Dpulse=disabled`, `-Dopenal=disabled`, `-Dsdl2-audio=disabled` — Leave out further routes to
  the sound server the PipeWire output already reaches; the PulseAudio protocol is served by
  PipeWire itself.
- `-Dsndio=disabled`, `-Doss-audio=disabled` — Leave out the sndio and OSS outputs. sndio is not
  a port.
- `-Dsdl2-video=disabled`, `-Dsdl2-gamepad=disabled` — Leave out SDL's video output and gamepad
  input.
- `-Dlua=luajit` — The scripting layer, and with it the on-screen controller, the stats overlay
  and the console. mpv accepts Lua 5.1 or 5.2; [luajit](#port-luajit) is 5.1 with 5.2
  extensions.
- `-Djavascript=disabled` — Leave out JavaScript scripting, which needs MuJS, not a port.
- `-Drubberband=enabled` — The `rubberband` audio filter, which shifts pitch and tempo.
- `-Dzimg=enabled` — The [zimg](#port-zimg) scaler, used for software conversions and screenshots
  in preference to libswscale.
- `-Djpeg=enabled` — JPEG screenshots.
- `-Duchardet=enabled` — Detect the character set of an external subtitle file. With it,
  `--sub-codepage=auto`, the default, converts a CP1251, GBK or Shift-JIS subtitle instead of
  showing it garbled.
- `-Diconv=enabled`, `-Dzlib=enabled`, `-Dlcms2=enabled`, `-Dlibarchive=enabled`,
  `-Dlibavdevice=enabled` — In that order: character-set conversion, zlib-compressed Matroska
  tracks, ICC colour management, playing files from inside archives (`archive://`), and FFmpeg's
  capture devices as inputs.
- `-Dlibbluray=enabled`, `-Ddvdnav=enabled`, `-Ddvda=enabled`, `-Dcdda=enabled` — `bd://`,
  `dvd://`, DVD-Audio (`dvda://`) and `cdda://` input, through [libbluray](#port-libbluray),
  [libdvdnav](#port-libdvdnav), [libdvdread](#port-libdvdread) and
  [libcdio-paranoia](#port-libcdio-paranoia). mpv builds `dvdnav`, `dvda`, `cdda` and `dvbin`, like
  `jack` and `x11`, only as a GPL build, which this is: `-Dgpl` keeps its default of `true`.
- `-Ddvbin=enabled` — `dvb://` television input, which needs only the kernel's DVB headers.
- `-Dvapoursynth=disabled` — Leave out the VapourSynth filter; VapourSynth is not a port.
- `-Dsubrandr=disabled` — Leave out the subrandr renderer for SRV3 and WebVTT subtitles;
  subrandr is not a port. WebVTT subtitles are still converted by FFmpeg and drawn by libass.
- `-Dlibcurl=disabled` — No libcurl stream backend; `http://` and `https://` input stays with
  FFmpeg's own protocols.
- `-Dmanpage-build=enabled` — Build the manual page `mpv.1` with rst2man from
  [python3-docutils](#port-python3-docutils).

## Notes

[yt-dlp](#port-yt-dlp) is in `depends`, the recipe's list of required packages, but the build
does not use it. mpv's built-in `ytdl_hook` script runs it at play time when given a web address.

`build.sh` installs `/etc/mpv/mpv.conf`, the system configuration that the program reads before
`~/.config/mpv/mpv.conf`. It has one line, `gpu-sw=yes`, which lets mpv render in software.

Without that line mpv refuses every rendering context it suspects is software, the Wayland one
on llvmpipe (Mesa's software renderer) among them. It then falls through to its X11 EGL context,
which on a session with no X display stops on the assertion `!vo->x11`. The result is that in a
virtual machine, or on a machine with no GPU driver, the player never opens.

The option does nothing on a hardware context, and `libmpv` front ends read no configuration
file unless they ask.
