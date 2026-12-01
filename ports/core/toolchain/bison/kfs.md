## About
GNU Bison generates parsers: from a grammar it writes C, C++ or Java code for a deterministic
LR or a generalised LR parser. It is a compatible replacement for `yacc`, and installs a `yacc`
command, a script that runs `bison -y`, and `liby.a`, the small library of the `main` and
`yyerror` that POSIX yacc programs may link.

In KDOS it is a build-time tool for many ports, from [linux](#port-linux) itself and
[binutils-avr](#port-binutils-avr) to [mesa](#port-mesa), [gobject-introspection](#port-gobject-introspection),
[nftables](#port-nftables), [iptables](#port-iptables), [wireshark](#port-wireshark),
[graphviz](#port-graphviz), [doxygen](#port-doxygen) and [vala](#port-vala). It is built in
`30_foundation` with the other build tools.

## Patches
`html-xsltproc-from-path.patch` is upstream's commit 3169c1e, made after 3.8.2, which upstream
has not released: `bison --html` runs the `xsltproc` found on `PATH`, and a grammar can no longer
name another program through `%define tool.xsltproc`. It fixes CVE-2026-56389, in which running
`bison --html` on an untrusted grammar ran a program that grammar chose.

CVE-2026-56390 is open in this build: a grammar's `%output` and `%header` directives can still
name any writable path and override the output options on the command line. Upstream's fix,
commit 8d101c1, changes `parse-gram.y` and the parser generated from it, which only a newer Bison
can regenerate, and Bison is a bootstrap tool here. A grammar Bison is run on in a build is the
port's own source, so neither advisory is reached by a KDOS build.

## Notes
Bison runs m4 every time it generates a parser. configure records the m4 it found as an absolute
path, `/usr/bin/m4`, in the program, so [m4](#port-m4) is a run-time dependency as well as a
build one: without it Bison cannot generate a parser.
