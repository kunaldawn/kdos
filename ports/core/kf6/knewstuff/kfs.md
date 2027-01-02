## About

KNewStuff lets a KDE program download and install themes, templates and other add-ons, mostly from
the KDE Store, through [attica](#port-attica). `knewstuff-dialog6` opens its dialog.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Syndication=ON` — Requires [syndication](#port-syndication).
  Without it the provider for OPDS e-book catalogues drops out in silence.

## Notes

The dialog needs [kirigami](#port-kirigami) at run time only.
