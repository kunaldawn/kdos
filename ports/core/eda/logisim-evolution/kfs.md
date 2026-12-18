## About
[Logisim-evolution]{.idx} is a program for designing digital logic and simulating it. You draw
circuits of gates, flip-flops, memories and subcircuits and simulate them. It has chronograms
(timing diagrams) and test vectors, and it exports VHDL and Verilog for synthesis onto FPGA
boards.

It is a Java Swing program; Swing is Java's own toolkit for windows and controls. On KDOS it runs
as an X11 client under Xwayland. Upstream builds with Gradle and bundles its dependencies' class
files. This port compiles Logisim and every library it uses from their published sources with
`javac`, the Java compiler, and fetches nothing at build time.

## Flags
- `--release 21` — Compile against the Java 21 platform API, the source and target level
  upstream's Gradle build sets.
- `-processorpath build/proc`, `-processor org.kohsuke.metainf_services.AnnotationProcessorImpl`
  — Run the `metainf-services` annotation processor during the main compile. An annotation
  processor is a plug-in that generates files while `javac` runs, and `build.sh` compiles this
  one first into `build/proc`. It writes the `META-INF/services` files through which SwingX
  registers its look-and-feel add-ons.
- `-sourcepath "$_dep:src/main/java:build/gen"`, `-implicit:class` — The first names the
  directories where `javac` looks for the source of any class it is not handed on the command
  line: the unpacked dependency sources, Logisim's own tree and the generated `BuildInfo`. The
  second makes it write a class file for each class it compiles that way.
- `-encoding UTF-8`, `-nowarn` — Read the sources as UTF-8 and print no compiler warnings.
- `--enable-native-access=ALL-UNNAMED` — Allow code on the class path to use the JDK's
  restricted native-access methods without a warning, as upstream's own launchers do. It is
  passed in the `logisim-evolution` launcher, and set as `Enable-Native-Access` in the jar's
  manifest.

## Patches
- `colorpicker-no-lombok.patch` — The colour picker's sources use Lombok annotations (`@RequiredArgsConstructor`, `@Getter`, `@Slf4j`, `@NonNull`), which generate code at compile time and need Lombok's annotation processor. The patch removes them and writes out by hand what they generate: the constructors, `ColorPickerMode.getMax()`, the SLF4J logger field, and `Objects.requireNonNull` checks where `@NonNull` guarded a field. The `@NonNull` on `ColorSliderUI`'s constructor parameters is dropped with no check in its place.
- `javahelp-no-awt-peer.patch` — Removes the unused `import java.awt.dnd.peer.*` from JavaHelp's `BasicFavoritesNavigatorUI`. The JDK does not export that package, so the import fails to compile.

## Notes
- **What is compiled, and how it is chosen.** Every library is a `-sources.jar` from Maven
  Central, or for JavaHelp its git archive. Each has its own `sha256 =` line and is unpacked into
  `build/depsrc`. Some libraries find their parts by name at run time, so `javac` cannot tell
  from the source which of their classes are needed, and those are handed to `javac` whole:
  FlatLaf's UI delegates, RSyntaxTextArea's token makers, JavaHelp's views and search engine,
  SwingX's look-and-feel add-ons and slf4j-simple's provider. Everything else is compiled only as
  far as Logisim's own classes reach it.
- **One unnamed module.** `build.sh` deletes every `module-info.java` and the dependencies'
  `META-INF/versions` trees. A `module-info.java` is a module descriptor, and one on the source
  path would turn the whole compilation into that module. `build.sh` also deletes JavaHelp's JSP
  tag library and servlet broker, which need a servlet container, and its native browser view,
  which needs JDIC. Logisim uses none of them.
- **BuildInfo is written by hand.** Gradle's `genBuildInfo` task writes
  `com.cburch.logisim.generated.BuildInfo` from the git checkout. `build.sh` writes the same class
  with the build ID `v<version>`, empty branch fields, and dates taken from `SOURCE_DATE_EPOCH`.
- **The help is generated and cut to English.** Logisim's `DocumentationGenerator` is compiled
  and run to write the JavaHelp descriptors from `src/main/doc/help-sets.xml`. `build.sh` then
  removes every language's manual and help set except English.
- **The jar is reproducible.** Building it twice gives the same file. Class and resource files
  go into `logisim-evolution.jar` sorted by name, every entry dated `SOURCE_DATE_EPOCH`. The file
  list that `build.sh` hands to `jar` gives one quoted name per line, because some resource names
  contain spaces. Licence and notice files under the dependencies' `META-INF` are not copied into
  it.
- **The menu entry.** Its `StartupWMClass` is `com-cburch-logisim-Main`. That is the main class
  with its dots turned into dashes, which is the `WM_CLASS` Swing gives the window.
