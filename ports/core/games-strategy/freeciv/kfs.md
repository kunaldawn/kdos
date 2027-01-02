## About

Freeciv is a turn-based game of building a civilisation. The port builds the SDL2 client, and the
server that it starts for a local game.

## Flags

- `-Dclients=sdl2` — Upstream's default is the GTK 4 client.
- `-Dfcmp='[]'` — Leave out the installer that downloads add-ons.
- `-Dtools=manual,ruleup` — Leave out the rules editor, which is a Qt program.
- `-Dsyslua=false`, `-Dsys-tolua-cmd=false` — The bindings are made for the bundled Lua, and `tolua`
  is not a port.
- `-Dreadline=true` — Stop when [readline](#port-readline) is missing; `try` would leave it out
  without a word.
- `-Dmwand=false` — Leave out map images in other formats than PPM.

## Notes

The install puts in a manual page for every client, built or not. The loop in `build.sh` deletes
them by name, so look for new ones at each version.
