## About

XML::Parser lets a Perl program read XML. It is Perl's binding to [expat](#port-expat), the
stream-oriented XML parser in C. It has two layers:

- `XML::Parser::Expat`, an XS module, which means part of it is C code compiled for Perl. It is
  compiled against `libexpat`.
- the higher-level `XML::Parser` and its parsing styles, on top.

Expat knows some text encodings itself. XML::Parser reads the others from encoding maps, which are
`.enc` files shipped in the release. They are installed as the distribution's shared files under
`auto/share/dist/XML-Parser`, where XML::Parser finds them with
[File::ShareDir](#port-perl-file-sharedir). Those maps are among the
[data files with no other source form](../../../../docs/kdos/01-philosophy/why-kdos.md#data-with-no-other-source-form)
the tree carries.

[intltool](#port-intltool), the tool that extracts translatable strings from source files, needs
XML::Parser. intltool is in `30_foundation`, so this module and the modules it needs are built
there too. Later on, these ports depend on it:

- [xmltoman](#port-xmltoman), [libpulse](#port-libpulse) and
  [perl-xml-simple](#port-perl-xml-simple);
- Xfce's [exo](#port-exo), [libxfce4ui](#port-libxfce4ui) and [xfconf](#port-xfconf);
- GTK applications such as [gnumeric](#port-gnumeric) and [brasero](#port-brasero).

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

`Makefile.PL` finds expat through `pkg-config` and then checks that `expat.h` and `libexpat` compile
and link. When they do not, it prints "Expat must be installed prior to building XML::Parser" and
exits successfully without writing a `Makefile`. The failure then shows up in the log one step
later, as `make` finding nothing to build. Read the `perl Makefile.PL` output first.

`Expat.so` carries no run path even though it links `libexpat`. A run path is a list of directories,
stored in a program or library, where the dynamic linker looks for the libraries it needs. There is
none here because the [perl](#port-perl) port's `liblist-default-dirs.patch` keeps `/usr/lib` out of
MakeMaker's `LD_RUN_PATH`.
