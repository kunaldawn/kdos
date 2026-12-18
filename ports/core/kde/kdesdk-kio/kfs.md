## About

kdesdk-kio lets you read Perl's documentation in any KDE program that opens files through
[KIO](../../../../docs/kdos/06-reference/glossary.md#kio), KDE's file access library. It is the
`perldoc:/` KIO worker, the separate process KIO runs to reach that kind of address. Opening
`perldoc:/perlfunc`, `perldoc:/functions/open` or `perldoc:/Net::HTTP` in a KIO program shows that
Perl documentation as HTML. A Perl script that the worker runs does the rendering.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Perl=ON` — Makes [perl](#port-perl) a requirement, so the
  configure stops when it is missing. Upstream looks for it as optional and builds the worker only when it
  is found, so without perl in the build root the package would hold no worker at all.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package tool, keeps only English in a package, so it would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

The worker builds and installs, but on KDOS every `perldoc:/` page shows an error. The reason is
a Perl module that is missing at run time:

- The worker runs `/usr/share/kio_perldoc/pod2html.pl`. That script reads each page through
  `perldoc -u -T` and formats it with `Pod::Parser`.
- [perl](#port-perl) 5.44 does not ship `Pod::Parser`, and no port installs it. The script
  therefore stops at its `use base qw{ Pod::Parser }` line.

The build does not check for the module. A port of it, added to `depends`, is what makes the
worker usable.
