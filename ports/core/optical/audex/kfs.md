## About

Audex rips audio CDs, which means it copies the music off a disc into files. For each disc it:

- reads every track with the error correction of [libcdio-paranoia](#port-libcdio-paranoia);
- looks the disc up in CDDB, an online database of album and track names, through
  [libkcddb](#port-libkcddb);
- names the files and folders from a pattern;
- encodes the tracks with an external encoder.

It also writes cue sheets, playlists and checksum lists beside the files. When you insert an
audio CD, the desktop offers "Extract Digital Audio with Audex" through a Solid device action;
Solid is the KDE library that notices hardware as it appears.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` makes two changes to upstream's desktop entry, the file that describes Audex to
the application menu. It changes `StartupWMClass=audex` to `StartupWMClass=org.kde.audex`, and it
drops `MimeType=application/x-audex;`.

The first change lets the desktop match a window to its menu entry. Audex sets its desktop file
name, and so its Wayland app_id, to `org.kde.audex`, which the shorter class does not match.

The second removes a claim on a file type. No file in the shared MIME database defines
`application/x-audex`, so the claim matches no file.

## Notes

Encoding runs a program by name from `PATH`:

- `flac` from [flac](#port-flac)
- `oggenc` from [vorbis-tools](#port-vorbis-tools)
- `opusenc` from [opus-tools](#port-opus-tools)
- `lame` from [lame](#port-lame)

All four ports are in `depends` so that the programs are present at run time. The AAC profile
runs `faac`, which is not a port, so that profile reports a missing encoder. The CDDB lookup goes
to the network when a disc is read.

libkcddb, libcdio, `libcdio_cdda` and `libcdio_paranoia` are each `REQUIRED`, so the build stops
if one is missing. The three libcdio libraries are found by upstream's own find modules. These
take pkg-config's paths as hints when pkg-config is installed and search the standard paths
without it.
