## About
[Digital]{.idx} is a program for designing digital logic and simulating it, made for teaching. You
draw gates, flip-flops, memories and whole processors as circuits and simulate them. It also has
truth tables and state machines, and it exports a circuit to VHDL and Verilog, two languages for
describing hardware.

Digital is a Java Swing program; Swing is Java's own toolkit for windows and controls. On KDOS it
runs as an X11 client under Xwayland. The port compiles Digital and the libraries it uses from
source with `javac`, the Java compiler, alone. It does not use upstream's Maven build.

## Flags
- `-sourcepath "$_dep:$SRC_ROOT/xmlpull-api-v1-$_xmlpull/src/java/api:src/main/java"`,
  `-implicit:class` — The first names the directories where `javac` looks for the source of any
  class it is not handed on the command line: the unpacked dependency sources (XStream, MXParser,
  the XML Pull API, org.json, SLF4J) and Digital's own tree. The second makes it write a class
  file for each class it compiles that way. MXParser, the XML Pull API, org.json and SLF4J are
  not on the command line, so of those only the classes that Digital and XStream reach are
  compiled.
- `-encoding UTF-8` — Read the sources as UTF-8, whatever the build's locale.
- `-proc:none` — Run no annotation processors, the plug-ins that can generate code during a
  compile.
- `-nowarn` — Print no compiler warnings.

## Notes
- **Every dependency is a source jar.** A jar is a zip archive of Java files. The recipe takes
  each library Digital needs from Maven Central as its published `-sources.jar`, and the XML Pull
  API from its git archive. Each has its own `sha256 =` line, and `build.sh` unpacks them into
  `build/depsrc`. slf4j-api's sources carry placeholder binders, `org/slf4j/impl`, that its own
  jar leaves out. `build.sh` removes them and unpacks slf4j-simple's binders in their place.
- **All of XStream is compiled, with exceptions.** XStream loads its mappers and converters by
  name at run time, so `-implicit:class` alone would miss them. `build.sh` therefore hands `javac`
  every XStream source file except those that import a library this system does not carry. Those
  libraries are CGLIB, dom4j, JDOM, XOM, kXML2, XPP3, Jettison and the other `org.codehaus`
  packages, Joda, Woodstox, BEA's StAX, JavaBeans Activation and JAXB; the list is the `_opt`
  pattern in `build.sh`. XStream probes for those drivers and converters and skips the ones that
  are missing.
- **The jar is reproducible.** Building it twice gives the same file. The class and resource
  files go into `Digital.jar` sorted by name, with every entry dated `SOURCE_DATE_EPOCH`. The
  file list that `build.sh` hands to `jar` gives one quoted name per line, because some resource
  names contain spaces. The manifest's `Build-Time` is the same date.
- **No update check.** The About box reads `Build-SCM-Revision` from the manifest. Digital asks
  `api.github.com` for a newer release only when that revision is known and at most seven
  characters long. `build.sh` writes `v<version>-kdos`, which is longer, so Digital never asks.
- **The launcher and the entry.** `/usr/bin/digital` runs the jar with [openjdk](#port-openjdk)'s
  `java`. The menu entry's `StartupWMClass` is `de-neemann-digital-gui-Main`. That is the main
  class with its dots turned into dashes, which is the `WM_CLASS` Swing gives the window. The
  entry claims `text/x-digital`, the MIME type of Digital's own circuit files. The port installs
  that type's definition from upstream's `digital-simulator.xml`.
