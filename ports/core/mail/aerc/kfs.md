## About
[aerc]{.idx} is a mail client for the terminal, with IMAP, JMAP, Maildir and
[notmuch](#port-notmuch). Its
[configuration](../../../../docs/kdos/06-reference/configuration.md#mail-calendar-and-contacts) names a
filter for each kind of message part.

## Flags
- `CGO_ENABLED=1` — the notmuch backend calls a C library.
- `-tags=notmuch` — upstream adds this tag only when `GOFLAGS` is unset, and the tree sets it; without
  it the backend is left out in silence.
- `GO_EXTRA_LDFLAGS` — adds `-s -w` to the makefile's own `-ldflags`.

## Notes
`build.sh` writes a filter of our own, `kdos-part`, for PDF, pictures, Word, HTML and calendar parts.
`testing/preflight.sh` parses its `KDOS_SH` heredoc.

- aerc shows a filter's errors as the message, so every program it calls must be in `depends`.
- `chafa` needs `--animate off`. It plays a GIF even into a pipe, and aerc never stops a slow filter.
- `w3m` runs without a network, so that a mail cannot load a tracking picture. Keep `-dump`, or it takes
  the terminal.

The desktop entry is named `aerc`, not "Mail", and claims no type. A terminal program must not be what
a search for a mail program finds first.
