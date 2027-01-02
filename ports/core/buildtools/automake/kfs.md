## About
GNU Automake writes `Makefile.in` templates from `Makefile.am`, and its `aclocal` collects the
macros that `configure.ac` uses. A recipe that runs `autoreconf` needs it. It is in
[the pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run) of `30_foundation`, so
recipes do not name it.

## Notes
`build.sh` deletes automake's `texinfo.tex`, and no other package has one. `autoreconf -i` then
stops with "required file `texinfo.tex` not found" on a project that lists `info_TEXINFOS` and ships
no copy. Make an empty one first, as [kbuild](#port-kbuild) does.
