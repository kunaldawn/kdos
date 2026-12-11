## About

File::ShareDir is a Perl module that finds the data files a Perl distribution installed beside its
code. It is the run-time half of the shared-files convention for Perl. Given a distribution or a
module name, it returns the directory that distribution's data files were installed in, under
`auto/share` in Perl's module tree.

It relies on two other ports. It uses [Class::Inspector](#port-perl-class-inspector) to find an
installed module's file. It is built with
[File::ShareDir::Install](#port-perl-file-sharedir-install), which installs its own sample files.

In the tree it is there for [perl-xml-parser](#port-perl-xml-parser): XML::Parser's Expat module
calls `File::ShareDir::dist_dir('XML-Parser')` to find its `.enc` encoding maps.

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
