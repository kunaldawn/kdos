## About
TinyXML is the first version of this small C++ library for XML. [tinyxml2](#port-tinyxml2) has another
API. [kodi](#port-kodi) and [opencpn](#port-opencpn) link it. Upstream has no rule to build a library,
so `build.sh` compiles the four files and writes `tinyxml.pc`.

## Flags
- `-DTIXML_USE_STL` — uses `std::string`. It changes the layout of the classes, so the library and every
  program must agree.

## Patches
- `define-stl.patch` — sets the same macro in the installed header, so programs agree by default.
- `entity.patch` — writes every `&` as `&amp;`, so that text which looks like a character reference survives a save.
- `CVE-2021-42260.patch` — stops an endless loop on a truncated UTF-8 sequence.

## Notes
Repology also lists CVE-2024-50614 and CVE-2024-50615. They are in tinyxml2, not here.
