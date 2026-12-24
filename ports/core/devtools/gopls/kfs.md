## About
[gopls]{.idx} is the Go language server. A language server is a program an editor runs in the
background to understand code, and editors run gopls for completion, navigation, diagnostics and
refactoring of Go code. It works against the installed [go](#port-go) toolchain.

It is built with cgo off from its vendor bundle. cgo is the Go feature that lets Go code call C
code, and a vendor bundle is an archive of the port's Go dependencies, made in advance so that
the build needs no network. See
[go](../../../../docs/kdos/05-developer/writing-ports.md#go).

## Notes
The source is the `gopls/v<version>` tag of `golang.org/x/tools`. gopls is not the module at the
top of that tree: it is the `gopls` subdirectory, with a `go.mod` of its own.

The recipe's `vendordir = gopls` makes `ports/fetch` run `go mod vendor` there (see
[Keys other tools read](../../../../docs/kdos/05-developer/writing-ports.md#keys-other-tools-read)).
`go mod vendor` copies a module's dependencies into a `vendor` directory, which becomes the
bundle. `build.sh` unpacks the bundle into the same directory and builds from it. A bundle made
at the top of the tree would vendor the parent `x/tools` module instead.
