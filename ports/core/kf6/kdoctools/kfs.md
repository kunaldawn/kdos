## About

KDocTools turns the handbooks of KDE programs into HTML and manual pages. The handbooks are
written in DocBook, an XML format for documentation. The port has three parts:

- `meinproc6`, a command that transforms a handbook with the KDE stylesheets over
  [libxslt](#port-libxslt).
- `checkXML6`, a command that validates a handbook against the DocBook DTD, the file that says
  which elements a DocBook document may contain.
- The CMake macros `kdoctools_create_handbook()` and `kdoctools_create_manpage()` that a KDE
  project calls.

Because of those macros, a KDE application that installs a handbook needs this port at build time.
A recipe can make it a requirement with `-DCMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON`, so that a
missing one stops the configure.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file, the form gettext loads. The strings in the source are English, and the
  package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch does not reach
  `kdoctools_install()`, which still builds the translated manual pages of `checkXML6`,
  `meinproc6`, `kf6options` and `qt6options`; the same rule removes them from the package.

## Notes

The configure needs several things to be installed before this port builds:

- The DocBook 4.5 DTD of [docbook-xml](#port-docbook-xml) and the stylesheets of
  [docbook-xsl](#port-docbook-xsl). The configure looks them up in their installed directories and
  writes their paths into the files it installs: the KDE DocBook DTD, `kdedbx45.dtd`, and the
  stylesheets that import DocBook XSL's.
- `xmllint` from [libxml2](#port-libxml2). The configure stops without it.
- [perl](#port-perl) and [perl-uri](#port-perl-uri). The configure URI-encodes the DTD directory
  by running `perl -MURI::Escape`, so both are in `depends`.

The same DTD and stylesheets are read at run time, not only at configure. `meinproc6` and the KIO
help worker behind `help:/` (what F1 and KDE Help Center open) load two things:

- `kdedbx45.dtd`, which reads the docbook-xml DTD;
- the KDE stylesheets, which `xsl:import` docbook-xsl's
  `/usr/share/xml/docbook/xsl-stylesheets-1.79.2/html/chunk.xsl` and the rest.

Without docbook-xml and docbook-xsl every DocBook handbook fails with "could not be parsed".

No file of the package links or names the two ports in a way `kpkg needs` measures, so the recipe
names both in `runtime =`. That key records them as `need` lines and makes
`imageset.py --verify` fail an image that keeps this port without them. Neither is in
`ports/buildonly`, so the base closure and a prebuilt `kdos update install` follow this port's
`depends =` into both.
