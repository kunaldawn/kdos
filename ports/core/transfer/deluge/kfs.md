## About
[Deluge]{.idx} is a BitTorrent client: a program that downloads and shares files over the
BitTorrent network. It is split in two. A daemon, `deluged`, runs in the background and does the
transfers, and separate interfaces drive it: the GTK 3 window `deluge-gtk`, the web interface
`deluge-web` and the console `deluge-console`.

Deluge is written in Python on Twisted, a networking library. It does its torrent work through
the Python binding of [libtorrent-rasterbar](#port-libtorrent-rasterbar). That binding must be of
the 2.0 series: the 2.1 binding lacks settings and names the daemon uses, and `deluged` stops at
start.

The port installs the daemon, the three interfaces, the `deluge` command that starts whichever
interface is set as the default, and the menu entry for the GTK window.

## Patches
- `pyopenssl-26.patch` — Rewrites `generate_ssl_keys()` in `deluge/crypto_utils.py` to use the `cryptography` package instead of `OpenSSL.crypto`. That function makes the daemon's key and self-signed certificate on its first start. The unpatched code builds a certificate request with `X509Req`, which the bundled pyOpenSSL does not have, so the first `deluged` start would stop with an `AttributeError`. The key is still 2048-bit RSA, the subject `CN=Deluge Daemon` and the validity three years; the serial number is random instead of 0. The patch's header says it is not yet submitted upstream.
- `release-check-off-by-default.patch` — Sets the core preference `new_release_check` to `False`, so the daemon does not ask deluge-torrent.org for a newer release at every start. You can turn the check back on in the preferences.

## Notes
- **The vendor bundle.** A vendor bundle is an archive of the extra Python libraries a port
  carries with it. This recipe sets `vendoring = python` with an explicit `pypackages` list: the
  libraries Twisted needs for TLS (pyOpenSSL, service-identity, pyasn1 and pyasn1-modules), and
  rencode and setproctitle. Everything else Deluge imports is a port in `depends`, among them
  [python3-twisted](#port-python3-twisted) and what it requires. Those must stay out of the
  bundle: a module two packages carry is a path two packages own, which kpkg refuses. How the
  three Python keys narrow a bundle is in
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- **Build backends stay out of the package.** Two bundled libraries are needed only while
  building. `hatch-fancy-pypi-readme` is a build plugin of service-identity. `rjsmin` is the
  minifier `minify_web_js.py` uses to build the web interface's minified scripts when no Closure
  compiler is installed. The first `pip3 install` puts the two into `$SRC_ROOT/backends`, which
  is on `PYTHONPATH`, so they reach the build and never `$PKG`, the directory the package is made
  from.
- **Two optional imports are left out.** `setup.py` lists `chardet` and `ifaddr` as extras.
  `ifaddr` is already in [cura](#port-cura)'s bundle, and a module two packages carry is a path
  two packages own, which kpkg refuses (see
  [Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)). Without
  `chardet`, `decode_bytes()` in `deluge/common.py` tries UTF-8 and then Latin-1, and the
  tracker-icon fetcher reads a tracker's HTML page as UTF-8.
- **The bundled plugins are unpacked.** Deluge's build makes each plugin a zipped `.egg` file. The
  loop after the install unpacks each into a directory of the same name, for two reasons:
  - The plugin scan of `no-pkg_resources.patch` reads `.egg` directories, `.egg-info` and
    `.dist-info`, and never a zipped `.egg`. A zipped plugin dropped into
    `~/.config/deluge/plugins` is not found either.
  - `resource_filename()` in `deluge/common.py` hands a plugin's interface files out of a zip as
    a temporary copy, and that copy is gone by the time the plugin opens it.
- **English only.** Every directory under `deluge/i18n` except the English ones is removed.
- **The menu entry** is written by `build.sh`. `gtkui.py` calls `set_prgname('deluge')`, so the
  window's app_id is `deluge`, which `StartupWMClass` names. The entry claims no MIME type or URL
  scheme, so Deluge is not offered as the handler for `.torrent` files or magnet links.
- The ExtJS library inside the web interface ships as upstream built it; see
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

- **`runtime = python3-mako`.** The web interface, `deluge-web`, renders its pages with Mako
  (`deluge/ui/web/common.py`). That file is a submodule of Deluge, and the
  [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
  record, the list of what a package needs to run that kpkg works out from its files, does not
  read submodules. [python3-mako](#port-python3-mako) is a build-only port, so without the
  `runtime` word a prebuilt install would leave it out and `deluge-web` would stop at start. The
  GTK client does not import it.
