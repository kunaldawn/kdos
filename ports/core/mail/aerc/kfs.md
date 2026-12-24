## About
[aerc]{.idx} is a mail client that runs in a terminal. It reads mail from IMAP, JMAP, Maildir,
mbox and [notmuch](#port-notmuch) accounts and sends it over SMTP. KDOS builds it with its notmuch
backend. notmuch keeps a search index of the mail stored on the machine, so aerc searches that
mail through the one index notmuch already holds.

A message can have several parts, such as text, HTML, a picture or a PDF. aerc shows each part by
passing it through a filter, a small program that turns the part into text for the terminal. The
shipped `~/.config/aerc/aerc.conf` names the filter for each kind of part; see
[Mail, calendar and contacts](../../../../docs/kdos/06-reference/configuration.md#mail-calendar-and-contacts).

## Flags
- `CGO_ENABLED=1` — lets the Go compiler build cgo code, which is Go code that calls a C library.
  aerc's notmuch worker is a cgo binding to `libnotmuch`, so the backend cannot be compiled
  without cgo. Most Go ports in the tree build with cgo off; see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go).
- `-mod=vendor` — builds from the module `vendor/` tree, the copy of aerc's Go dependencies that
  is unpacked from the vendor bundle. The flag is added to the exported `GOFLAGS` and does not
  replace them, so the tree's own `-trimpath`, `-buildvcs=false` and `-buildmode=pie` stay in
  force.
- `-tags=notmuch` — compiles the notmuch backend. Upstream's makefile sets
  `GOFLAGS ?= $(shell contrib/goflags.sh)`. That script is a probe: it adds the tag only after a
  test compile against `notmuch.h` succeeds. The `?=` runs the probe only when `GOFLAGS` is
  unset, and the tree exports `GOFLAGS`, so the probe never runs here. Without the tag on this
  line the client would be built with no notmuch backend. Because the tag is named outright, a
  missing `libnotmuch` stops the build instead.
- `GO_EXTRA_LDFLAGS` — carries extra options for the linker. Upstream's makefile writes its own
  `-ldflags` (the version, the date and the share and libexec directories) and appends this
  variable to them. The `-s -w` passed here leaves out the symbol table and the DWARF debugging
  data, which kpkg does not strip.

## Notes
The vendor bundle is `aerc-vendor-<version>.tar.xz`. It is the result of `go mod vendor` run at
the top of the source by `ports/fetch` (`vendoring = go`). The recipe holds it to its own
`sha256 =` line, as it does the upstream tarball; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
`build.sh` unpacks the bundle into the source tree, beside `go.mod`.

`build.sh` also writes one filter of KDOS's own, `kdos-part`, into aerc's filter directory,
`/usr/libexec/aerc/filters`. aerc puts that directory on the `PATH` it runs a filter with, so
`aerc.conf` names the script by a bare word. The script's argument picks a renderer:

- `pdf` runs `mutool` from [mupdf](#port-mupdf).
- `image` runs [chafa](#port-chafa).
- `docx` runs [docx2txt](#port-docx2txt).
- `html` runs [w3m](#port-w3m).
- `ics` runs aerc's own `calendar` awk script, through [gawk](#port-gawk) by name.

The script first saves the part to a temporary file, because `mutool` opens a document by path.

Three details of the script matter:

- chafa runs with `--animate off`. chafa animates a GIF even when it writes into a pipe, and it
  sleeps for each frame's delay. Nothing on aerc's side stops a filter that takes too long, so
  without the option the sender of an animated picture would decide how long the message takes to
  open.
- w3m always runs with `-dump`, so the filter never takes over the terminal and its output goes
  to aerc's pager. When the kernel grants one, w3m runs inside a new network namespace
  (`unshare --map-root-user --net` from [util-linux](#port-util-linux)), which gives it no
  network to reach. Otherwise it runs with every proxy set to `127.0.0.1:1`. Either way, a remote
  image or tracking link in the HTML cannot be fetched.
- aerc shows a filter's error output as the message body. A renderer that is missing from the
  image therefore shows as `command not found` in place of the message. Each program the script
  calls is in `depends`.

The desktop entry is KDOS's own, written over upstream's `contrib/aerc.desktop`. A desktop entry
is the file that lists a program in menus, and this one is the component that Discover and the
Kickoff menu list aerc by.

- Its `Name` is `aerc`, and its `GenericName` and `Comment` say that it runs in a terminal. A
  name of `Mail` there would offer a terminal client to someone looking for a mail program that
  draws a window.
- `Keywords` keep `mail` and `email`, and the `ConsoleOnly` category is what Discover's search
  ranks a terminal program by. A search for "mail" therefore lists
  [thunderbird](#port-thunderbird) and [kmail](#port-kmail) ahead of aerc and still finds it.
- It sets `Terminal=true` and passes `%u`, so a `mailto:` link opened through the entry reaches
  aerc as its argument.
- It claims no MIME type. Every row of `/usr/share/kdos/xdg/kde-mimeapps.list` names an
  application that draws its own window, so `mailto:` and `message/rfc822` go to
  [thunderbird](#port-thunderbird) there. aerc needs a terminal around it, so it is run by name.
