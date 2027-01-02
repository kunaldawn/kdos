## About

Google's library and tools for WOFF2, the font format of the web. [fontforge](#port-fontforge) opens
and saves such fonts with it.

## Notes

Without `-DCMAKE_SKIP_RPATH=ON` every library and tool carries the relative entry `lib`, which the
loader would search from the current directory, and the
[package lint](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
refuses the package.
