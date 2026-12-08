## About

Class::Inspector is a Perl module that answers questions about a Perl class while a program runs:
whether the class is loaded, where its file is, and which methods and subroutines it defines. It is
pure Perl, with no compiled part.

It is in the tree for one reason: [perl-file-sharedir](#port-perl-file-sharedir) requires it.
File::ShareDir looks up the shared files of an installed module, and it uses Class::Inspector to
find that module's file. [perl-xml-parser](#port-perl-xml-parser) in turn finds its encoding maps
with File::ShareDir. That chain is why all three are built in `30_foundation`, with the
[intltool](#port-intltool) that needs XML::Parser.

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
