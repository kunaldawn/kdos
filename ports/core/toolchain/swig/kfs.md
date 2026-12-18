## About

SWIG lets a scripting language such as Python call a library written in C or C++. It reads the
library's C and C++ headers, together with an interface file that says what to expose, and writes
the glue code that connects the two. That glue code is called a set of bindings.

In KDOS it is a build tool only. The ports that ship Python or other language bindings generated
by SWIG name it in `depends`, the recipe's list of packages a port needs:
[gdal](#port-gdal), [lldb](#port-lldb), [kicad](#port-kicad), [freecad](#port-freecad) and its
[pivy](#port-pivy) and [ifcopenshell](#port-ifcopenshell), [gnucash](#port-gnucash),
[obs-studio](#port-obs-studio), [kodi](#port-kodi) and [libcec](#port-libcec).

## Flags

- `--without-maximum-compile-warnings` — leaves out the extra compiler warnings. Unless this is
  given, SWIG's `configure` (the script that prepares the build) adds `-Wall -W -pedantic` to the
  flags it compiles SWIG itself with. The flag changes only the warnings printed while SWIG is
  compiled, not the code built.
- `--with-pcre` — builds SWIG with PCRE2, a library for Perl-style regular expressions. This is
  upstream's default too. With it, `configure` stops if it cannot find `pcre2-config`, rather
  than building a smaller SWIG. SWIG uses PCRE2 for the `regex:` form of `%rename`, which applies
  a Perl-style substitution to identifiers. A SWIG built without it stops on any interface file
  that uses that form, with "PCRE regex support not enabled in this SWIG build".
