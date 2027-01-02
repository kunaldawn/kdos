## About

[Xfburn]{.idx} is Xfce's GTK 3 disc burner for data and audio discs and ISO images. It writes through
[libburn](#port-libburn) and runs no other program.

## Notes

The manual page is built without the network, so [docbook-xsl](#port-docbook-xsl) has to be installed
to supply its style sheet.

Upstream's icon is in a directory the desktop does not search. `build.sh` makes PNG files from it and
writes its own desktop entry, which names them.
