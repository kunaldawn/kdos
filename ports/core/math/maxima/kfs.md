## About

Maxima is a computer algebra system: it works with formulas, not only with numbers. It is a
descendant of MIT's Macsyma, written in Common Lisp, and here it is compiled by and runs on
[ecl](#port-ecl). [wxmaxima](#port-wxmaxima) is its window and [cantor](#port-cantor) can use it as
a backend.

## Flags

- `--enable-ecl` — with `--with-default-lisp=ecl`: builds for ECL and no other Lisp, whatever else
  is installed.
- `--infodir=/usr/share/maxima/$version/info` — keeps the manual and its index with the rest of
  Maxima's data. Maxima reads both at run time, for `? integrate`, `describe()` and
  [wxmaxima](#port-wxmaxima)'s help. `/usr/share/info` belongs to the documentation
  [facet](../../../../docs/kdos/03-architecture/packaging.md#facets), which an installed system
  leaves out, and without the index every start prints an error and the help finds nothing. The
  manual is therefore not in the `info` program's own list.

## Notes

`ecl-split-ldflags.patch` changes how Maxima hands `LDFLAGS` to ECL. ECL passes each element of
its linker flag list to the linker as one argument, and Maxima adds the whole variable as one
element. With more than one flag in it, as in this tree, the linker is given a single argument
with spaces in it and the link stops.

**The share packages are compiled here.** Maxima's add-on packages written in Lisp, `draw`, `lapack`
and `linearalgebra` among them, are compiled by gcc when a user first loads one, into
`~/.maxima`. KDOS installs no C headers by default, so that would fail, and nearly every plot loads
`draw`. `build.sh` loads each such package once in the build tree and installs what that compiled,
and `packaged-share-binaries.patch` makes Maxima use it. The same patch makes `compile(f)` produce
bytecode on a machine without the headers. With the [`build-tools`
group](../../../../docs/kdos/03-architecture/packaging.md#groups) installed it is compiled through C and
runs faster.

Two programs are started by name at run time, so they are in `runtime` and not in `depends`:
[gnuplot](#port-gnuplot), which draws the plots, and `wish` from [tk](#port-tk), which runs
Xmaxima, the small Tk window the package installs beside the terminal program. Tk speaks X11 only,
so Xmaxima opens through Xwayland. `build.sh` removes its menu entry and AppStream file: a search
for "maxima" would put it above [wxmaxima](#port-wxmaxima), the window meant for a person.
`xmaxima` in a terminal starts it.
