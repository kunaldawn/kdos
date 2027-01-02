## About
Tlf logs the contacts of an amateur radio contest in a terminal. It finds duplicates, keeps the score,
controls the radio through [hamlib](#port-hamlib), and writes the Cabrillo file to send in.

## Flags
- `-largp` — musl has no `argp`. It must be in `LIBS`: in `LDFLAGS` it comes before the objects, and the link
  fails with `undefined reference to argp_parse`.
- `--enable-fldigi-xmlrpc` — Reads [fldigi](#port-fldigi)'s frequency; off by default.

## Patches
- `hamlib4-and-musl.patch` — Uses hamlib's prefixed `HAMLIB_FILPATHLEN`, and includes `<sys/select.h>`.
