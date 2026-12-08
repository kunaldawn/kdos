## About

Qucs-S is a circuit simulator with a schematic editor in front of it. You draw a circuit, choose
an analysis, and plot the result.

The simulation itself is done by another program, one of these:

- [ngspice](#port-ngspice), which it looks for on `PATH` at run time;
- `qucsator_rf`, the RF (radio-frequency) simulator built from the same archive.

The package also carries the filter, active-filter, attenuator, transmission-line, power-combiner
and RxCalc calculators. With them comes `qucs-sspar-viewer`, a viewer for S-parameters, the
measurements that describe how a radio-frequency circuit reflects and passes a signal.

## Flags

- `-DWITH_ADMS=OFF` — Build `qucsator_rf` without the Verilog-A device models. Verilog-A is a
  language for describing analogue components, and these models are compiled through a tool
  called `admsXml`. ADMS is not a port, and with the option on configure stops on
  `admsXml required in PATH`. Unset, it is off.
- `-DUPDATE_TRANSLATIONS=OFF` — Compile the shipped `.ts` catalogues (Qt's translation files) as
  they are, rather than regenerate them from the sources. It is upstream's default.

## Patches

- `gperfapphash-no-dos2unix.patch` — In `qucsator_rf/src/CMakeLists.txt`, drops the `dos2unix` run on the generated `gperfapphash.gph`. `dos2unix` is a tool that converts Windows line endings to Unix ones. `gperfappgen` writes the file with `\n` line endings already, so the conversion has nothing to do, and no port provides `dos2unix`. Without the patch the custom command fails and stops the build.

## Notes

The source is upstream's release archive, not a git archive of the tag. The difference matters
because the release archive carries the `qucsator_rf`, `rxcalc` and `qucs-s-spar-viewer`
submodules, which are separate repositories the project pulls in. Without them configure prints
"submodule not found" and builds on with the RF simulator and both tools left out. The `test -x`
lines at the end of `build.sh` guard against that: they fail the build when `qucsator_rf` or the
viewer is missing.

The compiled catalogues land in `/usr/share/qucs-s/lang`, which `build.sh` removes. The interface
then falls back to its English source strings. The prune that keeps every package English-only is
described in
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

Upstream does not install a menu entry for the S-parameter viewer, so `build.sh` writes one. Qt
takes the Wayland app_id, the name a window uses to tell the desktop which application it belongs
to, from the executable's name. The entry therefore gives `StartupWMClass=qucs-sspar-viewer`.

The S-parameter viewer sets the Fusion style and loads its own light style sheet at start-up,
whatever the Plasma colour scheme, so it opens light on a dark desktop. Its theme menu switches it
to its dark sheet, and it remembers that choice. The main Qucs-S window follows its own saved
style.
