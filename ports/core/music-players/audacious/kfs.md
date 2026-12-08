## About
[Audacious]{.idx} is a playlist-oriented music player. This port builds the player itself:

- the `audacious` program;
- `audtool`, a command that controls a running player from a terminal;
- the libraries `libaudcore`, `libaudqt` and `libaudtag`, which the player's plugins are written
  against.

A plugin is a separately built module that the player loads when it runs. Every decoder, every
audio output and the Qt window itself are plugins, and
[audacious-plugins](#port-audacious-plugins) builds them. Without that port the player opens no
window and plays nothing.

## Flags
- `-Dqt=true` — with `-Dqt5=false`: build `libaudqt` against Qt 6. `libaudqt` is the Qt support
  library that the Qt interface plugins use. Both values are upstream's defaults, named.
- `-Dgtk=false` — with `-Dgtk2=false`: leave out `libaudgui`, the GTK support library. Upstream's
  default builds it against GTK 3. The only interface built here is the Qt one.
- `-Ddbus=true` — build the `org.atheme.audacious` interface on the session bus, the D-Bus channel
  that the programs of one login session use to talk to each other. `audtool` and a second
  `audacious` command use it to reach the running player, and `audtool` is built only with it.
  This is upstream's default, named.
- `-Dlibarchive=true` — build `ArchiveReader` into `libaudcore`. It reads files inside an archive
  through Audacious's VFS (virtual file system) layer, using [libarchive](#port-libarchive).
  Upstream's default leaves it off.
- `-Dvalgrind=false` — do not make the Valgrind-friendly build. Valgrind is a tool that finds
  memory errors. That build replaces the shared string pool with plain `g_strdup` copies and keeps
  plugin modules loaded at exit, so Valgrind can attribute memory. This is upstream's default,
  named.
- `-Dbuildstamp=KDOS` — set the text that `audacious --version` and the About page of the
  preferences print in parentheses after the version. Upstream's default is `unknown build`.

## Notes
A desktop entry is the `.desktop` file that describes a program to the application menu.
`build.sh` writes its own `audacious.desktop` over upstream's.

The KDOS entry has no `MimeType` line, the line that lists the file types a program can open. So
Audacious is never offered as the program that opens an audio file. A music file opens in
[elisa](#port-elisa), the default that `/usr/share/kdos/xdg/kde-mimeapps.list` names for music
types. You add files to Audacious's playlist from its own window or with `audacious <file>`.

The entry also adds `StartupWMClass=audacious`, the `Qt` category and search keywords, replaces
upstream's comment, and leaves out upstream's translated generic names and comments.
