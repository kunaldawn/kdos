## About
[wine-mono]{.idx} is the .NET runtime that [Wine](#port-wine) installs for Windows programs written
for .NET. It is upstream's prebuilt release, under `/usr/share/wine/mono`.

## Notes
Wine looks for one exact version, the `MONO_VERSION` in its `dlls/appwiz.cpl/addons.c`, and finds no
other. The `series` key holds this port there. Move `version` and `series` with a Wine bump; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
