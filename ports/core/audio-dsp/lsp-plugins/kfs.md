## About

Linux Studio Plugins is a collection of about two hundred audio plug-ins: equalisers, compressors,
limiters, gates, delays and analysers. [easyeffects](#port-easyeffects) runs most of its effects
through them, as LV2 plug-ins. Any other LV2, LADSPA or CLAP host can load them too.

## Flags

- `FEATURES="lv2 ladspa clap"` — build these three plug-in formats only; the default adds X11
  interfaces, a standalone program with a desktop entry for each plug-in, VST and a GStreamer
  element.
- `PREFIX=/usr` — the default is `/usr/local`.

## Notes

- [cairo](#port-cairo) is needed although no interface is built: the framework draws the LV2 inline
  display through it.
- The source must be the release's `-src-` tarball. Any other lacks the modules under `modules/`,
  and the build cannot download them.
