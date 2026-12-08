## About

GStreamer is a media framework: a set of libraries that programs use to play, record and convert
audio and video. It is built around pipelines. Small parts called elements each read, decode,
convert, encode or write media, and they are linked into a pipeline. An application drives the
pipeline instead of handling codecs itself.

This port is the core. It holds:

- `libgstreamer-1.0` and the base, controller, net and check libraries;
- the `gst-launch-1.0`, `gst-inspect-1.0` and `gst-typefind-1.0` tools;
- the plugin scanner.

The elements themselves come from [gst-plugins-base](#port-gst-plugins-base) and the good, bad,
ugly and libav sets. GTK's media widgets, WebKitGTK's audio and video, Qt Multimedia and the
GStreamer-based players, editors and recorders are built on it.

## Flags

- `--libexecdir=/usr/lib` — Sets where helper programs go. The two here, `gst-plugin-scanner` and
  `gst-completion-helper`, are installed into `<libexecdir>/gstreamer-1.0`, so here into
  `/usr/lib/gstreamer-1.0`, and the scanner's path is compiled into the library. Every GStreamer
  port in the tree passes the same directory.
- `-Dintrospection=enabled` — Installs `Gst-1.0.gir` and the `GstBase`, `GstCheck`, `GstController`
  and `GstNet` GIRs. A GIR is a file that describes a library's functions so that other languages
  can call them. Every other GStreamer GIR includes these, and Python programs load them through
  `gi.require_version('Gst', '1.0')`.
- `-Ddoc=disabled`, `-Dexamples=disabled`, `-Dtests=disabled` — Builds no documentation, examples
  or tests.
- `-Dptp-helper=disabled` — Builds no `gst-ptp-helper`, the program behind GStreamer's PTP network
  clock. It is installed setuid root (it runs with root's rights whoever starts it) or with
  network capabilities, so that it can bind PTP's privileged ports. It is not among the setuid
  binaries the tree produces (see
  [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).
- `-Dlibunwind=enabled` — Walks the stack with libunwind, from
  [libunwind-nongnu](#port-libunwind-nongnu). The stack is the chain of function calls that led
  to the current point. `gst_debug_get_stack_trace()` and the leaks tracer's stack traces report
  it. musl, the C library KDOS uses, has no `backtrace()`, so without libunwind both print nothing.
- `-Dlibdw=enabled` — Adds the source file and line to each frame of that trace through elfutils'
  libdw. `enabled` turns both backtrace switches from probes into requirements, so a missing
  library fails setup.
- `-Dbash-completion=enabled` — Installs the bash completion for the tools, which fills in a
  command when you press Tab. It runs `gst-completion-helper` and is built against
  [bash-completion](#port-bash-completion).
- `-Dnls=disabled` — Builds and installs no translated messages. KDOS ships English only
  (see [the size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Dgst_debug=true` — Keeps the debugging subsystem (`GST_DEBUG` categories and logs). This is
  upstream's default, and the recipe states it explicitly.
