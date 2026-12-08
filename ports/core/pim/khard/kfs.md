## About
khard is an address book you use in the terminal. It keeps its contacts in a vdir of `.vcf`
files, one contact to a file. It lists, searches, adds and edits contacts, and answers address
queries for mail clients. [vdirsyncer](#port-vdirsyncer) keeps the vdir equal to a CardDAV
address book, which is an address book kept on a server.

## Flags
- `vobject` — The one Python module khard needs when it runs that travels in its
  [Python vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
  It is pinned in `pypackages` and installed into the package beside khard. The rest of what
  khard imports is `python3-*` ports in `depends`.
- `-D` — Overrides `extensions` in khard's `conf.py` for the manual page build by Sphinx, the
  documentation tool. The override leaves out `autoapi.extension` (sphinx-autoapi), which has no
  port. `sphinxarg.ext` stays, because the [python3-sphinx](#port-python3-sphinx) port bundles
  sphinx-argparse.

## Notes
The manual pages are built against the `site-packages` in `$PKG`, the directory the package is
assembled in (`PYTHONPATH=$_site`). khard and `vobject` are installed there, and the build needs
them because autodoc and sphinx-argparse import them.

The build writes `khard.1`, `khard-subcommands.1` and `khard.conf.5`, installed by glob into
sections 1 and 5.
