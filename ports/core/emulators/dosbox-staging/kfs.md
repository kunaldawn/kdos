## About
DOSBox Staging runs DOS games and programs on an emulated PC. It uses SDL 2 through
[sdl2-compat](#port-sdl2-compat). MT-32 and General MIDI music need ROMs or a SoundFont that you
supply.

## Flags
- `-DCMAKE_SKIP_RPATH=ON` — Upstream sets `$ORIGIN/lib`, which a system install does not have.
- `-DHAVE_PTHREAD_SETNAME_NP=1` — The check fails on musl, though the function is there, and threads
  would have no names.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Git=ON` — Keep `git rev-parse` from running in an unpacked archive.
- `-DIS_PRESET_USED=TRUE` — Silence the warning that no CMake preset is used.
- `-DUSE_SYSTEM_LIBS=ON` — Find opusfile through pkg-config, not as vcpkg's CMake package.

## Notes
Upstream installs its resources one level below the directory it searches, and the emulator aborts
at start without its shaders. `build.sh` moves them up; no switch does.

[libslirp](#port-libslirp) is loaded at run time, so no link shows it. Without it the emulated
network card has no network.

`StartupWMClass` must be the app_id, `org.dosbox_staging.dosbox_staging`.
