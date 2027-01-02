## Notes

The feature macros in `config.h` key off glibc or a BSD, so musl's capabilities are asserted in
`CPPFLAGS`, which the Makefile appends to; a `DEFS=` on the command line would drop
`-DHAVE_LIBIDN2`. `HAVE_ICONV` is a make variable, not a define, because it also links
`simple_recode.o`.
