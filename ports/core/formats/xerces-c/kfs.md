## About
Xerces-C++ is Apache's validating XML parser for C++. [gdal](#port-gdal), [pdal](#port-pdal) and
[freecad](#port-freecad) build against it.

## Flags
- `-Dnetwork=OFF` — never fetches a DTD or schema that a document names by address.
- `-Dtranscoder=icu` — makes a missing [icu](#port-icu) an error; the default falls back to iconv.

## Patches
- `cxx17.patch` — sets C++17, which ICU's headers need; the file overrides `-DCMAKE_CXX_STANDARD`.
