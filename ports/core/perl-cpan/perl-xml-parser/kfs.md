## About

XML::Parser is Perl's interface to [expat](#port-expat). [intltool](#port-intltool) needs it, so it
and its modules are built in `30_foundation`.

## Notes

- When `Makefile.PL` does not find expat, it exits 0 and writes no `Makefile`. The build then stops
  at `make`. Read the output of `perl Makefile.PL`.
- Keep the line that deletes `perllocal.pod`; see [perl](#port-perl).
- It finds its `.enc` encoding maps with [File::ShareDir](#port-perl-file-sharedir), at run time.
