## About

Godot is a 2D and 3D game engine and its editor, in one program that draws its own interface and
so links no toolkit. The package carries two more builds of the engine, the *export templates*: a
template is the engine without the editor, and an exported game is a copy of one with the game's
data beside it.

## Flags

- `production=yes` — Upstream's release switch. On its own it also turns on `use_static_cpp` and
  link-time optimisation, which the next two flags settle by name.
- `lto=none` — No link-time optimisation. The tree keeps it for a short list of
  [hot libraries](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).
- `debug_symbols=no` — No debug information.
- `platform=linuxbsd` — with `arch=x86_64`: the target, so nothing is guessed from the build
  machine.
- `wayland=yes` — with `x11=yes` and `libdecor=yes`: both display drivers are built, and
  [libdecor](#port-libdecor) draws a window's frame where the compositor does not.
- `accesskit=no` — AccessKit, the library a screen reader reads the interface through, is not a
  port. Its build needs a Rust library that Godot otherwise downloads.
- `execinfo=no` — musl has no `execinfo.h`, so a crash prints no backtrace.
- `engine_update_check=no` — The editor does not ask upstream for a newer version.
- `progress=no` — No progress percentage in the log.
- `use_sowrap=no` — The editor links the system's libraries. `use_sowrap=yes`, in the templates,
  opens each by name at run time instead, so an exported game starts on a machine that lacks one
  of them.
- `use_static_cpp=no` — The editor uses the system's `libstdc++`. `use_static_cpp=yes` puts it
  inside a template.
- `builtin_certs=no` — with `system_certs_path=/etc/ssl/certs/ca-certificates.crt`: the editor
  trusts the certificates of [ca-certificates](#port-ca-certificates), not a copy of its own.
- `builtin_brotli=no` — and `builtin_embree=no`, `builtin_freetype=no`,
  `builtin_graphite=no`, `builtin_harfbuzz=no`, `builtin_icu4c=no`, `builtin_libjpeg_turbo=no`,
  `builtin_libogg=no`, `builtin_libpng=no`, `builtin_libtheora=no`, `builtin_libvorbis=no`,
  `builtin_libwebp=no`, `builtin_mbedtls=no`, `builtin_miniupnpc=no`, `builtin_pcre2=no`,
  `builtin_sdl=no`, `builtin_zlib=no`, `builtin_zstd=no`: the editor links the ports. The
  templates keep the copies in the source, because a player's machine may have none of them.
  The configure warns that the system's ICU and HarfBuzz can clash with a GDExtension, a native
  add-on, that carries its own copy of either: both copies' symbols are then in one process.

## Notes

Clipper2 stays the copy in the source although it is a port: the Linux build has no code that links
the system's, so `builtin_clipper2=no` ends in undefined references.

**Wayland comes first in a Wayland session.** `wayland-first.patch` registers the Wayland driver
before the X11 one when `WAYLAND_DISPLAY` is set, and the first driver registered is what
*default* means. This is in the templates as well, so an exported game opens on Wayland too. X11
is the fallback, and the driver used where there is no Wayland session. In the editor, turning
off *Prefer Wayland* asks for X11 by name.

**One desktop entry stands for both windows.** Upstream gives the editor and the project manager
an app id each and ships an entry for neither. `one-app-id.patch` gives them the id of the entry
`build.sh` writes, so the panel shows its icon and name for both.

**An export finds the packaged templates.** Godot looks for templates in the user's own directory.
`system-export-templates.patch` adds `/usr/lib/godot/export_templates/<version>/` after it. The
templates are musl programs: an exported game runs on KDOS and other musl systems, not on a
distribution built on glibc. Upstream's templates, from the *Manage Export Templates* window, are
the ones for those.

`BUILD_NAME` is the text Godot prints in its version. A build without it calls itself
`custom_build`.
