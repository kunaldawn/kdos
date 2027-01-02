## About

GStreamer is a media framework: programs play, record and convert audio and video with a pipeline of
elements. This port is the core library, `gst-launch-1.0` and `gst-inspect-1.0`. The elements are in
[gst-plugins-base](#port-gst-plugins-base) and the good, bad, ugly and libav sets.

## Flags

- `-Dptp-helper=disabled` — the helper would be installed setuid root; see
  [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
- `-Dlibunwind=enabled` — gives stack traces, which musl has no `backtrace()` for; from
  [libunwind-nongnu](#port-libunwind-nongnu).
- `-Dlibdw=enabled` — adds the file and line to those traces.
- `-Dbash-completion=enabled` — completes element names in the shell.

## Notes

- Every other GStreamer library's introspection data includes this one's, so keep
  `-Dintrospection=enabled`.
- `--libexecdir=/usr/lib` must be the same in every GStreamer port: the path of `gst-plugin-scanner`
  is compiled in.
