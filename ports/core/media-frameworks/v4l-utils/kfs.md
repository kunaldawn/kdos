## About

v4l-utils is the userspace half of [Video4Linux]{.idx}, the Linux kernel's interface to cameras and
other video devices. The kernel drives the hardware; this package gives programs the libraries and
tools to use it:

- `libv4l2` and `libv4lconvert`, which let a program read a webcam in a pixel format it
  understands whatever the camera sends;
- `libdvbv5` for DVB tuners, the receivers for digital television broadcasts;
- the tools `v4l2-ctl`, `media-ctl`, `v4l2-compliance`, `cec-ctl`, `ir-keytable` and
  `v4l2-tracer`.

GStreamer's camera source in gst-plugins-good, obs-studio, vlc, zbar, wine, sane-backends,
retroarch, qsstv, baresip and [qv4l2](#port-qv4l2) link it.

## Flags

- `-D_LARGEFILE64_SOURCE` — In `CFLAGS` and `CXXFLAGS`: musl, the C library KDOS uses, declares
  `open64` and `mmap64` only under this macro. `v4l2-tracer`'s preload library wraps those two
  functions and its retrace calls them; see
  [A glibc-only call on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-glibc-only-call-on-musl).
- `-Dudevdir=/lib/udev` — Install the udev rules and `ir-keytable`'s remote-control keymaps where
  eudev, the device manager, reads them; `/lib` is `/usr/lib` on KDOS.
- `-Dbpf=enabled` — Build `ir-keytable`'s BPF protocol decoders. BPF programs are small programs
  that run inside the kernel. The decoders are compiled with clang for the BPF target and loaded
  through libbpf, so `clang`, `libbpf` and `elfutils` are dependencies for this.
- `-Dgconv=disabled` — Build no gconv modules for the ARIB STD-B24 and EN 300 468 character sets
  DVB broadcasts use. gconv is glibc's converter-plugin interface, and musl has no `gconv.h`.
- `-Djpeg=enabled` — Let `libv4lconvert` decode JPEG and Motion-JPEG cameras through libjpeg-turbo.
- `-Dlibdvbv5=enabled` — Build `libdvbv5` and the `dvb*` tools.
- `-Dqv4l2=disabled` — With `-Dqvidcap=disabled`, build neither Qt program here, because this
  phase has no toolkit. The [qv4l2](#port-qv4l2) port builds them from the same source in
  `44_apps`.
- `-Dv4l2-tracer=enabled` — Build `v4l2-tracer`, which records and replays a program's V4L2 calls,
  through json-c.
- `-Dv4l-plugins=true` — With `-Dv4l-utils=true`, `-Dv4l-wrappers=true`,
  `-Dv4l2-compliance-libv4l=true`, `-Dv4l2-ctl-libv4l=true` and `-Dv4l2-ctl-stream-to=true`, build
  libv4l's plugin support, the utilities, the `v4l1compat` and `v4l2convert` preload wrappers, the
  libv4l paths in `v4l2-compliance` and `v4l2-ctl`, and `v4l2-ctl --stream-to`. All are on wherever
  their options are left unset; the recipe states them explicitly.
- `-Ddoxygen-doc=disabled` — Build no Doxygen documentation, the API reference generated from
  source comments.
