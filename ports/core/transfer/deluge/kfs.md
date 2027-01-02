## About

[Deluge]{.idx} is a BitTorrent client: the daemon `deluged`, with a GTK 3 window, a web interface
and a console.

## Patches

- `pyopenssl-26.patch` — Makes the daemon's certificate with `cryptography`; pyOpenSSL no longer has `X509Req`, and the first start would fail.
- `release-check-off-by-default.patch` — Turns off the release check at every start; a preference turns it on.

## Notes

- **[libtorrent-rasterbar](#port-libtorrent-rasterbar) must be 2.0.** With the 2.1 binding `deluged`
  stops at start.
- **Unpack the plugin eggs.** The plugin scan reads no zipped `.egg`, and a plugin's interface files
  come out of a zip as a temporary copy that is gone when it opens them.
- Keep `runtime = python3-mako`. kpkg does not see that `deluge-web` imports it, and a prebuilt
  install would leave it out.
- Put no port's module in the bundle. `ifaddr` is left out because [cura](#port-cura) carries it,
  and two packages cannot own one path.
- `hatch-fancy-pypi-readme` and `rjsmin` are for the build only, so they go into
  `$SRC_ROOT/backends`.
