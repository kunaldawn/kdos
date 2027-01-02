## Notes

The tag archive is prepared with `gtkdocize` and `autoreconf`, never `autogen.sh`, which looks only
for versioned automake names. `gtk-doc` stays in depends for its `GTK_DOC_CHECK` m4 macro, without
which configure fails on a literal macro name.
