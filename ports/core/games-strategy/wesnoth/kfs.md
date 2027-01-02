## About

[The Battle for Wesnoth]{.idx} is a turn-based fantasy strategy game, with campaigns and a map
editor. The port also builds the multiplayer server, `wesnothd`.

## Flags

- `-DENABLE_SYSTEM_LUA=OFF` — Wesnoth needs a Lua compiled as C++; the tree's is C.
- `-DENABLE_DISPLAY_REVISION=OFF` — Left unset, upstream runs a script that works only in a git
  checkout.
- `-DENABLE_NOTIFICATIONS=ON` — Without [dbus](#port-dbus) it turns itself off with only a message.
- `-DFIFO_DIR=/run/wesnothd` — Upstream's default is under `/var/run`.

## Notes

- **`/run`** is deleted from the package, which the lint refuses. `wesnothd` runs without its
  command FIFO until you make the directory.
- **The desktop entry** is the recipe's own, because upstream's starts the game through `sh -c`.
