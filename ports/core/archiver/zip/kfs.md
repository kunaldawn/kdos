## Notes
`unix/configure` compiles its probes with `$CC` alone, so `-Wno-implicit-function-declaration` is part
of `CC`. Without it every probe answers missing, and the build stops on conflicting prototypes.
`LDFLAGS` reach the link through `BIND`. The build stops when `flags` lacks `-DBZIP2_SUPPORT`.

CVE-2018-13410 needs no patch: it is disputed, and applies only to `zip -T -TT <cmd>`, which runs a
command of the caller's choice anyway.
