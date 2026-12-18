## About
GNU Automake writes the makefile templates of a project that builds with a `configure` script. The
project describes what to build in short `Makefile.am` files. Automake turns them into the
`Makefile.in` templates, and the project's `configure` fills those in to produce the final
makefiles. The port also installs `aclocal`, which collects the macros `configure.ac` uses into one
file, `aclocal.m4`.

Like [autoconf](#port-autoconf), it matters to a recipe that regenerates its build system with
`autoreconf`, which runs `aclocal` and `automake` from this port. It is in the opening run of
`30_foundation`, ahead of every shelf, because such a recipe calls it without naming automake in
`depends`. The opening run is the list of ports the phase installs before anything else; see
[The pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run).

## Notes
`build.sh` deletes automake's own copy of `texinfo.tex`, `/usr/share/automake-<version>/texinfo.tex`,
after the install, and no other package installs one there.

`automake --add-missing`, which `autoreconf -i` runs, copies that file into a project when both of
these are true:

- the project's `Makefile.am` lists `info_TEXINFOS`;
- its source carries no `texinfo.tex` of its own, in the top directory or in the directory
  `AC_CONFIG_AUX_DIR` names.

Without the copy, automake stops such a project with an error that the required file `texinfo.tex`
is not found. The project avoids the error if it sets automake's `no-texinfo.tex` option or names
its own copy in `TEXINFO_TEX`.
