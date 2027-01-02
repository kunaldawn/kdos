## About

bCNC sends G-code to a CNC machine with GRBL firmware, and edits, probes and levels. It is a Tk
program, so it runs under [Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland).

## Notes

- **Two vendored modules.** Only bCNC uses svgelements and shxparser. They are named in
  `pypackages`, and on the first `pip3 install` line; the rest are ports.
- **Translations.** `build.sh` deletes the language directories. kpkg would remove the compiled
  catalogues and leave the sources.
- **The icon** is scaled to 128 pixels, because upstream's 204 is no size the icon theme knows.
