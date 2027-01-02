## About

libsoup is GNOME's HTTP library. GStreamer's HTTP source loads it, and [geoclue](#port-geoclue),
[gvfs](#port-gvfs) and [webkitgtk](#port-webkitgtk) link it.

## Flags

- `-Dgssapi=enabled` — Kerberos login through [krb5](#port-krb5).
- `-Dntlm_auth=/usr/bin/ntlm_auth` — the helper for `-Dntlm=enabled`; setup stops when it is
  missing, so [samba](#port-samba) is in `depends`.
- `-Dtls_check=false` — do not test for TLS at configure time.
- `-Dsysprof=disabled` — no profiler.

## Notes

`https://` needs the TLS module of [glib-networking](#port-glib-networking) at run time. The build
does not miss it, so keep it in `depends`.
