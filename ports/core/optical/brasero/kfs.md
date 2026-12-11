## About
[Brasero]{.idx} is GNOME's disc burner, a GTK 3 application. You use it to write data, audio and
video CDs and DVDs, to burn image files, and to copy discs.

Brasero does no burning itself. Each way of writing a disc is a plugin under
`/usr/lib/brasero3/plugins`. A plugin either links a burning library or runs a burning program,
and Brasero picks among the plugins that are present.

[K3b](#port-k3b) and [xfburn](#port-xfburn) are the tree's other burners.

## Flags
- `-Dlibburn=enabled` — with `-Dlibisofs=enabled`: build the plugins that use libburnia's
  libraries. [libburn](#port-libburn) writes the disc and [libisofs](#port-libisofs) builds the
  ISO 9660 image; ISO 9660 is the standard file system of a data CD. Both work in process, inside
  Brasero itself. Upstream's default is `auto`, which builds without them when they are missing.
- `-Dcdrdao=true` — build the plugin that runs [cdrdao](#port-cdrdao), for writing and copying a
  CD disc-at-once, a mode that writes the whole disc in one pass.
- `-Dgrowisofs=true` — build the plugins that run `growisofs` and `dvd+rw-format` from
  [dvd+rw-tools](#port-dvdxrw-tools), for DVDs.
- `-Dcdrtools=false` — with `-Dcdrkit=false`: build no plugins for `cdrecord`, `cdda2wav`,
  `readcd` and `mkisofs` from cdrtools, or for `wodim`, `readom` and `genisoimage` from cdrkit.
  Neither suite is a port. Upstream's default builds both.
- `-Dplaylist=enabled` — build the playlist pane, which reads playlists with
  [totem-pl-parser](#port-totem-pl-parser). Upstream's default is `auto`, which leaves the pane
  out without an error when the library is missing.
- `-Dpreview=enabled` — build the preview pane, which plays a file through GStreamer's video
  library from [gst-plugins-base](#port-gst-plugins-base). Upstream's default is `auto`, as for
  the playlist.
- `-Dsearch=disabled` — build no search pane. It needs Tracker, which is not a port. Upstream's
  default is `auto`.

## Notes
`build.sh` writes its own `brasero.desktop` over upstream's. This is the desktop entry, the file
that describes Brasero to the application menu. Every `Exec` line in it runs Brasero with
`GDK_BACKEND=x11`: the main one and the three actions (burn an image, copy a disc, start an audio
project). Brasero therefore runs under Xwayland, the X server for programs that cannot use
Wayland directly. It needs that because its dialogs and its video preview take X11 window ids.

The translated help under `/usr/share/help` is removed; only the C original ships.
