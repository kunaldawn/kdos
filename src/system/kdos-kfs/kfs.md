## About

`kdos-kfs` puts this book, *KDOS from Scratch*, on the machine, so you can read it without a
network connection. It installs two editions:

- the HTML edition under `/usr/share/doc/kfs`, one page per section;
- the whole book as one PDF, `/usr/share/doc/kfs/kfs.pdf`.

It is the same book that `make book` renders into `build/kfs`. The port makes it with the same two
scripts, in the same order (see
[Make targets](../../../docs/kdos/05-developer/developing.md#make-targets)):

1. `kfsgen.py` writes the Markdown source of every hand-written page and every package page. It
   generates the package pages from the recipes and the phase lists.
2. `kfsrender.py` turns that Markdown into HTML and, through typst, into the PDF.

The pandoc and typst it uses are the tree's own ports. That is why both are in `depends`, together
with [python3](#port-python3), which runs the two scripts.

There is no `kdos-kfs` command: the port installs only documents. It also downloads nothing. The
recipe has no `source =` line, and the port builds out of its own directory.

## Notes

The book reaches the port through two symbolic links in the port's directory. `docs` points to
`docs/kfs`, and `book` points to `script/book`, which is the renderer. The
[recipe hash](../../../docs/kdos/06-reference/glossary.md#recipe-hash) is the fingerprint that
tells the build when a port has changed, and it follows both links. An edit to a hand-written
page, to the committed snapshot under `docs/kfs/data` or to the renderer therefore rebuilds this
port on the next `41_system` run.

A recipe, a `kfs.md` or a phase list is in no part of that hash. Each of them is covered by
`docs/kfs/data/recipes.stamp` instead. When `make book-stamp` rewrites the stamp, that is what
rebuilds this port for them (see
[The port's note: kfs.md](../../../docs/kdos/05-developer/writing-ports.md#the-ports-note-kfsmd)).

`kfsgen.py` reads the whole repository, not only the two links. It reads the recipes under
`ports/core` and `src/`, it reads `script/phases`, and for the listings of Part I it reads the
`Makefile` and the `Dockerfile`. `build.sh` takes the repository to be `$PORT_SRC/../../..`, which
in the [chroot](../../../docs/kdos/06-reference/glossary.md#chroot) is `/kdos`. It stops with a
message when `ports/core`, `script/phases` or `docs/kfs` is missing there. The chroot binds
`docs/`, `ports/` and the two files under `/kdos` so that the port can find them (see
[Entering the chroot](../../../docs/kfs/04-chroot/entering.md)).

On an installed machine the port does not build. The image's `/ports` carries the two books and
the renderer, but it has no `ports/core` or `script/phases` beside them.

`--kdos-book file:///usr/share/doc/kdos/` changes where links into the KDOS book lead. Each one
opens the page that [kdos-doc](#port-kdos-doc) installs there, at the heading the link names,
instead of the page on GitHub. This is what lets the installed book be read offline. Three details
follow from it:

- The prefix is an absolute `file:` URL rather than `../kdos/`. The same Markdown becomes
  `kfs.pdf`, and a PDF viewer resolves a relative link against the PDF's own directory.
- The headings match because `kdos-doc` gives every installed heading GitHub's id.
- A link to a recipe, a patch, a phase list or anything else of the tree stays on GitHub, because
  the image carries no copy of them.

The package installs two entries that lead to the book. The first is the menu's Library launcher,
`kdos-library-kfs-book.desktop`, which opens the book in the browser through `xdg-open`. The
second is KHelpCenter's entry, `/usr/share/khelpcenter/plugins/kfs.desktop`. Its `X-DOC-Weight`
is -99, which places it second, after the KDOS book (see [kdos-doc](#port-kdos-doc)). The
installation medium does not carry this port; it is installed by name.

KHelpCenter, where it is installed, shows the book too. It adds KDE's handbook stylesheet to every
page it shows, as a `<style id="default">` appended to the page's head after `kfs.css`. The
element rules of that stylesheet would put white paper, black text and blue links under the dark
palette's code blocks. To prevent that, `kfs.css` ends with rules under
`html:has(> head > style#default)`. They match only a page that carries that element, and they
outrank the handbook's rules, so in the Help Center the book keeps its own palette in either
colour scheme. Outside the Help Center they match nothing.

`--buildfs /` points the renderer at the build root's own package database. From it the HTML
edition gives every package's full file list. The database holds only what was installed before
this port was built, so a package of a later phase gets the summary from
`docs/kfs/data/contents.tsv` instead. The PDF never carries the full lists.

`PYTHONDONTWRITEBYTECODE=1` keeps Python from writing a `__pycache__` directory beside any module
the two scripts import. `script/book` belongs to the checkout, and a checkout should hold only the
files it commits. If such a directory is written all the same, the recipe hash skips it.
