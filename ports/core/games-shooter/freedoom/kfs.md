## About

Freedoom is free game data for Doom engines: two campaigns, `freedoom1.wad` and `freedoom2.wad`, and
a deathmatch set, `freedm.wad`. [deutex](#port-deutex) assembles them here from the project's
graphics, sounds and maps. [chocolate-doom](#port-chocolate-doom), [crispy-doom](#port-crispy-doom)
and [dsda-doom](#port-dsda-doom) depend on it.

## Flags

- `VERSION=v$version` — the version on the title screen; upstream asks `git describe`, which fails
  in a release tarball.
- `XML_CATALOG_FILES` — where `a2x` finds the local [docbook-xsl](#port-docbook-xsl) for the manual
  pages; without the catalog it tries the network and the build fails.

## Notes

- `freedoom1`, `freedoom2` and `freedm` are one script that picks the game by its own name and
  starts the first engine it finds. That is Crispy Doom when it is installed, so the desktop entries
  say `StartupWMClass=crispy-doom`.
- dsda-doom is not on the script's list. Use `freedoom2 -p dsda-doom`, or make `~/.doomport` a link
  to an engine.
- The PDF manuals are not built, because they need asciidoctor-pdf, which is not a port.
