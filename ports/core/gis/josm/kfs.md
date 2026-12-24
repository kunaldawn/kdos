## About

JOSM is the Java OpenStreetMap editor, a program for editing the map data of OpenStreetMap. It
downloads map data from the OpenStreetMap API, lets you edit it over aerial imagery and GPS
traces, validates the result and uploads it. It is a Swing program (Swing is Java's desktop
toolkit), and it runs on [openjdk](#port-openjdk).

Upstream builds JOSM with Apache Ant, a Java build tool, which fetches every library through Ivy
at build time. Ant and Ivy are not ports and the build has no network. `build.sh` therefore does
the same work with `javac`, `java` and `jar` alone:

1. It builds JavaCC, a parser generator, from its source.
2. It generates JOSM's two grammars with JavaCC.
3. It compiles JOSM together with the source of every library it uses.
4. It packs one jar.

Each library is its own `source =` line in the recipe. A library's source is a `-sources.jar`
from Maven Central (or from the JOSM repository, for JMapViewer) or a tag archive from GitHub,
and a helper variable in the recipe pins its version. No class compiled by upstream reaches the
package (see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).
The tag2link index is the one exception. It is taken as data from its webjar (see
[Data with no other source form](../../../../docs/kdos/01-philosophy/why-kdos.md#data-with-no-other-source-form)).

## Flags

- `-JDK_VERSION=1.11` — Tells JavaCC which Java level the generated MapCSS parser is written
  for. It is the value upstream's `build.xml` passes. `-DEBUG_PARSER=false`,
  `-DEBUG_TOKEN_MANAGER=false`, `-GRAMMAR_ENCODING=UTF-8` and `-UNICODE_INPUT=true` are the rest
  of upstream's JavaCC arguments for `MapCSSParser.jj`.
- `-proc:none` — Turns annotation processing off for the JavaCC and JOSM compiles, so javac
  looks for no processor on the class path or the source path.
- `-implicit:class` — Used with `-sourcepath "$_dep:src"`. javac then compiles a library class
  only when something it is compiling refers to it, and writes that class file too. The
  dependency sources are unpacked whole into one tree, and only the parts of each library that
  JOSM uses are built.
- `--release 21` — Compiles JOSM and its libraries against the Java 21 API and class-file level.
  Upstream's `build.xml` compiles at its own `java.lang.version`, release 11.
- `-Djava.awt.headless=true` — Runs `BuildProjectionDefinitions` with no display, as upstream's
  `epsg` target does. `BuildProjectionDefinitions` is upstream's generator for the `custom-epsg`
  projection list.
- `-XX:MaxRAMPercentage=75.0` — In the launcher: lets the Java heap, the memory the program's
  data lives in, grow to three quarters of the machine's memory. The JVM's default is a quarter.
  Upstream's launcher sets the same value, but only on a machine with more than 8 GB of memory.
  This launcher sets it on every machine.
- `-Djava.net.useSystemProxies=true` — In the launcher: takes the HTTP proxy from the system
  settings, as upstream's launcher does.
- `--add-modules` — In the launcher: makes `java.scripting` and `java.sql` resolvable for a jar
  run from the class path, as upstream's own launcher does.
- `--add-exports` — In the launcher: exports to JOSM the three JDK internal packages it uses
  (`sun.security.action` and two `com.sun.imageio` packages). Upstream's launcher passes the same
  three. The manifest's `Add-Exports` line names the same three for a plain `java -jar`. Its
  `Add-Opens` line is upstream's list of packages JOSM reflects into.
- `--offline` — In the launcher: starts the editor with `--offline=JOSM_WEBSITE`. That keeps
  JOSM from fetching its start page, version check, plugin list and help from
  josm.openstreetmap.de. The OpenStreetMap API, for downloading and uploading map data, stays
  available. The `render`, `validate` and `project` commands are passed through without the
  option, because each must be the first argument and none of them accepts the editor's options.

## Notes

The order of the steps inside `build.sh` matters:

- JavaCC must be compiled before either grammar is generated. Its source archive carries its own
  generated parsers, so it compiles with `javac` alone.
- `MapCSSParser.jj` and OpeningHoursParser's `OpeningHoursParser.jj` must be turned into Java
  before the main `javac`, which compiles the generated parsers with everything else.
- The empty `resources/data/projection/custom-epsg` must exist before
  `BuildProjectionDefinitions` runs. The generator loads the projection code from
  `build/classes`, and that code reads `custom-epsg` from the class path. With no file there,
  the generator creates an empty one and stops, asking to be run again, and the list is not
  written.

Two libraries are compiled explicitly and not found through `-implicit:class`, because nothing
in JOSM's source names their classes:

- parsson, the `jakarta.json` implementation. Upstream's `ivy.xml` lists it as runtime-only, and
  it is found through `ServiceLoader`.
- commons-jcs3, which builds its caches from class names given as strings in its configuration.

Parts of commons-jcs3 are deleted first: the JDBC disk cache (it needs commons-dbcp2), the HTTP
remote cache and the servlet utilities (the servlet API), and the Log4j 2 logger (Log4j). None
of those libraries is a port, and JOSM configures none of those parts.

Every `module-info.java` is deleted. Everything is compiled into one unnamed module, and a
module descriptor on the source path would turn the whole compilation into that module. The
libraries' Maven metadata, manifests and multi-release `META-INF/versions` trees are deleted
too, so that none of them is copied into the jar beside JOSM's own manifest.

jsvg and the Adobe XMP core come from GitHub tag archives and not from `-sources.jar` files.
jsvg's published sources lack its annotations module, which the release tree has.

Every translation except English is deleted from `resources/data` before the jar is packed. KDOS
ships English only (see
[the size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
The package's own pruning removes files in the package, and cannot remove entries inside a jar.

The jar is reproducible, which means that building it twice gives the same file. Its file list
is sorted, `resources/REVISION` and the manifest's `Main-Date` come from `SOURCE_DATE_EPOCH`,
and `jar --date` stamps every entry with the same time. The list has one quoted name per line,
because some resource names contain spaces.

Swing is an X11 client under Xwayland. Its `WM_CLASS`, the name a window uses to identify its
program, is the main class with its dots turned into dashes. That is what the desktop entry's
`StartupWMClass=org-openstreetmap-josm-gui-MainApplication` matches.
