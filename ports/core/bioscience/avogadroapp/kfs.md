## About

Avogadro 2 draws and edits molecules and crystals in 3D. Its tools, file formats and renderer are the
[avogadrolibs](#port-avogadrolibs) port; bump the two together.

## Flags

- `-DAVOGADRO_RELEASE_BUILD=ON` — Without it the version carries the build date.
- `-DUSE_PLOTTER=OFF` — Must match avogadrolibs.

## Notes

The build clones upstream's translations unless `avogadro-i18n` stands beside the source, so
`build.sh` makes that directory empty: packages carry English only.

[openbabel](#port-openbabel)'s `obabel` and `obmm` read most file formats and run its force fields.
The input generators are installed at the first start with pip, from
[python3-pip](#port-python3-pip).
