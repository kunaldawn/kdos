## About
Celestia is a 3D space simulator: you fly from the planets out to the galaxies at any date. The port
builds the full Qt interface, `celestia-qt6`, and a light one, `celestia-sdl`. What they draw comes
from [celestia-content](#port-celestia-content).

## Flags
- `-D ENABLE_QT6=ON`, `-D ENABLE_SDL=ON` — Upstream builds neither interface unless asked.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LuaJIT=ON` — Links [lua](#port-lua), and not LuaJIT when that is installed.
- `-D ENABLE_FFMPEG=ON`, `-D ENABLE_LIBAVIF=ON`, `-D ENABLE_MINIAUDIO=ON`, `-D ENABLE_SPICE=ON` — Video
  capture, AVIF textures, sound, and NASA's SPICE trajectories, all off upstream.

## Notes
- **Submodules.** GitHub's archive has none. A bump of `_commit` must move `_imgui` and `_miniaudio` to
  the commits the new tree pins.
- **App ids.** The entries keep upstream's file names, which are also the app ids `app-id.patch` sets.
  Under another name a window loses its icon.
- **`Path=` in the SDL entry.** `celestia-sdl` reads `celestia.cfg` from the working directory. Started
  anywhere else, it stops with "Error reading configuration file".
- **The script type.** Upstream's entry claims `application/x-celestia-script` and defines it nowhere,
  so the recipe installs the definition.
