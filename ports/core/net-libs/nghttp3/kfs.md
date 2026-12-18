## About

nghttp3 is a C library, `libnghttp3`, that implements HTTP/3. HTTP/3 (RFC 9114) is the mapping of
HTTP onto QUIC, a transport protocol that runs over UDP. The library also implements QPACK, the
header compression of HTTP/3 (RFC 9204). It does not carry a QUIC transport of its own. The
caller pairs it with one, and in this tree that is [ngtcp2](#port-ngtcp2).

[curl](#port-curl) links the two for its HTTP/3 support, and [wireshark](#port-wireshark) links
nghttp3 to decompress the headers of HTTP/3 traffic it captures.

## Flags

- `--enable-lib-only` — build the library only. The one thing it leaves out is the `examples`
  directory. The `qpack` program there is a `noinst_PROGRAMS` target, which is automake's name
  for a program that is built but never installed, and it is compiled with the C++ compiler.
