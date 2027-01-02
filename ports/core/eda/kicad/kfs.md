## About

KiCad is the electronics design suite: schematics, board layout, a Gerber viewer,
[ngspice](#port-ngspice) simulation and `kicad-cli`. Its libraries are
[kicad-symbols](#port-kicad-symbols), [kicad-footprints](#port-kicad-footprints) and
[kicad-templates](#port-kicad-templates).

## Flags

- `-DKICAD_UPDATE_CHECK=OFF` — No check for a new release.
- `-DKICAD_BUILD_QA_TESTS=OFF`, `-DKICAD_SPICE_QA=OFF` — No test suites, which are on by default.

## Notes

- **Build `common/pcb_lexer.h` first.** It is generated, and nothing orders it before the files that
  include it, so a parallel build can fail.
- `startwizard-no-update-check.patch` is needed beside the switch, because the start wizard does not
  read it.
- `app-id.patch` is for [wxwidgets](#port-wxwidgets) before 3.3.1, where KiCad sets no app id and
  every window has the generic icon. Delete it when wxWidgets is newer.
- `devseries = preview-minor` keeps the version check off upstream's `x.99` development snapshots.
