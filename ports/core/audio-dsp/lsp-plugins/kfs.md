## About

Linux Studio Plugins is a collection of about two hundred audio plug-ins: equalisers,
compressors, limiters, gates, de-essers, crossovers, delays and analysers. A plug-in is an effect
that another program, called the host, loads and runs audio through.

On KDOS they are what [easyeffects](#port-easyeffects) runs most of its effects through. It loads
them as LV2 plug-ins with [lilv](#port-lilv). Any LV2, LADSPA or CLAP host (Ardour, LMMS) can
load them too.

## Flags

- `FEATURES="lv2 ladspa clap"` — build the three plug-in formats a Linux host loads, and nothing
  else. Upstream's default adds the plug-ins' own X11 interfaces, a JACK and a PipeWire
  standalone program for each plug-in with a desktop entry apiece, VST 2 and VST 3 builds, a
  GStreamer element and the HTML manual. KDOS does without the interfaces because EasyEffects
  draws its own controls, and a host shows an LV2 plug-in without an interface as a generic list
  of its parameters.
- `PREFIX=/usr` — With `LIBDIR=/usr/lib`: install under `/usr`, with the plug-ins in
  `/usr/lib/lv2`, `/usr/lib/ladspa` and `/usr/lib/clap`, where hosts search. Upstream's default
  prefix is `/usr/local`.

## Notes

The port depends on [cairo](#port-cairo), a drawing library, and builds in `42_graphics`, even
though no interface is built. The plug-in framework builds its cairo canvas on Linux whatever
`FEATURES` names, because the LV2 inline display draws through it.

The source must be the release's `-src-` tarball. It carries every `lsp-*` module the build needs
under `modules/`. A checkout of the repository does not, and upstream's `make fetch` would
download them, which the build cannot.
