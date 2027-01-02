## About

[GNU Health]{.idx} is a hospital information system: a set of modules for the Tryton server, which
keeps its data in [PostgreSQL](#port-postgresql). Everything is in `/usr/lib/gnuhealth`. The service
`85_gnuhealth` skips itself until `trytond.conf` names a database.

## Flags

- `--prefix=$_home` — Keep the Python packages out of `/usr`. The `launch` wrapper puts them on
  `PYTHONPATH`.

## Notes

- **The `pip3 install` line must name what `pypackages` names.** A name missing from it is in the
  bundle and never installed. Everything else that GNU Health imports must be in `depends`.
- **`vobject` stays at 0.9.8.** 0.9.9 imports itself to read its version, which fails while the
  bundle is fetched.
- **Three modules are left out.** `health_orthanc` and `health_federation` need `pyorthanc` and
  `requests`, which are not dependencies. `health_genetics_uniprot` is 39 MB of data.
- **Translations.** `build.sh` deletes Tryton's `.po` files, because kpkg removes only compiled
  catalogues.
- **Modes.** `postinstall.sh` makes the account and sets `/var/lib/gnuhealth` to `0750`; `kpkgadd`
  creates every directory `0755`.
- **The database address names no user.** PostgreSQL maps the `gnuhealth` account to the role of
  that name.
