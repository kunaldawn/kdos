## About

JS8Call is a program for typing messages to other stations over HF amateur radio, the shortwave
bands, when signals are weak. Its mode is conversational and built on the FT8 modulation. It
offers directed messages, store-and-forward relays and a heartbeat network. This port builds
the JS8Call-improved continuation against Qt 6, and it keys the radio through
[hamlib](#port-hamlib).

## Flags

- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — Find Boost through the `BoostConfig.cmake` file that
  [boost](#port-boost) installs, instead of CMake's own FindBoost module, which policy CMP0167
  retires. A CMake policy is a switch that selects between an older and a newer behaviour. The
  top-level `CMakeLists.txt`, the only one the build reads, already sets this policy to NEW
  whenever the running CMake knows it, so the preset repeats what the project asks for.
- `-DGIT_EXECUTABLE=GIT_EXECUTABLE-NOTFOUND` — Preset the cache entry that
  `find_program(GIT_EXECUTABLE git)` fills to a not-found value. The preset does not hide a
  `git` that is on `PATH`: `find_program` searches again for a variable whose value ends in
  `-NOTFOUND`. With no git found, the configure sets the build's revision string to `nogit`.
  With git found, it runs `git rev-parse --short HEAD` in the source directory. That command
  fails because the release archive has no `.git`, and the revision string is left empty.

## Patches

- `no-update-check.patch` — In `JS8_UI/Configuration.cpp`, make the `CheckForUpdates` setting default to false. Without the patch JS8Call asks GitHub for a newer release at every start. The check box on the settings page still turns the check on.

## Notes

Upstream's CMake has no install rules. The changelog and copyright rules in `resources/debian`
belong to a directory the top-level `CMakeLists.txt` never adds. `build.sh` therefore runs no
install step and installs these by hand:

- the `JS8Call` binary, as lower-case `js8call`;
- the icon PNG;
- two icon sizes rasterised from the SVG artwork;
- a desktop entry.

Qt's Wayland app id is the executable's name when no organisation domain or desktop file name is
set, so the entry's `StartupWMClass`, the key the desktop uses to match a window to its entry,
is `js8call`.
