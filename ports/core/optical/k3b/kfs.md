## About

[K3b]{.idx} is KDE's disc-burning program. It handles data, audio and video CDs, DVDs and Blu-ray
discs, disc copies, image writing, and ripping of audio CDs and video DVDs. Ripping means copying
the contents of a disc into files.

K3b is a Qt 6 and KDE Frameworks application. It does not write discs itself: it runs external
programs that it finds on `PATH`.

- `cdrskin` from [libburn](#port-libburn) for CD and DVD.
- `growisofs` from [dvd+rw-tools](#port-dvdxrw-tools) for DVD and Blu-ray.
- [cdrdao](#port-cdrdao) for disc-at-once writing and copies. Disc-at-once is a mode that writes
  the whole disc in one pass.
- `mkisofs` for data images. [libisoburn](#port-libisoburn) installs it as a link to `xorriso`.

## Flags

- `-D K3B_DOC=ON`, `-D K3B_DEBUG=OFF`, `-D K3B_BUILD_API_DOCS=OFF` — Build the user handbook,
  without K3b's extra debugging support and without the API documentation of its libraries. All
  three are upstream's defaults.
- `-D K3B_ENABLE_DVD_RIPPING=ON`, `-D K3B_ENABLE_TAGLIB=ON` — Build video DVD ripping through
  [libdvdread](#port-libdvdread), and the reading of audio-file metadata through
  [taglib](#port-taglib).
- `-D K3B_BUILD_FFMPEG_DECODER_PLUGIN=ON` — With `-D K3B_BUILD_OGGVORBIS_DECODER_PLUGIN=ON`,
  `-D K3B_BUILD_OGGVORBIS_ENCODER_PLUGIN=ON`, `-D K3B_BUILD_MAD_DECODER_PLUGIN=ON`,
  `-D K3B_BUILD_FLAC_DECODER_PLUGIN=ON`, `-D K3B_BUILD_SNDFILE_DECODER_PLUGIN=ON`,
  `-D K3B_BUILD_LAME_ENCODER_PLUGIN=ON`, `-D K3B_BUILD_SOX_ENCODER_PLUGIN=ON`,
  `-D K3B_BUILD_EXTERNAL_ENCODER_PLUGIN=ON` and `-D K3B_BUILD_WAVE_DECODER_PLUGIN=ON`: build the
  decoder plugins for FFmpeg, Ogg Vorbis, MP3 (libmad), FLAC, libsndfile and WAV, and the encoder
  plugins for Ogg Vorbis, LAME, SoX and external programs. A decoder reads an audio format and an
  encoder writes one. These plugins decide which audio files can go onto an audio CD and which
  formats a ripped CD can be saved in. The SoX and external-program encoders run programs at run
  time and link no codec library.
- `-D K3B_BUILD_MUSE_DECODER_PLUGIN=OFF` — Build no Musepack decoder; libmpcdec is not a port.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_DvdRead=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_Taglib=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_FFmpeg=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Flac=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Flac++=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Mad=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Sndfile=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Lame=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_OggVorbis=ON`: make each of these libraries a requirement.
  Upstream marks each one optional and drops its plugin when the library is absent. With the
  library required, a missing one stops the configuration instead of shipping a K3b that cannot
  burn an MP3 or a FLAC file as an audio CD.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — Do not use Qt WebEngine even though
  [qt6-qtwebengine](#port-qt6-qtwebengine) is a port. K3b uses it only to restyle the disk-info
  pane, which is a plain Qt view without it. Using it would make K3b load a Chromium engine for
  that one pane.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build and install no translations. The packager removes every
  non-English catalogue and translated handbook in any case (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.

## Notes

Audio-CD ripping opens [libcdio-paranoia](#port-libcdio-paranoia) at run time with `dlopen()`,
the C function that loads a library while a program is running.

K3b has a helper, `k3bhelper`, that runs as root. It is a KAuth helper: KAuth is the KDE
framework that lets a desktop program hand one administrative task to a small root program. The
helper sits behind two polkit actions, and polkit asks for an administrator's password before
it allows either one:

- `org.kde.k3b.updatepermissions` sets the group and mode of the burner devices and of the
  burning programs K3b runs, setuid root where K3b asks for it. A setuid root program runs with
  root's rights whoever starts it.
- `org.kde.k3b.addtogroup` adds a user to a group with `gpasswd`.

`build.sh` replaces upstream's desktop entry, the file that describes K3b to the application
menu, for two reasons. The first is matching a window to its menu entry. `KAboutData` sets the
desktop file name, so the Wayland app id is `org.kde.k3b`, not the `k3b` that upstream's entry
names in `StartupWMClass`. The new entry names `org.kde.k3b` there. The second is file types.
The new entry claims only K3b's own project type. Disc images and blank media are types other
programs open too, and a default among them is chosen in `mimeapps.list`.
