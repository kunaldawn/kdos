## About
[Rhythmbox]{.idx} is GNOME's music player and library organiser. Beside the library it handles
audio CDs, portable players and phones, playlists, internet radio and podcasts, with much of its
behaviour in plugins.

It is a GTK 3 application, and it plays through [gstreamer](#port-gstreamer), a multimedia
framework that decodes and plays audio and video. [gst-libav](#port-gst-libav) is its AAC
decoder, so `.m4a` and `.aac` files in the library play.

## Flags
Rhythmbox is built with meson, whose `auto` setting leaves a feature out without an error when
its dependency is absent. The recipe names every optional feature, so a dependency that goes
missing stops the configure instead.

- `-Dbrasero=enabled` — burn a playlist to an audio CD through [brasero](#port-brasero)'s library.
- `-Ddaap=disabled` — no DAAP music sharing, a protocol for sharing a music library over the
  local network. It needs libdmapsharing, which is not a port. Off is upstream's default.
- `-Dfm_radio=enabled` — build the FM radio plugin, which needs only the kernel's headers.
- `-Dgrilo=disabled` — no Grilo media sources, because Grilo is not a port.
- `-Dgudev=enabled` — find MTP players and Android phones through [libgudev](#port-libgudev).
  MTP, the Media Transfer Protocol, is a way for a phone or portable player to exchange files
  with a computer over USB.
- `-Dipod=enabled` — sync iPods through [libgpod](#port-libgpod).
- `-Dlibnotify=enabled` — post the now-playing notification through
  [libnotify](#port-libnotify).
- `-Dlibsecret=enabled` — keep online services' passwords in the secret store through
  [libsecret](#port-libsecret).
- `-Dlirc=enabled` — take commands from infrared remote controls through [lirc](#port-lirc)'s
  client library.
- `-Dmtp=enabled` — support MTP devices through [libmtp](#port-libmtp).
- `-Dplugins_python=enabled` — build the Python plugins (replay gain, the Python console, lyrics,
  cover search and the online services), loaded through [python3-gobject](#port-python3-gobject).
- `-Dplugins_vala=enabled` — install the Vala bindings, `rb.vapi` and `rhythmdb.vapi`, that a
  plugin written in the Vala language builds against. It needs [vala](#port-vala). No plugin
  Rhythmbox ships is written in Vala.
- `-Dsample-plugins=false` — used with `-Dapidoc=false`: no sample plugins and no API
  documentation. Both are upstream's defaults.
- `-Dtests=disabled` — build no test programs. The build then does not look for `check`, the
  unit-test library they need, which is not a port.
- `-Dhelp=true` — install the user manual, which is upstream's default. `build.sh` keeps only its
  English pages, under `C`.

## Notes
The online plugins (Last.fm and ListenBrainz scrobbling, Magnatune, internet radio, podcasts,
lyrics, cover search) have no build switch. Scrobbling means reporting each song you play to an
online service. Offline each plugin finds nothing, and the scrobblers send nothing until an
account is signed in.

Upstream ships the application icon as SVG only. `build.sh` also renders
`org.gnome.Rhythmbox3.svg` at 48, 64 and 128 pixels with `rsvg-convert` from
[librsvg](#port-librsvg).

The desktop entry, the file that puts a program in the application menu, is KDOS's own, written
over upstream's. Its `StartupWMClass` is the GtkApplication id `org.gnome.Rhythmbox3`, which is
the Wayland app id, the name the desktop uses to match a window to its menu entry. The entry
claims no MIME type, so no kind of file opens in Rhythmbox by default:
[elisa](#port-elisa) is the program audio files open in, in
`/usr/share/kdos/xdg/kde-mimeapps.list`.

Upstream's second entry, `org.gnome.Rhythmbox3.device.desktop`, is installed unchanged. It is
hidden from menus and runs `rhythmbox-client --select-source`. It claims only the
`x-content/audio-player` and `x-content/audio-cdda` content types, which stand for a connected
player and an audio CD.
