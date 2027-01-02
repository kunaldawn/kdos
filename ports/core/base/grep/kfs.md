## About
GNU grep searches text for lines that match a pattern. It replaces the copy the bootstrap built,
which has no PCRE.

## Flags
- `--enable-perl-regexp` — Build `grep -P`, and stop when [pcre2](#port-pcre2) is missing. By
  default configure would leave `-P` out.
