## About
libsoup is the GNOME project's library for HTTP, the protocol of the web. A program links it to
make HTTP requests as a client or to answer them as a server. It is built on GIO, the input and
output library that comes with GLib. This port is its `libsoup-3.0` API.

On KDOS, GStreamer's `souphttpsrc` and its adaptive streaming demuxers load libsoup at run time.
It also links into [geoclue](#port-geoclue), [gvfs](#port-gvfs), [webkitgtk](#port-webkitgtk) and
other GNOME-stack applications. Its `https://` connections go through the GIO TLS module that
[glib-networking](#port-glib-networking) installs. TLS is the encryption under `https://`.

## Flags
- `-Dgssapi=enabled` — Build Negotiate (Kerberos/SPNEGO) HTTP authentication, a way to log in to
  a web server with a Kerberos identity, through [krb5](#port-krb5). Each `enabled` feature below
  stops `meson setup` when what it needs is missing. The default, `auto`, would build without
  the feature.
- `-Dntlm=enabled` — Build NTLM HTTP authentication, a challenge-and-response login scheme from
  Microsoft. `meson setup` stops if it cannot find the `ntlm_auth` program below.
- `-Dntlm_auth=/usr/bin/ntlm_auth` — The path of Samba's `ntlm_auth` helper. libsoup runs it to
  answer an NTLM challenge with the user's own credentials. Meson looks the program up when the
  build is configured and compiles its full path into the library. Upstream's default is the bare
  name, found through `PATH`. [samba](#port-samba) is in `depends` so that the helper is there.
- `-Dbrotli=enabled` — Decode `Content-Encoding: br` responses, which a server has compressed
  with Brotli, using [brotli](#port-brotli).
- `-Dzstd=enabled` — Decode `Content-Encoding: zstd` responses, compressed with Zstandard, using
  [zstd](#port-zstd).
- `-Dtls_check=false` — Skip a test at configure time. The test compiles and runs a program
  that asks GIO whether its default TLS backend supports TLS. Upstream offers the switch to
  packagers, because glib-networking is needed only at run time. It is in `depends` here, so the
  installed library has its TLS module.
- `-Dintrospection=enabled` — Generate `Soup-3.0.typelib` and its GIR. These files describe the
  library's API so that language bindings can call it from languages other than C.
- `-Dvapi=disabled` — Generate no bindings for the Vala language.
- `-Dautobahn=disabled` — Build none of the Autobahn WebSocket conformance tests. With
  `-Dpkcs11_tests=disabled` the build also leaves out the PKCS #11 tests. `-Dtests=false`
  already builds no tests.
- `-Dsysprof=disabled` — Do not link the sysprof profiler's capture library.
