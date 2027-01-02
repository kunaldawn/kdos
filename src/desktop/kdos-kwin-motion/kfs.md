## About

`kdos-kwin-motion` is the window motion of Phosphor mode: three KWin effects in JavaScript that
[Window motion](../../../docs/kdos/04-programs/kwin.md#window-motion) describes. `kdos phosphor` turns
them on and off. The collapse of the whole screen belongs to `kdos_crt`, in the [kwin](#port-kwin) port,
because a JavaScript effect draws only windows.

## Notes

- **A KWin release can stop the motion without an error you see.** The effects use
  `addFragmentShader()`, the window grabs and the uniforms KWin sets on a window shader (`modulation`,
  `saturation`, the colour-management block). After a change there, windows open without the motion, and
  KWin's log holds a script error.
- **They must not load on a software renderer.** KWin refuses them only when its device says that it is
  software, which Mesa's `kms_swrast` may not. So `kdos phosphor on` loads them after `kdos_crt`, which
  checks the renderer's name. To see them, use `make run-hw` or the rig's `--gl`.
- **Take every duration from `animationTime()`**, so that reduced motion turns it off. The 30 seconds
  that `kdos_quit` holds the desktop are not motion and do not follow it.
- **A shader must decode to nits and encode again**, or an HDR or night-light screen shows the wrong
  colours.
