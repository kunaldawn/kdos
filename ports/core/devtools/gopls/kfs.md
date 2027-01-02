## About
[gopls]{.idx} is the Go language server, which editors run for completion, navigation and
diagnostics.

## Notes
The source is the whole `golang.org/x/tools` tree, and gopls is a module in its `gopls` directory.
Keep `vendordir = gopls`: a bundle made at the top of the tree holds the other module's dependencies.
See [Keys other tools read](../../../../docs/kdos/05-developer/writing-ports.md#keys-other-tools-read).
