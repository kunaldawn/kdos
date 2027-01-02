## About
sgml-common holds the ISO character entities and the SGML declaration that the DocBook tools need.
[docbook-xml](#port-docbook-xml) and [opensp](#port-opensp) depend on it.

## Flags
- `docdir=/usr/share/doc` — the default, `/usr/doc`, has no configure switch.

## Notes
`install-sh`, `missing`, `mkinstalldirs` and `COPYING` are links into `/usr/share/automake`, which does
not exist here. `build.sh` copies the files of the [automake](#port-automake) port instead.

Nothing runs `install-catalog`, so there is no `/etc/sgml/catalog`.
