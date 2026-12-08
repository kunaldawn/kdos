## About
GNU Bison is a parser generator. A parser is the part of a program that reads structured text,
such as source code, and works out its structure. From a grammar, which is a description of the
rules of the text, Bison writes C, C++ or Java code for a deterministic LR or a generalised LR
parser.

Bison is a compatible replacement for `yacc`. It installs a `yacc` command, which is a script
that runs `bison -y`. It also installs `liby.a`, the small library of the `main` and `yyerror`
that POSIX yacc programs may link.

In KDOS it is a build-time tool for many ports, from [linux](#port-linux) itself and
[binutils-avr](#port-binutils-avr) to [mesa](#port-mesa),
[gobject-introspection](#port-gobject-introspection), [nftables](#port-nftables),
[iptables](#port-iptables), [wireshark](#port-wireshark), [graphviz](#port-graphviz),
[doxygen](#port-doxygen) and [vala](#port-vala). It is built in `30_foundation` with the other
build tools.

## Patches
`html-xsltproc-from-path.patch` is upstream's commit 3169c1e. Upstream made it after 3.8.2 and
has not released it. With the patch, `bison --html` runs the `xsltproc` found on `PATH`, and a
grammar cannot name another program through `%define tool.xsltproc`. It fixes CVE-2026-56389, in
which running `bison --html` on an untrusted grammar ran a program that grammar chose.

CVE-2026-56390 is open in this build. A grammar's `%output` and `%header` directives can still
name any writable path and override the output options on the command line. Upstream's fix,
commit 8d101c1, changes `parse-gram.y` and the parser generated from it. Only a newer Bison can
regenerate that parser, and Bison is a bootstrap tool here. A grammar Bison is run on in a build
is the port's own source, so neither advisory is reached by a KDOS build.

## Notes
Bison runs m4, a macro processor, every time it generates a parser. configure records the m4 it
found as an absolute path, `/usr/bin/m4`, in the program. That makes [m4](#port-m4) a run-time
dependency as well as a build one: without it Bison cannot generate a parser.
