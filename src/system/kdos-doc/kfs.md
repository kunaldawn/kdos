## About

`kdos-doc` puts the KDOS book on the machine, so you can read it with no network. You can read it
three ways: as HTML in the browser or the Help Center, as `man` pages, and through the `kdos-doc`
command.

Its `build.sh` renders the book with one call to `mkbook.py`, which does three things:

- It renders every page of `docs/kdos` to HTML under `/usr/share/doc/kdos` with
  [lowdown](#port-lowdown), a Markdown converter. It puts `kdos.css` from the port directory in a
  `<style>` element of every page.
- It writes `kdos(7)`, the manual page that says where the book is and lists its chapters.
- It writes a manual page for every `kdos-*` command in the book's command index. It also writes
  one for each command of ours named without the prefix that `OURS` in `mkbook.py` lists (`kdos`,
  `kpkg` and its four other names, `ksvc`, `service`, `kinstall`, `xdg-terminal-exec`).

Each manual page's DESCRIPTION is the section of the book that the command's row in the index
links to, so `man kdos-appbox` and the book say the same thing, in the same words. The row of
`kdos` links the whole of *The kdos command*, so `kdos(1)` is that chapter.

How a reader finds them is in
[Manual pages and the book](../../../docs/kdos/04-programs/kdos-command.md#manual-pages-and-the-book).
The rest of `build.sh` compiles `kdos-doc` and installs the entries described below.

**`kdos-doc`.** `/usr/bin/kdos-doc`, built from `kdos-doc.c` beside the recipe, opens the book at
a page, for example `kdos-doc 04-programs/kdos-command#kdos-theme`. What it opens the page in
depends on where it runs:

- in a graphical session it hands KHelpCenter that page's file URL, or the desktop's browser
  through `xdg-open` where there is no Help Center;
- on a text console it opens the page in [lynx](#port-lynx), or `w3m` where lynx is absent, at the
  anchor's heading;
- when its output is not a terminal or no text browser is installed, it prints the file's path, so
  a pipe or a script gets the path.

Before the page name is used, it is checked against letters, digits and `._-/`, with no `..`. It
can therefore only name a page under `/usr/share/doc/kdos`. It reaches the viewer as one argument
through `exec`, with no shell in between.

**The Help Center and `help:/`.** The book is read in the browser, and in the Help Center where
[khelpcenter](#port-khelpcenter) is installed. The installation medium does not carry the Help
Center, since it pulls in Qt WebEngine. The package installs KHelpCenter's entry,
`/usr/share/khelpcenter/plugins/kdos.desktop`. Its `X-DOC-Weight` of -100 puts the KDOS book
first in the Help Center's tree, above KDE's own handbooks, which stay under `help:/`.
[kdos-kfs](#port-kdos-kfs) installs the second entry, `kfs.desktop`, at -99.

The book is under `help:/` as well, the address scheme KDE uses for its handbooks. The package
links `/usr/share/doc/HTML/en/kdos` to `../../kdos`. KIO's `help:` worker looks a path up among
the handbooks under `/usr/share/doc/HTML/<language>`, so it serves `help:/kdos/<page>.html` from
the book's own files. That is the address a KDOS settings page's Help button opens, from its
`X-DocPath` (see [Help](../../../docs/kdos/04-programs/kdos-settings.md#help)). The button opens
it:

- in the Help Center where it is installed;
- otherwise in the default browser, at the page's `file:` address under the same link, which
  [kguiaddons](#port-kguiaddons)' `help:` handler finds there.

kpkg's manual prune names the link as one it keeps.

**The Library entry.** The package also installs the menu's Library launcher,
`kdos-library-kdos-book.desktop`. It opens the book in the browser through `xdg-open` and names
it as an item of `library:/` (see [kio-library](#port-kio-library)). kdos-kfs installs the second,
`kdos-library-kfs-book.desktop`, beside its own book, so the menu offers KDOS from Scratch only
where it is installed.

**The arguments of `mkbook.py`.** `mkbook.py` takes three arguments:

1. the directory that holds `kdos/` and `screenshots/`, which is the port directory itself;
2. the package root;
3. the repository's `src/`, which it searches for manual pages that programs ship themselves.

Nothing is fetched, and lowdown is run with an argument vector, a list of separate arguments
rather than a command line a shell would read.

## Flags
- `-std=gnu11`, `-O2`, `-Wall`, `-Wextra` — The tree's C dialect and optimisation level, named
  again for `kdos-doc.c`, with the compiler's common and extra warnings.

## Notes
**The stylesheet is in every page rather than linked.** KHelpCenter answers every request a
`help:` page makes, its stylesheet included, as `text/html`, and its browser engine refuses a
linked stylesheet of that type. A linked `kdos.css` would style the book under `file:` and leave
it bare under `help:`.

**The Help Center's own stylesheet.** KHelpCenter adds KDE's handbook stylesheet to every page it
shows, as a `<style id="default">` appended to the page's head, after `kdos.css`. Its element
rules would replace the book's colours with white paper and black text. `kdos.css` therefore
carries a second set of rules under `html:has(> head > style#default)`. They match only a page
carrying that element, and they outrank the handbook's. In the Help Center the book keeps its own
colours, and takes the desktop's proportional face for its text and the Help Center's margins.

**How the book reaches the port.** The port's directory holds two symbolic links, `kdos` to
`docs/kdos` and `screenshots` to `docs/screenshots`. The
[recipe hash](../../../docs/kfs/17-appendices/glossary.md#recipe-hash), the fingerprint the build
uses to tell whether a port has changed, follows them. An edit anywhere in the book or its
pictures rebuilds this port on the next `41_system` run, and an edit elsewhere under `docs/` does
not. A link to the whole of `docs/` would rebuild it for the other book too.

The [chroot](../../../docs/kfs/17-appendices/glossary.md#chroot), the root being built, sees
`docs/` read-only at `/kdos/docs`. The image carries `docs/kdos` and `docs/screenshots` under
`/ports/docs` so that the links resolve on an installed machine as well. A dangling link, one
whose target is missing, drops out of the recipe hash, and the machine would then take the
installed book for stale. See
[Rebuilding one thing](../../../docs/kdos/05-developer/developing.md#rebuilding-one-thing).

**A link to a missing section stops the build.** The build fails when a row of the command index
links a section the book does not have. A renamed heading is caught here rather than shipped as a
manual page with no body.

**The NAME line.** A page's NAME line is that row's description cell, held to ASCII. mandoc's
`makewhatis`, which builds the index `apropos` searches, keeps the first 150 bytes of a NAME
description's roff. An escape such as `\(dq` for `"` is counted at its written length, and
`apropos` prints what was kept. `mkbook.py` therefore ends a longer description before the last
clause separator (a comma, semicolon or colon, an opening parenthesis, a ` -- `) that fits, or
at the last space when none does, and never leaves a bracket open. The cells are written short
enough that no shipped page is cut; `testing/selftest.sh` checks both. See
[The manual index](../../../docs/kfs/15-image/080-whatis.md#a-pages-one-line-description).

**Pages another port ships.** A command whose own port ships a `kdos-*.1` page, as
[kdos-bb](#port-kdos-bb) does, is left to that port. Two packages that wrote the same path would
be a conflict kpkg refuses. That is also why a name without the prefix is listed by hand in
`OURS` rather than taken from every row: the command index names upstream programs too (`ping`,
`getent`, `init`), whose own ports install their pages. `ksvc` and `service`, installed in
`/usr/sbin`, are section 8.

**Heading ids.** Headings are given the ids GitHub gives them, by the same rule as
`script/book/kfsgen.py` and `testing/anchorcheck.py`, so a link that works on GitHub works in the
installed book. A change to the rule in one of the three has to be made in all of them.
