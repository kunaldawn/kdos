## About

[The Battle for Wesnoth]{.idx} is a turn-based fantasy strategy game played on a hex map. It has
single-player campaigns, skirmishes against the computer, multiplayer, and a built-in map editor.

This port builds the game, `wesnoth`, and the multiplayer server, `wesnothd`.

## Flags

- `-DENABLE_GAME=ON` — with `-DENABLE_SERVER=ON`: build the game and the multiplayer server. Both
  are upstream's defaults, named: upstream, the Wesnoth project, would choose the same, and
  `build.sh` states the choice anyway.
- `-DENABLE_CAMPAIGN_SERVER=OFF` — with `-DENABLE_MYSQL=OFF`: build no add-ons server
  (`campaignd`) and no MySQL database support for the servers. Both are upstream's defaults, named.
- `-DENABLE_TESTS=OFF` — do not build the unit tests, the programs that check the game's own code.
  Upstream's default, named.
- `-DENABLE_NLS=OFF` — build no translations. Upstream's default follows `ENABLE_GAME`, so it would
  compile every language's message catalogue, manual and manual pages. The game is English only,
  like the rest of the system.
- `-DENABLE_SYSTEM_LUA=OFF` — use the copy of Lua, the scripting language the game embeds, that
  ships in `src/modules/lua`. Upstream compiles that copy as C++ and forces its own
  `wesnoth_lua_config.h` into it. The option's own description asks for a system Lua compiled as
  C++, and the tree's Lua is compiled as C, so it does not qualify.
- `-DENABLE_DISPLAY_REVISION=OFF` — do not show a revision number. Left unset, upstream runs
  `utils/autorevision.sh` at configure time to decide, and that script only succeeds in a checkout
  of the project's source repository. The port builds from a release tarball.
- `-DENABLE_DESKTOP_ENTRY=ON` — with `-DENABLE_APPDATA_FILE=ON`: install the desktop entry, the
  file that puts the game in the application menu, and the AppStream file, which describes the
  game to software centres. Both are upstream's defaults on Linux, named.
- `-DENABLE_NOTIFICATIONS=ON` — send window-manager notifications over D-Bus, the message bus that
  desktop programs use to talk to each other, through [dbus](#port-dbus). Upstream's default;
  without `dbus-1` it turns itself off with only a message.
- `-DENABLE_STRICT_COMPILATION=OFF` — compiler warnings are not treated as errors. Upstream's
  default, named.
- `-DENABLE_LTO=OFF` — no link-time optimisation, which optimises across the whole program when
  it is linked. Upstream's default, named.
- `-DFIFO_DIR=/run/wesnothd` — compile in the directory of `wesnothd`'s command FIFO. A FIFO is a
  special file that one program writes to and another reads from; a running server takes commands
  through this one. Upstream's default is `/var/run/wesnothd`.

## Notes

The install step creates `FIFO_DIR` inside the package, and `build.sh` removes it again with
`rm -rf "$PKG/run"`. `/run` is a tmpfs at run time, a file system held in memory, so a file the
package staged there is lost, and the package lint refuses it (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
`wesnothd` logs that it could not make the FIFO and runs without it.

Upstream's desktop entry runs the game through `sh -c` to hide its console output. `build.sh`
writes its own entry over it. The replacement runs `wesnoth` directly, so the launcher sees the
window it started. It sets `StartupWMClass=wesnoth`, the window's Wayland app id, and has a Map
Editor action that runs `wesnoth -e`.
