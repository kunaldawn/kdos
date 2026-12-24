## About

`kdos-runner` adds KDOS to KRunner, the Plasma search box that Alt+Space, Meta+Space and Kickoff's
search field open. With it you can type a KDOS command, the name of a
[route](../../../docs/kdos/06-reference/glossary.md#route)
or a question into that box, and search the offline library from the same place.

The program is KDOS's own C code. It links to basu, the library it uses to talk over D-Bus (the
message bus that desktop programs call each other through), and to SQLite, and to nothing from Qt.
It speaks KRunner's D-Bus runner interface, `org.kde.krunner1`, under the bus name
`io.kdos.Runner`, where it offers two objects. Two files under `/usr/share/krunner/dbusplugins/`
declare those objects to KRunner as two runners. `io.kdos.Runner.service` lets the session bus
start the program on the first query, and the program exits after ten minutes without a call.

The first runner, `kdos.desktop` (runner id `kdos`, object `/runner`), is the command palette. It
answers:

- the kdos verbs with their arguments filled in (`accent amber`, `accent next`, `phosphor on`,
  `tiling off`, `desk dock`, `night light`, `reduced motion`, `update check`, `doctor`,
  `box stop www`, `install gimp`, `why /etc/fstab`);
- two letters that open a favourite (`code=FF` on its line of `~/.config/kdos/favorites`);
- the routes of `/etc/kdos/menu.conf`, found by the words of their names or exactly as
  `route:<name>`. Each is titled from its name: `setup.network` reads *Set up network*, over
  `route:setup.network`;
- the packs and `.ktar` sets on the boot medium, after the word `install`. `install gimp` offers
  `app.gimp (on medium)`, which opens in Discover with `--local-filename`, and Discover lists it
  under the `medium` origin;
- `keys <words>`, which shows the keyboard chords as KGlobalAccel, KDE's global shortcut service,
  holds them now;
- `lib <words>`, which opens KRunner again with the library alone;
- `ask <question>`, answered by the language model that llama-server serves on 127.0.0.1:8082.
  Enter copies the answer.

The second runner, `kdos-library.desktop` (runner id `kdos-library`, object `/library`), is the
offline library. Its rows rank below everything else. It answers with:

- headings of the KDOS and KFS books under `/usr/share/doc`. Each is subtitled `<page> · <book>`
  with its page's first heading: *The firewall* reads *Administration · KDOS book* in one chapter
  and *Security model · KDOS book* in another. A page's own title is subtitled with the book alone;
- `kdos*` manual pages;
- entries of every Zeal docset (a documentation set for the Zeal offline viewer);
- a typed coordinate, as a `geo:` link;
- title suggestions from every ZIM file (an offline archive of a website such as Wikipedia) that
  kiwix-serve serves on 127.0.0.1:8080;
- resources from Kolibri, the offline learning platform, on 127.0.0.1:8081.

One program serves both runners, so the library has no port of its own.

**Ranking.** KRunner has a list of favourite runners, and it sorts their categories above every
other, whatever relevance a row has. `/usr/share/kdos/xdg/krunnerrc` names `kdos` first in that
list. Without it Applications and System Settings lead, and `night light` + Enter starts an
application. The ranking applies to a whole runner, so the palette holds two queries back on
purpose:

- A pack on the boot medium answers only after `install`. Otherwise `gimp` would rank the pack
  above the installed GIMP.
- On the live medium, where the installer's entry `kdos-installer.desktop` is installed,
  `install kdos`, or any prefix of `kdos` after `install`, answers nothing. Otherwise Enter on
  *Install KDOS* would search Discover instead of starting the installer.

KRunner keeps no order among rows of one relevance, and it shows only a runner's first eight rows.
The palette therefore ranks a verb's values a step apart, in their own order. `accent` lists
`next` and `prev` first, because they would otherwise be its ninth and tenth rows and never on
screen. The accents follow in the order the boot menu shows them. `desk` names the desks as the
desk picker does (*KDOS*, *Dock*, *Tiling*).

**System Settings pages.** The palette leaves KDOS's settings pages to System Settings' own runner,
which finds them by their names and by the `X-KDE-Keywords` of their metadata. The one exception
is a page's whole title, which is the `Name` of its `kcm_kdos_*.desktop`. krunnerrc ranks
Applications above System Settings, and the Applications runner allows one wrong letter in each
word, so `KDOS Look` + Enter would open *The KDOS Book*. The palette therefore answers the whole
title with the page. The row reads *Open KDOS Look* over *System Settings*, because System Settings
lists the page under its bare name too. The library ranks its own rows for that title at most
0.42, and it recognises the title by the same test the palette uses.

