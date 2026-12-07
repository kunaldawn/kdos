## About

Linux Studio Plugins is a collection of about two hundred audio plug-ins: equalisers,
compressors, limiters, gates, de-essers, crossovers, delays and analysers. On KDOS they are what
[easyeffects](#port-easyeffects) runs most of its effects through, as LV2 plug-ins it loads with
[lilv](#port-lilv), and any LV2, LADSPA or CLAP host (Ardour, LMMS) can load them too.

## Flags

- `FEATURES="lv2 ladspa clap"` — the three plug-in formats a Linux host loads, and nothing else.
  Upstream's default adds the plug-ins' own X11 interfaces, a JACK and a PipeWire standalone
  program for each plug-in with a desktop entry apiece, VST 2 and VST 3 builds, a GStreamer
  element and the HTML manual. EasyEffects draws its own controls, and a host shows an LV2
  plug-in without an interface as a generic list of its parameters.
- `PREFIX=/usr` — With `LIBDIR=/usr/lib`: install under `/usr`, with the plug-ins in
  `/usr/lib/lv2`, `/usr/lib/ladspa` and `/usr/lib/clap`, where hosts search; upstream's default
  prefix is `/usr/local`.

## Notes

The plug-in framework builds its cairo canvas on Linux whatever `FEATURES` names, since the LV2
inline display draws through it, so the port depends on [cairo](#port-cairo) and builds in
`42_graphics`.

The release's `-src-` tarball carries every `lsp-*` module the build needs under `modules/`; a
checkout of the repository does not, and `make fetch` would download them, which the build
cannot.
