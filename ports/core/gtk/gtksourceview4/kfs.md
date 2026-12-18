## About
GtkSourceView 4 is the source-editing widget for GTK 3. It gives a text view what a code editor
needs: syntax highlighting, completion, search and undo. [virt-manager](#port-virt-manager) and
[inkscape](#port-inkscape) are built on it.

The recipe stays on the 4 series with its `series` key, which limits the versions the version
checker offers. GtkSourceView 5 is the GTK 4 library, with another API and another package name.
It is not a newer release of this one.

The recipe's `devseries = preview-minor` keeps 4.99, the preview of 5, from being offered (see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering)).
