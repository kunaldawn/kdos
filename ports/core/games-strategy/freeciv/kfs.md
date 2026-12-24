## About

Freeciv is a turn-based empire-building game in the tradition of Civilization. You grow a
civilisation from one settler to a space programme, against computer or human rivals.

The game is in two parts: a client, the program you play in, and a server. The port builds:

- the SDL2 client, `freeciv-sdl2`;
- `freeciv-server`, which the client starts for a local game;
- two command-line rules tools.

The client draws through SDL2, a library that gives a game its window, input and sound. In KDOS
that is [sdl2-compat](#port-sdl2-compat). Because SDL2 does the drawing, the client needs no
toolkit (a library of ready-made buttons and menus, such as GTK or Qt).

## Flags

- `-Dclients=sdl2` — Builds the SDL2 client and none of the others (GTK 3.22, GTK 4, Qt, SDL3 and
  the stub). Upstream's default is the GTK 4 client.
- `-Dfcmp='[]'` — Builds no front end of the modpack installer. That is the program which installs
  rulesets, tilesets and other add-ons by downloading them from the network. Upstream's default
  builds its GTK 4 front end.
- `-Dtools=manual,ruleup` — Builds two tools. `freeciv-manual` writes the rules of a ruleset out
  as an HTML or wiki manual. `freeciv-ruleup` upgrades a ruleset to the current format. The third
  tool, the rules editor `freeciv-ruledit`, is a Qt program and is left out.
- `-Dsyslua=false` — Compiles the copy of Lua 5.4 that freeciv carries in
  `dependencies/lua-5.4/` instead of looking for a system Lua. Freeciv's tolua bindings, the code
  that joins its C code to Lua, are built against that copy.
- `-Dsys-tolua-cmd=false` — Builds the bundled `tolua` code generator and runs it, rather than a
  `tolua` from the system. There is no `tolua` port.
- `-Dreadline=true` — Gives the server's command line readline editing and history, so you can
  edit a line and recall earlier ones. It also stops configure, the step that checks what is
  installed, if [readline](#port-readline) is not found. Upstream's value, `try`, would leave the
  feature out quietly.
- `-Dmwand=false` — Leaves out MagickWand, which lets the server's `mapimg` command write map
  images in formats other than PPM.
- `-Dnls=false` — Builds no translations, because the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Dserver=enabled`, `-Daudio=sdl2`, `-Djson-protocol=false`, `-Dgitrev=false`,
  `-Dappimage=false`, `-Dsvgflags=true` — These are upstream's defaults. The recipe names them so
  the build does not change if upstream changes a default. In order, they give: the plain server
  rather than the freeciv-web one, sound through SDL2, the ordinary network protocol, no git
  commit id in the version string, an ordinary install rather than an AppImage layout, and the SVG
  national flags.

## Notes

Freeciv installs a manual page for every client and front end, whatever was built. The loop after
the install removes the pages for programs the package does not carry: the GTK 3.22, GTK 4, Qt
and SDL3 clients, the modpack installer in all its forms, and the rules editor.

A desktop entry is the small `.desktop` file that puts a program in the application menu.
`build.sh` replaces upstream's `org.freeciv.sdl2.desktop` with one of its own, which adds
`StartupWMClass=freeciv-sdl2`. SDL gives the window the program's name as its Wayland app_id, the
name a window reports to the desktop. The added line ties the window to its launcher.

The server's entry stays installed but is hidden with `desktop-file-edit`, so the menu lists the
client alone (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
