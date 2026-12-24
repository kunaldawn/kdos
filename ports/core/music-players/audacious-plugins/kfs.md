## About
audacious-plugins holds the plugins that [audacious](#port-audacious) plays and shows everything
through. A plugin is a separately built module that a program loads when it runs. In Audacious the
plugins are the decoders (which turn a music file into sound), the audio outputs, the effects, the
visualisations, the playlist formats and the Qt window itself. Without this port the player opens
no window and plays nothing.

The interface plugins are built against `libaudqt`, the Qt support library that the audacious port
builds. There is no `libaudgui`, the GTK counterpart, so no GTK plugin can be built.

## Flags
This port is configured with meson, and meson has one true-or-false switch for every plugin.
Almost all of them are `true` by default. Switching a plugin on does not make sure it is built:
when its library is missing, meson still drops the plugin and reports it with only a line in its
summary. That summary is the place where a missing dependency shows. The recipe names every
switch, so the set of plugins it asks for is explicit.

- `-Dqt=true` — with `-Dqt5=false`, `-Dgtk=false` and `-Dgtk2=false`: build the Qt 6 plugins and no
  GTK ones. This matches the audacious port, which builds `libaudqt` and not `libaudgui`. The
  GTK-only plugins (the GTK interface, the LADSPA host and the on-screen display) are left out
  along with them.
- `-Dqtui=true` — with `-Dskins=true`: build the two interfaces, the Qt one and the Winamp-skinned
  one.
- `-Dasx=true` — this switch and every other `true` switch after it in `build.sh`: the playlist
  formats (ASX, M3U, PLS, XSPF, cue sheets), GIO transports (FTP, SFTP, SMB, MTP), the decoders
  (raw AAC through [faad2](#port-faad2), MIDI through [fluidsynth](#port-fluidsynth), audio CD, game
  music, FFmpeg, FLAC, ModPlug, mpg123, Opus, PlayStation and Nintendo DS sound, libsndfile,
  Vorbis, Vortex, WavPack, SID, OpenMPT and AdPlug), the tone and tact generators (the tact
  generator is Audacious's name for its metronome plugin, `-Dmetronome=true`), the ALSA and
  PipeWire outputs, the file writer with its FLAC, MP3 and Ogg encoders, the general plugins
  (album art, MPRIS 2, notifications, the status icon, the playlist manager, search and the rest),
  every effect, [libbs2b](#port-libbs2b)'s crossfeed, LIRC remotes, and the four visualisations.
- `-Dsid=true` — build the SID plugin. It needs [libsidplayfp](#port-libsidplayfp) built against
  [libresidfp](#port-libresidfp); without it meson drops the plugin with only a warning.
- `-Dpipewire=true` — play sound through PipeWire, with `-Dalsa=true` as the fallback output.
  `-Dpulse=false`, `-Dsdlout=false` and `-Dqtaudio=false` leave out outputs that reach the same
  sound server through another library. `-Doss=false` and `-Dsndio=false` leave out the OSS and
  sndio outputs, `-Djack=false` the JACK output, and `-Dcoreaudio=false` and
  `-Dmac-now-playing=false` the macOS plugins.
- `-Dscrobbler2=false` — with `-Dlyrics=false`, `-Dstreamtuner=false`, `-Dampache=false`,
  `-Dcdaudio-cddb=false`, `-Dneon=false` and `-Dmms=false`: leave out the plugins that work only
  online (Last.fm scrobbling, lyrics sites, radio directories, Ampache, CDDB lookups) and the HTTP
  and MMS stream transports.
- `-Dhotkey=false` — build no global hotkey plugin. The plugin works by grabbing keys on an X
  server, and a Wayland session never hands it those keys.
- `-Dladspa=false` — with `-Daosd=false` and `-Dgtkui=false`: the GTK-only plugins, switched off by
  name.
