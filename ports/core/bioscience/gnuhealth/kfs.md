## About
[GNU Health]{.idx} is a hospital and clinic information system. It keeps records of patients,
appointments, laboratory, pharmacy, imaging, genetics and stock.

It is a set of modules for the Tryton application server, `trytond`. The server keeps its data in
[PostgreSQL](#port-postgresql) and serves the Tryton desktop client on TCP port 8000.

The port installs the server, the Tryton modules GNU Health builds on, and GNU Health's own
modules. They go in a prefix of their own, `/usr/lib/gnuhealth`. The port also installs the
service `85_gnuhealth`, which stays off until a database is configured
([Services](../../../../docs/kdos/02-user-guide/administration.md#services)).

## Flags
- `--prefix=$_home` — Install every Python distribution of the bundle under
  `/usr/lib/gnuhealth` instead of `/usr`. Scripts go in its `bin/` and modules in its own
  `site-packages`. Nothing outside the port finds them there, so the `launch` wrapper puts that
  prefix on `PYTHONPATH`, the list of directories Python searches for modules, for each command.

## Notes
- **The vendor bundle is the `pypackages` closure.** The vendor bundle is the second tarball of
  the port. It holds the Python packages the build installs, so that the build needs no network.
  - `pypackages` in the recipe names every distribution the server installs from the bundle.
    Several are pinned to a version: `trytond:7.0.57` and the `trytond-*` modules, `proteus`,
    `gnuhealth-control`, `vobject`.
  - `ports/fetch` downloads that list without resolving dependencies. It adds only the build
    backends the source distributions declare (setuptools, setuptools_scm, flit_core, hatchling,
    hatch-tryton, poetry_core and their own requirements). This build never installs those:
    `--no-build-isolation` builds every distribution with the backends that are ports in
    `depends`.
  - `pyrequirements = no` and `pyruntime = no` change nothing here, because the source tree has no
    top-level `requirements.txt` or project file for them to act on.
  - Everything else GNU Health imports at run time (psycopg2, lxml, dateutil, pytz, Pillow,
    qrcode, matplotlib and the rest) is a port in `depends`.
  - The `pip3 install` line must name the same set as `pypackages`. A name missing there is in the
    bundle and never installed.
  - `vobject` is pinned to 0.9.8. Version 0.9.9 reads its version with
    `attr: vobject.VERSION`, which imports the package and through it six and dateutil. The
    isolated build that `pip download` runs to read metadata has neither.
- **Three modules are left out.** The loop over `tryton/health*` installs every GNU Health module
  in the source except `health_federation`, `health_genetics_uniprot` and `health_orthanc`.
  - `health_orthanc` talks to an Orthanc PACS, a server that stores medical images, through
    `pyorthanc`, which is neither a port nor in the bundle.
  - `health_federation` talks to Thalamus, the GNU Health Federation message server, through
    `requests`, which `depends` does not name.
  - `health_genetics_uniprot` is data only: 39 MB of UniProtKB protein-disease, gene-variant and
    variant-phenotype records as XML, loaded into the database when the module is activated. It
    sits on top of `health_genetics`, which is installed and works without it.
- **Translations are deleted by hand.** Tryton modules carry their translations as `.po` files
  under `trytond/modules/*/locale/`. The tree-wide language prune does not match those files (it
  removes `.mo`, `.gmo` and `.qm` catalogs), so `build.sh` deletes them itself. See
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- **The commands are one wrapper.** `trytond`, `trytond-admin`, `trytond-cron`,
  `trytond-worker`, `trytond-console`, `trytond-stat` and `ghcontrol` in `/usr/bin` are symbolic
  links to `/usr/lib/gnuhealth/libexec/launch`. That script does four things:
  - it computes the prefix's `purelib` and `platlib` directories with `sysconfig`;
  - it adds them to `PYTHONPATH`;
  - it sets `TRYTOND_CONFIG` to `/etc/gnuhealth/trytond.conf` unless it is already set;
  - it runs the real script of the same name.

  The `test -x` before each link stops the build if pip did not install that script.
- **The service waits for configuration.** `85_gnuhealth` skips itself while the `gnuhealth`
  account is missing or `trytond.conf` has no `uri` line. Otherwise it runs `trytond` under the
  supervisor as `gnuhealth` through `setpriv`, a tool that runs a program with a different user and
  group. The shipped `trytond.conf` lists the commands that create the database role and the
  database and initialise it; its `uri` is commented out. The database URI names no user, because
  PostgreSQL's peer authentication over the local socket maps the `gnuhealth` account to the role
  of the same name.
- **The postinstall writes into the target root.** `postinstall.sh` is a hook that runs each
  time the package is installed. It creates the `gnuhealth` group and system account under
  `PKG_ROOT`, the root directory the package is being installed into. It then reads the ids back
  out of that root's `/etc/passwd` to `chown` `/var/lib/gnuhealth` and its `attach/` store, and
  sets both to `0750`, because `kpkgadd` creates every directory `0755`. See
  [postinstall.sh](../../../../docs/kdos/05-developer/writing-ports.md#postinstallsh).
