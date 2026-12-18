## About
GNU grep searches text for lines that match a pattern. The pattern can be a basic or extended
regular expression, a fixed string, or a Perl-compatible expression with `grep -P`. `egrep` and
`fgrep` are installed as the small scripts upstream ships.

On KDOS every `grep` is this one. That matters to build systems: configure scripts and `build.sh`
files lean on GNU behaviour such as `\|` in a basic pattern
([The base userland](../../../../docs/kdos/05-developer/build-troubleshooting.md#the-base-userland)).

`10_bootstrap` cross-compiles the same source without PCRE ([Grep](#03-bootstrap-066-grep)).
This port rebuilds it natively in the first run of `30_foundation`, linked to
[pcre2](#port-pcre2), and takes over the files the bootstrap installed.

## Flags
- `--disable-nls` — Install no message catalogues, the files that hold translated messages.
  Messages are in English only.
- `--enable-perl-regexp` — Build `grep -P` against `libpcre2-8`. Because the switch is named,
  configure stops with "PCRE support not available" when pcre2 is missing. Left to its default,
  it would build without, and `grep -P` would answer only "Perl matching not supported in a
  --disable-perl-regexp build".
