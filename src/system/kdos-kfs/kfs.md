## About
`kdos-kfs` puts this book, *KDOS from Scratch*, on your machine: as HTML in `/usr/share/doc/kfs`, and as
`kfs.pdf` beside it. It uses the same two scripts as
[`make book`](../../../docs/kdos/05-developer/developing.md#make-targets). The book is in the Library menu, and in the
Help Center when that is installed. The installation medium does not carry it.

## Flags
- `--kdos-book file:///usr/share/doc/kdos/` — Sends links to the other book to the copy that
  [kdos-doc](#port-kdos-doc) installs. It must be a full address, because a PDF reader looks for a relative one
  beside the PDF.
- `--buildfs /` — Takes each package's file list from this build's own database. A package of a later phase
  gets the summary in `docs/kfs/data/contents.tsv`.

## Notes
- **A change to a recipe, a `kfs.md` or a phase list does not rebuild this port.** Only
  `docs/kfs/data/recipes.stamp` does, so run `make book-stamp`; see
  [The port's note](../../../docs/kdos/05-developer/writing-ports.md#the-ports-note-kfsmd). The book's own pages
  and the renderer are links in this directory, and the recipe hash follows them.
- **It builds only from a checkout.** The scripts read the whole repository, which
  [the chroot](../../../docs/kfs/04-chroot/entering.md) has at `/kdos`. An installed system's `/ports` does not
  have `ports/core` or `script/phases`.
- **Keep `usr/share/doc/kfs` in the prune's `DOC_KEEP`**, or the packager removes the book.
- **Keep the rules under `html:has(> head > style#default)` at the end of `kfs.css`.** The Help Center adds a
  stylesheet of its own, and without them it puts white paper under the book's dark colours.
