## About

Audex rips audio CDs to files. It corrects read errors, looks the disc up in CDDB and names the files
from a pattern.

## Notes

Audex runs its encoders by name, so nothing links [flac](#port-flac),
[vorbis-tools](#port-vorbis-tools), [opus-tools](#port-opus-tools) or [lame](#port-lame). Keep them in
`depends`. The AAC profile does not work: `faac` is not a port.
