## About

KDocTools turns the DocBook handbooks of KDE programs into HTML and manual pages. Its CMake macros
are what every KDE application with a handbook builds with, and the `help:` pages read its
stylesheets.

## Notes

[docbook-xml](#port-docbook-xml) and [docbook-xsl](#port-docbook-xsl) are needed twice. The
configure writes their paths into the installed files, and every handbook is read through them at
run time. Without them a handbook "could not be parsed". Rebuild this port when the version of
either changes, because the paths carry it.

No file links them, so the recipe names both in `runtime =`. That makes `imageset.py --verify` fail
an image that lacks them.

The configure runs `perl -MURI::Escape`, so [perl](#port-perl) and [perl-uri](#port-perl-uri) stay
in `depends`. It also stops without `xmllint`.
