## About
`getconf`, `getent` and `iconv`, which glibc ships and musl does not. Build systems run them,
`getconf` in [sysvinit](#port-sysvinit)'s Makefile for one. They answer for musl: `iconv` offers
only the conversions that musl knows.

## Notes
The sources are three single C files that Alpine Linux keeps beside its musl package, at the aports
commit in `_aports_rev`. There is no build system, so `build.sh` compiles each one itself.
