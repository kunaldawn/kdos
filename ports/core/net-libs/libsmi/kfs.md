## About

libsmi reads SNMP MIB modules, which describe the values a network device offers.
[wireshark](#port-wireshark) names SNMP values with it. The package has `smilint`, `smidump` and
`smiquery`, and the IETF and IANA modules.

## Patches

- `gcc14-declarations.patch` — Declares functions before they are called, in `lib/error.h`, `lib/parser-yang.y`, `lib/parser-yang.c` and `lib/yang-data.h`; GCC 14 stops on a call to an undeclared function.

## Notes

The patch makes `parser-yang.y` newer than `parser-yang.c`, and `make` would then run bison, which
is not in `depends`. So `build.sh` touches every generated parser and scanner after the patch.
