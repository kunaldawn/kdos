## About
GNU `bc` is an arbitrary-precision calculator with a small language, and `dc` is its reverse-Polish
companion. The [linux](#port-linux) port needs `bc` to build the kernel.

## Flags
- `--with-readline` — Give the prompt line editing and history. configure builds without it, and
  prints nothing, when readline is missing.

## Notes
configure stops with "readline works only with flex" when it finds another lexer generator.
[flex](#port-flex) is installed earlier in `30_foundation`, so it is not in `depends`.

`make` always rebuilds the info manuals, so [texinfo](#port-texinfo) is needed.
