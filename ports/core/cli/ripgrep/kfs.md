## About
ripgrep (`rg`) searches a directory tree for a regular expression. It skips hidden and binary files
and what `.gitignore` excludes.

## Flags
- `--features 'pcre2'` — build `rg -P`, for patterns with look-around and backreferences.
- `PCRE2_SYS_STATIC=0` — link the [pcre2](#port-pcre2) port; on musl the crate otherwise compiles its
  own copy into the program.
