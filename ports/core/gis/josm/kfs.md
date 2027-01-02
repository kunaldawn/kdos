## About

JOSM is the OpenStreetMap editor, a Java program on [openjdk](#port-openjdk). Upstream's build
fetches its libraries over the network, so `build.sh` compiles JOSM and
[every library's source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)
with `javac` into one jar.

## Flags

- `-implicit:class` — Compiles only the library classes that JOSM refers to, out of the whole source
  tree.
- `-proc:none` — Runs no annotation processor.
- `--release 21` — The Java level; upstream's is 11.
- `--add-exports` — In the launcher: opens the JDK packages JOSM uses inside. The jar's manifest
  names the same ones for `java -jar`.
- `--offline` — In the launcher: fetches no start page, version check, plugin list or help. Map data
  still downloads. `render`, `validate` and `project` do not accept it.

## Notes

The order matters. Compile JavaCC, generate both grammars, then run the main `javac`. An empty
`custom-epsg` must exist before `BuildProjectionDefinitions` runs, or it makes one, stops and writes
no list.

Parsson and commons-jcs3 are named on the `javac` line, because JOSM loads them by name and nothing
refers to their classes.

Delete every `module-info.java`: one of them turns the whole compilation into its module.

Take jsvg from its GitHub archive. Its published sources lack the annotations module.

kpkg cannot prune inside a jar, so `build.sh` deletes the translations first.

The window's class is the main class with dashes for dots, and `StartupWMClass` must match it.
