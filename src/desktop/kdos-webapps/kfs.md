## About

The window that lists the web sites you made into applications, and adds more. See
[Web Apps](../../../docs/kdos/04-programs/plasma-shell.md#web-apps). `kdos-webapps --add SITE` adds one at
once; [kdos-migrate](#port-kdos-migrate) uses that.

## Notes

- **It stores nothing.** Each thing it shows or changes is a run of
  [`kdos webapp`](../../../docs/kdos/04-programs/kdos-command.md#kdos-webapp), with an argument list and
  never through a shell, because an address is somebody else's text.
- **The suggestions** are `webapps.tsv` in `kdos-tools`, not here, so the command and the window
  offer the same ones.
- **Firefox is not in `depends`.** Web apps open in it, but the window works without it and says that
  it is missing. Depending on it would build Firefox for every port that depends on this one.
