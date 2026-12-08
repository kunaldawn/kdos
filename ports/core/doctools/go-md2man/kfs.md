## About
[go-md2man]{.idx} converts a Markdown file to a manual page in roff, the markup language manual
pages are written in. Projects that write their manual pages in Markdown render them with it at
build time, whatever language the projects are written in:
[podman](#port-podman), [skopeo](#port-skopeo), [conmon](#port-conmon) and
[netavark](#port-netavark) name it in `depends`.

It is a Go program, built from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle) with cgo, Go's way
of calling C code, turned off.

## Notes
The program's own manual page is Markdown too, `go-md2man.1.md`, and `build.sh` renders it with
the binary it has just built.