**Titles in the library.** A library row whose title is a settings page's name is retitled
`<name> in <source>`. The source is the row's subtitle up to the ` · `, so a chapter titled *KDOS
Look* reads *KDOS Look in KDOS book*. This happens for any query, `KDOS Lo` as much as
`KDOS Look`, because System Settings' runner lists the page under its bare name for part of the
title too. Any other title that two library rows of one answer share is retitled the same way
(*The firewall in Administration*, *The firewall in The security model*). KRunner shows a subtitle
on the selected row alone, and the retitling keeps two rows from different sources from looking
identical. Two headings of one name in one chapter both read `<heading> in <chapter>`.

**`lib <words>`** is a `querySingleRunner` call naming `kdos-library`. That is KRunner's own
single-runner mode. A `?` prefix would not do: it cannot exclude other runners, and KRunner reads
it as its help trigger.

## Notes

**Running a row.** Every row is an argument vector, the list of separate words a program is
started with. The runner builds it word by word and executes it without a shell, so nothing you
type is interpreted as shell syntax. A box name, a path after `why`, a search for Discover and the
words of a route each reach the program as one argument. The tests run routes whose values are
`;`, `$()` and backquotes against stub programs and check that each arrives as written.

- A verb that prints its answer (`update check`, `doctor`, `why`) opens in Konsole with `--hold`.
  With two or more words after `-e`, Konsole execs them as they are.
- `box enter` runs `kdos-box enter <box> --window`. By itself, kdos-box opens its own Konsole
  window, in the box's accent profile, only when it is started from a terminal. Started from the
  runner without `--window`, its shell would have no terminal.
- A kdos verb run in the background is watched by a detached process. When the verb fails, that
  process posts the verb's error output as a notification, so a refused `kdos theme` is never
  silent.

The programs a row may start are `kdos`, `kdos-box`, `kstart`, `systemsettings`,
`plasma-discover`, `konsole`, `man`, `zeal` and `xdg-open`. None is a dependency, and a missing
one fails only its row.

**Answering quickly.** KRunner sends a Match call on every keystroke, and the palette answers from
memory. It parses each file it reads again only when the file's identity (device, inode, size,
modification time) changes, and the tests hold every palette match under 50 ms.

The library asks its two servers over loopback, the network address a machine uses to reach
itself, without blocking. It answers that Match when both servers have answered or 250 ms have
passed, whichever is first. A slow server therefore delays the library's rows and never the
palette's.

The book index is built once per install of `kdos-doc` or `kdos-kfs`. The runner tells a new
install by the identity of those packages' entries in the package database. It keeps the index in
`~/.cache/kdos/runner-books`, whose first line names its line format, so a cache in another format
is rebuilt rather than read. The runner builds the index in a child process, since the two books
are thousands of pages and the palette answers from the same loop. Until the file is written, the
library answers without the books.

**Teardown.** A match id stays good for ten seconds after KRunner's Teardown call. On Wayland,
KRunner sends Run only once the compositor has given it an activation token, and the Teardown it
sends without waiting can arrive first. A runner that forgot its rows at Teardown would drop the
click.

**The library's sources.** kiwix-serve routes a book by its file name without `.zim`, with `_` for
a space and `plus` for `+`. The runner reads the books from `/var/lib/kiwix/library.xml`, the file
the
[local servers](../../../docs/kdos/03-architecture/boot-and-init.md#the-local-servers)
are started with. A Zeal docset is searched by name prefix in its own `docSet.dsidx`, in either of
the two table layouts Zeal reads, and opened in Zeal as `<family>:<name>`. Place names are not
searched: neither Organic Maps nor Marble has an offline index another program can query.

**`ask`.** `ask` reaches the model through the same loopback client as the library, in two
exchanges. The first is `/v1/models`, which gives the model to name: llama-server runs as a router
over every model under `/usr/share/llama.cpp/models` and refuses a request that names none. The
second is `/v1/chat/completions` with the question, not streamed.

The timing follows from how KRunner calls a runner:

- The question is sent 600 ms after the last keystroke (`KDOS_RUNNER_ASK_QUIET_MS`). KRunner sends
  Match on every keystroke, and each prefix of a question would otherwise be a request. A newer
  question closes the older one's socket.
- The exchange has 30 seconds (`KDOS_RUNNER_ASK_TIMEOUT_MS`), but KRunner gives up on a Match
  reply after its D-Bus default of 25. The Match is therefore answered by 20
  (`KDOS_RUNNER_ASK_REPLY_MS`) with a "still answering" row, and the answer is kept ten minutes
  for the same question asked again.
- That row's Run calls KRunner's `querySingleRunner` with the question, and the answer's Run calls
  Klipper's `setClipboardContents`. These two rows run no program. Each is a D-Bus call from a
  detached child, so the loop never waits on Plasma.

`KDOS_RUNNER_LLAMA_PORT` changes the port for the tests, whose `fakeserve.py` plays the router.

**The runner ids.** The ids `kdos` and `kdos-library` are an interface. `kdos menu`, the `lib` row
and the tests query a single runner by id, and krunnerrc ranks `kdos` by it. Changing either id
breaks every caller that names it.
