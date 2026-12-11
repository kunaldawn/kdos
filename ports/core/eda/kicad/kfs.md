## About

KiCad is the full electronics design suite, for taking a circuit from a drawing to a board that
can be manufactured. It contains:

- schematic capture (Eeschema), where you draw the circuit diagram;
- board layout (Pcbnew);
- the Gerber viewer;
- the footprint and symbol editors;
- a SPICE simulator front end driving [ngspice](#port-ngspice);
- `kicad-cli`, for plotting and exporting from scripts.

It is built on [wxwidgets](#port-wxwidgets) with GTK 3. The symbol, footprint and template
libraries are ports of their own, [kicad-symbols](#port-kicad-symbols),
[kicad-footprints](#port-kicad-footprints) and [kicad-templates](#port-kicad-templates).

## Flags

- `-DKICAD_UPDATE_CHECK=OFF` — Compile out the check for a new release, which is on by default.
  Preferences then hides its checkbox. The first-run start wizard's Updates & Privacy page does
  not consult the setting, so `startwizard-no-update-check.patch` hides the box there too and
  words the page for package updates only. The patch is to be offered upstream.
- `-DKICAD_USE_SENTRY=OFF` — No Sentry crash and metrics reporting. It is upstream's default, and
  turning it on needs a Sentry DSN set at configure time.
- `-DKICAD_BUILD_I18N=OFF` — Build no translations. It is upstream's default.
- `-DKICAD_BUILD_QA_TESTS=OFF` — Leave out the unit test suites, which upstream builds by
  default.
- `-DKICAD_SPICE_QA=OFF` — Leave out the simulator's own test suite, also on by default.
- `-DKICAD_SCRIPTING_WXPYTHON=ON` — Build the wxPython support of the Python scripting, through
  the [python3-wxpython](#port-python3-wxpython) port. It serves Python plugins that build wx
  interfaces, and the `py.shell` console. It is upstream's default.
- `-DKICAD_WAYLAND=ON` — Compile KiCad's Wayland code in `libs/kiplatform`. Under a Wayland
  compositor that code lets the program move the pointer (warping) through the
  pointer-constraints protocol. On by default on Linux.
- `-DKICAD_IPC_API=ON` — Build the IPC interface through which external programs drive a running
  KiCad. It is upstream's default, and configure then requires [nng](#port-nng).
- `-DKICAD_SIGNAL_INTEGRITY=ON` — Build the signal integrity tools. It is upstream's default.
- `-DKICAD_IDF_TOOLS=ON` — Build `idfcyl`, `idfrect`, `dxf2idf` and `idf2vrml`, the helpers for IDF
  board exchange files. It is upstream's default.
- `-DKICAD_INSTALL_DEMOS=ON` — Install the demo projects and examples. It is upstream's default.
- `-DKICAD_BUILD_FLATPAK=OFF` — Install the desktop entries, icons and MIME data under their
  ordinary names, not flatpak's. It is upstream's default.

## Notes

`build.sh` builds the target `common/pcb_lexer.h` on its own before the full build. That header
is generated during the build, and nothing orders it before the first file that uses it. A
parallel build can therefore compile a file that includes the header before it exists.

Each program's Wayland app id is the name of its desktop entry: `org.kicad.kicad`,
`org.kicad.eeschema`, `org.kicad.pcbnew`, `org.kicad.gerbview`, `org.kicad.pcbcalculator` and
`org.kicad.bitmap2component`. The app id is the name by which the desktop identifies a window, and
it is the only name KWin looks a window's icon up by. KiCad sets it through wxWidgets only from
wxWidgets 3.3.1, and [wxwidgets](#port-wxwidgets) is 3.2, so `app-id.patch` sets GTK's program
name to the same id there. Without the patch every window takes its executable's name and shows
the generic icon. An editor opened from the project manager runs in the manager's process and
takes `org.kicad.kicad`. The patch is to be offered upstream.

The recipe's `devseries = preview-minor` keeps the version check on KiCad's stable releases.
Upstream numbers its development line `x.99` ahead of the next major, so `10.99.0` is a
development snapshot, never a candidate (see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering)).

The plugin and content manager reads an online repository, so on a machine with no network it
lists nothing.
