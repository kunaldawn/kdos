## About
[Hurl]{.idx} runs the HTTP requests in a plain-text `.hurl` file and checks the responses against the
assertions under each. `hurlfmt` formats and converts such files. It links [curl](#port-curl) and
[libxml2](#port-libxml2).

## Flags
- `LIBCLANG_PATH=/usr/lib` — The build generates its libxml2 binding with [clang](#port-clang)'s library.
