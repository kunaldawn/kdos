## About

KHelpCenter opens the handbooks behind every KDE application's Help menu, beside manual and info
pages, and searches them.

## Notes

`man:/` and `info:/` pages come from [kio-extras](#port-kio-extras), which the build does not check
for. Keep it in `depends`.

Searching the manual pages finds nothing. The search script passes man-db's options to `whatis` and
`apropos`, and this tree's are [mandoc](#port-mandoc)'s, which refuse them. Handbook search works.
