## About

CHIRP programs amateur radios. It reads, edits and writes the memory channels of handheld and
mobile radios from hundreds of models, over a programming cable. This port installs two
commands: the wxPython program `chirp`, which has a graphical interface, and the command-line
`chirpc`. Both are built from a dated snapshot of upstream's tree.

## Flags

- `--no-build-isolation` — Build each source distribution with the setuptools from the
  [python3-setuptools](#port-python3-setuptools) port. Without this flag pip creates an isolated
  environment and downloads a build backend into it, and the build has no network to download
  from.

## Patches

- `no-reporting.patch` — Set `DISABLED = True` in `chirp/wxui/report.py`. That module posts every radio model CHIRP opens, with a per-install UUID, to chirpmyradio.com, and asks the same server for a newer release. Disabled, it does neither. The repeater-directory queries stay, because they are menu actions that you start yourself.
- `version.patch` — Write the snapshot's date into `CHIRP_VERSION` in `chirp/__init__.py` (as `next-<date>`) and into `setup.py`. Without the patch these say `py3dev` and `0`.

## Notes

CHIRP needs two Python distributions that no port provides, `yattag` and `suds-community`. The
port carries them as source distributions in a vendor bundle, an archive of dependencies fetched
ahead of the build. The recipe names the two in its `pypackages` key. `pypackages` is the
closure itself, the complete list of what to bundle, so `ports/fetch` downloads exactly those
two without resolving their dependencies. The other libraries CHIRP uses, pyserial, requests,
lark and wxPython, come from their `python3-*` ports in `depends`.

The `pip3 install` line names both bundled distributions and the program itself. It installs
them `--no-deps` from `vendor/` with no index (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).

`version.patch` carries the version, and the two `grep` lines after the patches check that it
names `$version`. When you bump the version, rewrite the patch as well, or the build stops at
those lines.

By default on Linux CHIRP sets `GDK_BACKEND=x11` before it imports wx, so it runs under
Xwayland, the X server that KWin starts for programs with no Wayland path. GTK's X11 class is
the program name capitalised, `Chirp`, and that is the desktop entry's `StartupWMClass`, the key
the desktop uses to match a window to its entry.

On its first run CHIRP offers to write `~/.local/share/applications/chirp.desktop`. That file
would shadow the packaged entry with one that runs `~/.local/bin/chirp` or, where that does not
exist, `python3 -mchirp.wxui`. The entry's `--no-install-desktop-app` stops the offer.
