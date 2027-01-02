## About

[MusicBrainz Picard]{.idx} finds out which release your music files belong to, from their tags,
their sound or a CD, and then tags and renames them. The lookups need the MusicBrainz server.

## Flags

- `PICARD_DISABLE_AUTOUPDATE=1` — Picard does not look for a new release, because kpkg updates it.

## Notes

`pypackages` names mutagen, discid and PyJWT, which no other port uses. Every other module is a port
in `depends`.

Keep `pyrequirements = no`. Upstream's `requirements.txt` also names modules that are ports, and
packages for Windows and macOS.

`runtime = python3-tomlkit` is needed: a submodule that the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) check does not
read exports option profiles through it.

pygit2 is not a port, so Picard cannot install plugins from git.
