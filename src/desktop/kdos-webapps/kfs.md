## About

`kdos-webapps` is the Web Apps window: a list of the web sites you made into applications, a form to
add one, and suggestions. What a web app is, and how it is kept, is in
[Web Apps](../../../docs/kdos/04-programs/plasma-shell.md#web-apps).

The window stores nothing. Each thing it shows or changes is a run of
[`kdos webapp`](../../../docs/kdos/04-programs/kdos-command.md#kdos-webapp), started with an argument
list and never through a shell, because an address is somebody else's text.

`kdos-webapps --add SITE` opens the window and adds a site at once. The window a double-clicked
Windows program opens uses it for a program whose web site does the job.

## Notes

- **The suggestions** are `webapps.tsv` in `kdos-tools`, not here, so the command and the window
  offer the same ones.
- **Firefox is not in `depends`.** Web apps open in it, but the window works without it and says that
  it is missing. Depending on it would build Firefox for every port that depends on this one.
