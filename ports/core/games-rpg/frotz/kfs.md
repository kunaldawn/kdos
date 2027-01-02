## About
Frotz plays text adventures written for Infocom's Z-machine, in a terminal. It is the
[worked example of Writing ports](../../../../docs/kdos/05-developer/writing-ports.md#worked-example-frotz).

## Flags
- `curses` — the make target that builds only the terminal interface.
- `SOUND_TYPE=none` — the default, `ao`, needs five audio libraries.
- `-Wl,--strip-debug` — the makefile adds `-g` after the tree's flags, so the link is the first place to
  drop it.

## Notes
No other package defines the two story-file types. `build.sh` installs `kdos-zmachine.xml` for them;
without it the desktop entry's `MimeType=` matches nothing. The entry has `NoDisplay=true`, because frotz
exits when it gets no story.
