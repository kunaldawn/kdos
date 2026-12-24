## About

[The Powder Toy]{.idx} is a falling-sand physics sandbox. You place particles of powders, liquids,
gases, explosives and electronic parts, and the game simulates air pressure, heat, gravity and
electricity between them. The program is `powder`. It saves simulations as local `.cps` files. It
saves stamps, its reusable pieces of a simulation, as `.stm` files.

## Flags

- `-Dstatic=none` — link against the system's shared libraries. The other choices link statically,
  against system libraries or against the prebuilt bundle official builds download. This is
  upstream's default; the recipe states it explicitly.
- `-Dhttp=false` — build without libcurl, a library that transfers data over HTTP. The online save
  browser, signing in, voting and the update check all talk to `powdertoy.co.uk` over HTTP.
  Without it saves are opened and written as local files only, and [curl](#port-curl) is not in
  `depends`.
- `-Dignore_updates=true` — no notice of new versions. This is upstream's default; the recipe
  states it explicitly.
- `-Dcan_install=no` — keep the game from setting up its own file and URL associations. Left at
  `auto`, a release build offers at start-up to write a desktop entry and a MIME type into the
  user's home directory. This port installs both system-wide instead.
- `-Dlua=luajit` — the Lua scripting console and scripts run on [luajit](#port-luajit). `auto` picks
  by platform, which on Linux is LuaJIT too. Naming it makes a missing LuaJIT stop the configure
  step with an error.
- `-Dworkaround_elusive_bzip2=none` — find bzip2 through its pkg-config file like every other
  dependency. The default, `simple`, finds it by asking the compiler for `-lbz2` in its built-in
  directories.
- `-Duse_bluescreen=no` — no blue error screen with a stack trace on a crash. Its Linux stack-trace
  code uses `backtrace()` from `execinfo.h`, which musl, the system's C library, does not have.
  `auto` turns it on for every build that is not a debug build.
- `-Dresolve_vcs_tag=no` — do not ask git for a version tag at build time, which upstream does
  through a target that is always out of date. Its default does so only for a static release
  build, so with `static=none` this names the outcome.
- `-Drender_icons_with_inkscape=disabled` — use the PNG icons the source ships in
  `resources/generated_icons` rather than rendering them from SVG with Inkscape. This is
  upstream's default; the recipe states it explicitly.

## Notes

`meson install` installs the program alone, so `build.sh` installs the rest from the source and
build trees:

- the manual page;
- two of the generated icons;
- `build/resources/save.xml`, the shared-MIME definition of `application/vnd.powdertoy.save`. A
  MIME type is a standard name for a kind of file. kpkg folds the definition into the MIME
  database (see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).

`build.sh` writes the desktop entry, the file that lists the game in the application menu. The
entry claims that type, so a `.cps` or `.stm` file opens in the game. Upstream's own entry also
claims the `ptsave:` URL scheme, which opens the online save browser that this build does not
have, so the entry here leaves it out.

The window's Wayland app id, the name it reports to the compositor, is SDL's default: the
executable's name, `powder`. That is what `StartupWMClass` names, so the desktop can tell which
window belongs to the entry.
