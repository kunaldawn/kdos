## About

[FontForge]{.idx} is a font editor. [ttf-dejavu](#port-ttf-dejavu), [terminus-ttf](#port-terminus-ttf)
and [font-liberation](#port-font-liberation) build their fonts with its scripts.

## Flags

- `-DENABLE_GUI=ON` — the editor window; it runs under Xwayland, because FontForge allows GDK only X11.
- `-DENABLE_PYTHON_EXTENSION=ON` — the `fontforge` module, which those ports import.
- `-DENABLE_LIBGIF=ON`, `-DENABLE_LIBSPIRO=ON`, `-DENABLE_WOFF2=ON` — like the other libraries, named because `AUTO` drops a missing one without a word.
- `-DENABLE_DOCS=OFF` — the HTML manual needs Sphinx.

## Patches

The numbered patches are upstream's security fixes from after 20251009. A later release has them, so a
bump deletes them.

## Notes

- CVE-2025-15276, CVE-2025-15277 and CVE-2025-15278 are open upstream and in this build. Each needs
  you to open a crafted file.
- `build.sh` writes its own desktop entry. Upstream's claims TrueType and OpenType files, which
  belong to [font-manager](#port-font-manager)'s viewer.
