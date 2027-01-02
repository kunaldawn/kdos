## About

`kdos-doc` puts this book on the machine: as HTML, as `kdos(7)` and a manual page for each KDOS command,
and through the `kdos-doc` command. How to read it is in
[Manual pages and the book](../../../docs/kdos/04-programs/kdos-command.md#manual-pages-and-the-book).

## Notes

- **The port's directory links `kdos` to `docs/kdos` and `screenshots` to `docs/screenshots`.** The
  recipe hash follows links, so an edit to the book rebuilds the port. Do not link the whole of `docs/`:
  an edit to the other book would rebuild it too.
- **The image carries both directories under `/ports/docs`** for the same links. A link with no target
  drops out of the hash, and the machine would take its installed book for stale.
- **A row of the command index must link a section that exists**, or the build stops. The other rules for
  a row are in
  [Rebuilding one thing](../../../docs/kdos/05-developer/developing.md#rebuilding-one-thing).
- **The stylesheet is inside every page.** The Help Center serves a linked one as `text/html`, and its
  browser engine refuses it.
- **`kdos.css` has a second set of rules, under `html:has(> head > style#default)`.** The Help Center
  adds KDE's own stylesheet after ours, which would turn the page white. Those rules outrank it.
- **A command without the `kdos-` prefix needs its name in `OURS`** in `mkbook.py` to get a page. The
  index also names upstream programs, whose own ports install theirs.
- **A program that ships its own `kdos-*.1`**, as [kdos-bb](#port-kdos-bb) does, gets no page here. Two
  packages cannot own one path.
- **The NAME line is cut at 150 bytes**, which is what `apropos` keeps. An escape counts at its written
  length. Keep the description in the index short; the self-test fails when one is cut.
- **Heading ids follow GitHub's rule** in three places: `mkbook.py`, `script/book/kfsgen.py` and
  `testing/anchorcheck.py`. Change all three together.
- **`/usr/share/doc/HTML/en/kdos` is a link that `help:/kdos/` needs.** kpkg's prune of `HTML` keeps it
  by name.
