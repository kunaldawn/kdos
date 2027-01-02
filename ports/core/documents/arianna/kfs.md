## About
Arianna is KDE's EPUB reader, with a library of the books that [baloo](#port-baloo) has indexed. It
draws the pages with foliate-js in a Qt WebEngine view. [calibre](#port-calibre)'s viewer is the default
for EPUB.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — upstream links it and does not require it, so
  a missing one fails at the link. `KF6Baloo` is the same.

## Notes
The view needs port 45961 on `127.0.0.1`. While another program holds it, no book opens.

[kitemmodels](#port-kitemmodels) is a run-time dependency that configure does not look for.
