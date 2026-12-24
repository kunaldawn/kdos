## About

libkcddb is KDE's CD database client. Programs use it to show the names of the tracks on an audio
CD. The library identifies an audio CD from its table of contents and fetches the album, artist
and track names from a freedb-style CDDB server or from MusicBrainz, two kinds of online music
database. It keeps a local cache of what it finds.

In KDOS, [k3b](#port-k3b), [audex](#port-audex) and the `audiocd:/` worker of
[audiocd-kio](#port-audiocd-kio) name the tracks they rip through it. The port also builds the
CDDB Retrieval page of System Settings, where the servers and the cache are set.

## Flags

- `-D BUILD_DOC=ON` — Builds the settings page's handbook through [kdoctools](#port-kdoctools).
  This is upstream's default, named in the recipe.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`; the image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The MusicBrainz lookup is built only when the configure step finds libmusicbrainz 5, and upstream
treats it as optional. `build.sh` runs a `grep` after the configure step, which stops the build
unless `build/config-musicbrainz.h` defines `HAVE_MUSICBRAINZ5` as 1. A missing
[libmusicbrainz5](#port-libmusicbrainz5) then fails the build instead of leaving CDDB servers as
the only source.

The settings page is called `kcm_cddb`. It installs a hidden `kcm_cddb.desktop` that opens it in
System Settings. KRunner and the application launcher's search find the page through that file.
