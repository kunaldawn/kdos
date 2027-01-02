## About

Godot is a 2D and 3D game engine with its editor. The package also carries the *export templates*,
the engine without the editor: an exported game is a copy of one with the game's data.

## Flags

- `production=yes` — Upstream's release switch. It would also turn on link-time optimisation, which
  `lto=none` keeps off.
- `accesskit=no` — AccessKit, for screen readers, is not a port.
- `execinfo=no` — musl has no `execinfo.h`, so a crash prints no backtrace.
- `engine_update_check=no` — The editor does not ask upstream for a newer version.
- `use_sowrap=no` — The editor links the system's libraries. The templates open them at run time
  (`use_sowrap=yes`), so an exported game starts where one is missing.
- `use_static_cpp=no` — The same split: a template carries its own `libstdc++`.
- `builtin_certs=no` — The editor trusts the system's certificates.
- `builtin_brotli=no` — This and the other `builtin_*=no` link the ports into the editor. The
  templates keep the bundled copies.

## Notes

Do not add `builtin_clipper2=no`: the Linux build has no code that links the system's copy, and ends
in undefined references.

The templates are musl programs, so a game exported with them does not run on a glibc distribution.
For that, get upstream's templates in *Manage Export Templates*.

A GDExtension that carries its own ICU or HarfBuzz can clash with the system's in the editor.

`BUILD_NAME` is the text in Godot's version. Without it a build calls itself `custom_build`.
