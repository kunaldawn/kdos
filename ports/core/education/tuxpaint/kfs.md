## About
A drawing program for children, with brushes, stamps and "magic" effects. It is an SDL 2 program,
drawn through [sdl2-compat](#port-sdl2-compat).

## Flags
- `-D_POSIX_PRIORITY_SCHEDULING` — musl does not define it, and without it the font loader's
  `sched_yield()` compiles to nothing.
- `-DHAVE_STRCASESTR` — musl has `strcasestr`; without this the source defines its own copy.
- `-Wno-implicit-function-declaration` — The source calls functions it does not declare.
- `OPTFLAGS='$(FASTMATH)'`, `MAGIC_CFLAGS` — Replace the makefile's `-O2 -g` and `-g3`, so the tree's
  level and hardening apply and no debug information ships.
- `PACKAGE_ONLY=yes` — Do not register the menu entries on the build machine.

## Notes
- The makefile ignores `CFLAGS` from the environment and reads `CPPFLAGS`. That is why `build.sh` puts
  the tree's flags there.
- The makefile is not safe in parallel; keep `-j1`.
- Rename the completion file to `tuxpaint`, or bash-completion does not load it.
- `app-id.patch` makes the window's app_id `tuxpaint`, the name of the menu entry. Without it the
  window has the generic icon.
