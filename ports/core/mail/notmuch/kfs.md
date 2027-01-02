## Notes

configure drops each `--with-*` quietly when its tool is absent and compiles its debugger check
against `valgrind.h` whenever pkg-config finds it, so `doxygen`, `python3-sphinx`,
`bash-completion` and `valgrind` in `depends` are what hold the package's contents fixed.
