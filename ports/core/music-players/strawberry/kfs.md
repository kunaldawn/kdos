## About
[Strawberry]{.idx} is a music player and collection organiser. It indexes a local music
collection, edits tags (the title, artist and similar details stored inside a music file), and
keeps playlists, play counts and ratings. It also normalises loudness, and plays audio CDs and
music on MTP and iPod devices. MTP, the Media Transfer Protocol, is how a phone or portable player
exchanges files with a computer over USB.

It plays through [gstreamer](#port-gstreamer), a multimedia framework that decodes and plays
audio and video. Audio files open in [elisa](#port-elisa) on KDOS, by
`/usr/share/kdos/xdg/kde-mimeapps.list`; Strawberry is offered beside it.

## Flags
Strawberry is configured with CMake, and it declares each feature as an optional component,
`ENABLE_<NAME>`. Every one is on by default. A component that is switched on but whose library is
missing is still dropped, with only a line in the configure summary, so that summary is where a
missing dependency shows. The recipe names every component offered on Linux, so the set it asks
for is explicit.

- `-D CMAKE_DISABLE_FIND_PACKAGE_GTest=ON` — stops CMake looking for GoogleTest. The test suite is
  built whenever GoogleTest and QtTest are found, so the lookup is turned off.
- `-D BUILD_WERROR=OFF` — no `-Werror`, the compiler option that turns every warning into an
  error. Off is upstream's default, named here.
- `-D ENABLE_ALSA=ON` — this bullet covers this switch and the other `ENABLE_` switches set `ON`.
  They build ALSA and PulseAudio output, and D-Bus and the MPRIS2 interface, through which a
  desktop controls a media player. Next come global shortcuts registered over D-Bus with
  [kglobalacceld](#port-kglobalacceld), the shortcut service of the Plasma session, device
  discovery through [udisks2](#port-udisks2) and GIO, audio CDs through
  [libcdio](#port-libcdio), and MTP through [libmtp](#port-libmtp). Then come the moodbar and its
  FFTW spectrum, the waveform seek bar, and EBU R 128 loudness normalisation through
  [libebur128](#port-libebur128). The rest are Qt's private native interface, the stream tag
  reader on [sparsehash](#port-sparsehash), Chromaprint, and the iPod classic through
  [libgpod](#port-libgpod), whose artwork is read and written with gdk-pixbuf.
- `-D ENABLE_SONGTRACKING=ON` — fingerprint the collection locally with
  [chromaprint](#port-chromaprint), so a moved or renamed file keeps its play counts and ratings.
  A fingerprint is a short code computed from the sound of a track.
- `-D ENABLE_TAGFETCHER=OFF` — no tag fetcher, because it sends fingerprints to AcoustID and
  MusicBrainz.
- `-D ENABLE_KWALLET=ON` — keep stored credentials in KWallet over D-Bus. KWallet is the Plasma
  session's wallet, its store for passwords. `-D ENABLE_GNOME_KEYRING=OFF` and
  `-D ENABLE_LIBSECRET=OFF` leave out the GNOME Keyring and libsecret backends. Left at their
  default, libsecret would be linked whenever [libsecret](#port-libsecret) happened to be in the
  build root, the tree the port is built in.
- `-D ENABLE_X11_GLOBALSHORTCUTS=OFF` — no global shortcuts grabbed on an X server, which a
  Wayland session never delivers. The media keys arrive over MPRIS.
- `-D ENABLE_SUBSONIC=OFF` — with `ENABLE_TIDAL`, `ENABLE_SPOTIFY`, `ENABLE_QOBUZ`, `ENABLE_PLEX`
  and `ENABLE_JELLYFIN` off: no account-backed streaming services. With `ENABLE_DISCORD_RPC=OFF`
  there is no Discord presence either. The collection, playlists, tags and playback all work with
  no network.
- `-D ENABLE_TRANSLATIONS=OFF` — with `-D INSTALL_TRANSLATIONS=OFF`: no translations. When on,
  Strawberry compiles them into the binary unless told to install them as files, and KDOS ships
  English only.

## Notes
The desktop entry, the file that puts a program in the application menu, is KDOS's own, written
over upstream's. It differs from upstream's in three ways:

- Strawberry's `main()` sets the desktop file name, so the Wayland app id is
  `org.strawberrymusicplayer.strawberry`. The app id is the name the desktop uses to match a
  window to its menu entry. `StartupWMClass` repeats it where upstream's says `strawberry`.
- The entry drops upstream's `tidal:` scheme handler along with the Tidal service, and its
  `video/x-ms-asf` type, so an ASF file is not offered to Strawberry.
- It keeps the Play/Pause, Stop, Previous and Next actions of upstream's five, leaving out Stop
  After Current.
