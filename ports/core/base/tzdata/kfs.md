## Notes
The source is upstream's git tag archive, because kpkg strips the first path component and IANA's
tarballs are flat. Zones are compiled `-b fat`, which the boxes' glibc reads as well as musl.

Never package `/etc/localtime`: every upgrade would reset the zone.
