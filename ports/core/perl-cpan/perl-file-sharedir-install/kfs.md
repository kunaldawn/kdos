## About

File::ShareDir::Install is a Perl module that installs the data files a Perl distribution ships
beside its code. It is the build-time half of File::ShareDir. A distribution's `Makefile.PL` calls
it to declare a directory of data files, such as XML::Parser's encoding maps. The module then adds
the rules that install those files under `auto/share/dist/<distribution>` in Perl's module tree,
where [File::ShareDir](#port-perl-file-sharedir) finds them at run time. It is pure Perl and
installs no program.

Two ports in the tree name it in `depends`:

- [perl-xml-parser](#port-perl-xml-parser)'s `Makefile.PL` loads it with a plain `use`, so
  XML::Parser cannot even be configured without it.
- [perl-file-sharedir](#port-perl-file-sharedir) loads it through `inc::latest` to install its
  sample files. `inc::latest` takes the newer of this installed copy and the one bundled in
  File::ShareDir's own `inc/` directory.

## Flags

- `INSTALLDIRS=vendor` — tells MakeMaker, the Perl tool that turns `Makefile.PL` into a `Makefile`,
  to install into Perl's vendor directories. Its default is the site directories. The
  [perl](#port-perl) port sets the vendor directories to `/usr/share/perl5/vendor_perl` for
  pure-Perl modules and `/usr/lib/perl5/vendor_perl` for compiled ones. The site directories are
  left to modules a machine's owner installs by hand, and no package writes there.

## Notes

`make install` writes two records of its own, and `build.sh` deletes both from `$PKG`, the staging
tree the package is assembled in:

- a `.packlist`, which lists the files the distribution installed. kpkg's database already records
  what the package installed.
- `perllocal.pod`, a file in Perl's `archlib`, its directory for compiled core modules. Every
  MakeMaker install appends an entry to that file. Every `perl-*` package would carry that one
  path, and kpkg refuses a path once a second package claims it.

The last `find` then removes the directories those deletions leave empty.
