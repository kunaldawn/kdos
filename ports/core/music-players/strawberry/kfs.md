## About

[Strawberry]{.idx} plays and organises a music collection: tags, ratings, play counts, loudness,
CDs, phones and iPods. It plays through [gstreamer](#port-gstreamer). [elisa](#port-elisa) stays the
program that opens audio files.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_GTest=ON` — Builds no tests, which it would whenever it found
  GoogleTest.
- `-D ENABLE_TAGFETCHER=OFF` — Sends no fingerprints to AcoustID.
- `-D ENABLE_LIBSECRET=OFF`, `-D ENABLE_GNOME_KEYRING=OFF` — Passwords go to KWallet.
- `-D ENABLE_X11_GLOBALSHORTCUTS=OFF` — Wayland gives it no keys that way; media keys arrive over
  MPRIS.
- `-D ENABLE_SUBSONIC=OFF` — This and the switches for Tidal, Spotify, Qobuz, Plex and Jellyfin
  leave out streaming services. Discord is off too.

## Notes

A component set to `ON` still drops out when its library is missing, with only a line in the
configure summary. Read that summary after a bump.

`build.sh` replaces the desktop entry: upstream's has the wrong `StartupWMClass` and claims `tidal:`
links, which this build does not handle.
