## About
GtkSourceView 4 is the source-editing widget for GTK 3: syntax highlighting, completion, search
and undo for a text view. [virt-manager](#port-virt-manager) and [inkscape](#port-inkscape) are
built on it.

The recipe stays on the 4 series with its `series` key: GtkSourceView 5 is the GTK 4 library,
with another API and another package name, not a newer release of this one. Its
`devseries = preview-minor` keeps 4.99, the preview of 5, from being offered (see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering)).
