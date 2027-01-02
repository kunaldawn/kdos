## About
G'MIC-Qt shows [G'MIC](#port-gmic)'s filters, more than 600, with a live preview. It is built twice:
as the program `gmic_qt`, and as a [GIMP](#port-gimp) plug-in under Filters.

## Flags
- `-D GMIC_QT_HOST=$host` — `none` for the program, `gimp3` for the plug-in.
- `-D ENABLE_SYSTEM_GMIC=ON` — Link the gmic port's library, which must be the same version.
- `-Wl,-z,stack-size=8388608` — Give each thread 8 MiB of stack.

## Notes
**Keep the stack size.** musl gives a thread 128 KiB. Each filter runs in a thread, and many of them,
such as Bokeh, crash in that little.

**Keep the desktop entry's name, `fr.greyc.gmic_qt`.** It is the window's Wayland name. Under
upstream's file name the window has no icon.
