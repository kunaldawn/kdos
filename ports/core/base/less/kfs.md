## About
less shows text a screen at a time. `man` pages through it, and the login profile gives it the
[lesspipe](#port-lesspipe) filter.

## Flags
- `--with-regex=pcre2` — Search with Perl syntax, through [pcre2](#port-pcre2).

## Notes
Without that library configure does not stop: it builds a `less` whose `/` matches literal text
only. `build.sh` checks `defines.h` for `HAVE_PCRE2`; keep that check.
