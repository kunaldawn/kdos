## About
[SatDump]{.idx} turns the radio signals of weather and science satellites into images. It works live
from a radio or from a recording. `satdump-ui` is the program with a window, and `satdump` is the
command. Each satellite family and radio is a plugin under `/usr/lib/satdump/plugins`.

## Flags
- `-Wno-template-body`, `-DSOL_NO_LUA_HPP=1` — Let the bundled sol2 compile, and keep it on the
  bundled Lua, not [lua](#port-lua).
- `-DPLUGINS_ALL=ON` — Build every satellite decoder.
- `-DPLUGIN_RTLSDR_SDR_SUPPORT=ON` — Like the other radio switches set `ON`, builds one radio's
  plugin.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Armadillo=ON` — Do not use Armadillo, which is not a port.

## Patches
- `satdump-app-id.patch` — Names the window `satdump`, to match `StartupWMClass` in the desktop
  entry.
- `satdump-dvb-generic.patch` — Builds the DVB plugin a second time for processors without SSE4.1,
  where the first refuses to load.
- `satdump-ctime.patch` — Includes `<ctime>`, which declares `time_t`.
- `satdump-calibration-constants.patch` — Turns the macros `c1`, `c2` and `e_num` into constants.
  They break names in the headers of [libvolk](#port-libvolk).

## Notes
A radio switch set to `ON` does not promise the plugin. When its library is missing, the configure
step only prints a message. The checks at the end of `build.sh` catch that for most radios, so add
one for each new radio.

Upstream's desktop entry names its icon by full path and its window by the title, so `build.sh`
writes its own.
