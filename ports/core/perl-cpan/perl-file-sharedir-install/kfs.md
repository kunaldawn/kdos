## About

File::ShareDir::Install installs a Perl module's data files. The `Makefile.PL` of
[perl-xml-parser](#port-perl-xml-parser) loads it, so that port does not configure without it.

## Notes

Keep the line that deletes `perllocal.pod`; see [perl](#port-perl).
