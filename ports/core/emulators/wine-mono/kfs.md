## About
[wine-mono]{.idx} is Wine's own build of Mono, the .NET Framework runtime. [Wine](#port-wine)
installs it into a prefix, the directory in which it keeps one Windows installation, for Windows
programs written for .NET. The port unpacks upstream's prebuilt `x86` release under
`/usr/share/wine/mono/wine-mono-<version>`, where Wine looks for it when it sets up a prefix.

## Notes
Wine asks for one exact wine-mono version, the `MONO_VERSION` in its
`dlls/appwiz.cpl/addons.c` (10.4.1 for Wine 11.0), and finds no other release in that directory.

The recipe's `series` key holds this port at that version, so a wine-mono release is never
offered on its own. A Wine bump reads the new `MONO_VERSION` and moves this port's `version` and
`series` with it. See
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
