## About
GNU Autoconf writes `configure` scripts. Many projects ship a shell script called `configure` that
probes the system before a build. Autoconf generates that portable script from the description the
project keeps in `configure.ac`.

A release tarball usually ships its generated `configure`, and building it needs nothing from
this port. Autoconf matters to the recipes that regenerate theirs, for one of two reasons:

- the source is a tag archive with no generated script in it, as [eudev](#port-eudev)'s and
  [libcap-ng](#port-libcap-ng)'s are;
- a patch touches `configure.ac`.

Those recipes run `autoreconf`, which this port installs, either directly (eudev) or through the
project's own `autogen.sh` (libcap-ng).

The port is in the opening run of `30_foundation`, ahead of every
[shelf](../../../../docs/kfs/17-appendices/glossary.md#shelf), because a recipe calls it without
naming autoconf in `depends`. The opening run is the list of ports the phase installs before
anything else; see
[The pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run).

autoconf is written in Perl and expands its macros with GNU m4, a macro processor. That is why the
recipe depends on [perl](#port-perl) and [m4](#port-m4).
