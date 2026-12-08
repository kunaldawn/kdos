## About
libsmi is a library that reads SNMP MIB modules written in SMIv1, SMIv2, SMIng and YANG, and gives
programs a parsed view of their objects and types. SNMP is the protocol for monitoring and managing
network devices, and a MIB module is a text file that describes the values a device offers over
it.

The package also installs command-line tools such as `smilint`, `smidump` and `smiquery`, and MIB
collections that include the IETF and IANA modules. [wireshark](#port-wireshark) links it to name
OIDs, the numeric identifiers of those values, and decode values in SNMP traffic.

## Patches
- `gcc14-declarations.patch` — Add the declarations C99 and later require before a function is called: `lib/error.h` includes `smi-check.h`, `lib/parser-yang.y` and the shipped `lib/parser-yang.c` include `yang-check.h`, and `lib/yang-data.h` declares `createIdentifierRef()`. GCC 14 treats a call to a function that was never declared (an implicit function declaration) as an error, so without them the library does not compile.

## Notes
The release tarball ships the bison parsers and flex scanners already generated. Bison and flex
are the tools that generate a parser and a scanner, the code that reads a language, from `.y`
and `.l` sources. Neither is in `depends`.

The patch touches `parser-yang.y`, which makes it newer than `parser-yang.c`. `make` rebuilds a
file when its source is newer, so it would then try to run bison. To prevent that, `build.sh`
touches every generated parser, header and scanner after patching (`touch` sets a file's
modification time to now), which makes them newer than their `.y` and `.l` sources. The shipped
files, with the patch applied to `parser-yang.c` as well, are then compiled as they are.
