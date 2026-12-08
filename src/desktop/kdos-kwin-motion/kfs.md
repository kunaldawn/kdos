## About

`kdos-kwin-motion` is the motion of Phosphor mode, KDOS's optional look that makes the screen
look like an old CRT monitor. It moves windows the way the KDOS boot splash moves the screen.

The port holds three effects for KWin, the program that draws and animates Plasma's windows. Each
effect is written in JavaScript and is a KWin/Effect package under `/usr/share/kwin/effects/`.

- `kdos_unfold` opens a window out of a hairline across its middle. It closes a window by folding
  it to a line and pinching the line to a dot. It sits in the window open/close category beside
  Scale, Fade and Glide. It takes each window's open and close grabs, which are KWin's way of
  letting one effect claim a window's animation. Whichever of those other effects is left on
  therefore steps aside instead of animating the same window twice.
- `kdos_login` replaces KWin's `login` effect. When KSplash's window closes, the desktop opens out
  of a line across the splash, with a hot seam on the edge of the opening, instead of a fade.
- `kdos_quit` replaces KWin's `sessionquit` effect. While the session quits, each window it closes
  folds away, and the desktop window is held on screen until KWin exits.

All three are off by default. `kdos phosphor` switches them on and off together. It also turns the
stock `login` and `sessionquit` effects off while Phosphor mode is on.

The collapse of the whole screen at lock and logout is not in this port. A JavaScript effect draws
only windows, so that motion belongs to the `kdos_crt` effect that [kwin](#port-kwin) carries.

The port is KDOS's own data with no upstream source. `build.sh` configures `CMakeLists.txt` with
extra-cmake-modules and KPackage. The install step puts each package directory in place and copies
the one fold shader into both effects that use it. A shader is a small program the graphics card
runs to work out the colour of each pixel.

## Notes

**What the effects depend on.** The effects have no tie to KWin's C++ interface, so a KWin release
does not rebuild or break them. What they rely on is the interface KWin gives to scripted effects:

- `addFragmentShader()`;
- `ShaderUniform` animations;
- the open and close grab roles;
- the uniforms KWin sets on a window shader (`modulation`, `saturation`, the colour-management
  block).

A uniform is a value handed to a shader from outside. A change in that interface shows as a script
error in KWin's log and a window that opens without the motion, never as a window that fails to
open.

**How long the motion takes.** Every duration goes through `animationTime()`. The
`AnimationDurationFactor` setting in `kdeglobals` therefore scales it, and `0` turns the motion
off. The desktop hold in `kdos_quit` is not motion and keeps its 30 seconds.

**Where the effects load.** KWin gives a scripted effect `animationsSupported()` as its
`supported()` answer. That answer is false when KWin's EGL device reports itself as software,
which means the processor is drawing the screen in place of a graphics card. A software device
that does not say so, as Mesa's `kms_swrast` may not, would load the effects. For that reason
`kdos phosphor on` switches them on only after `kdos_crt` has loaded. `kdos_crt` also refuses
llvmpipe, softpipe and Software Rasterizer by the renderer's name. The effects are seen only with
GPU rendering: `make run-hw` or the rig's `--gl`.

**Colour.** Each shader works in KWin's colour-managed space. It decodes the window to nits, a
unit of brightness, and encodes it again for the output. The beam's light is therefore the
output's own white, and an HDR or night-light output draws it correctly.
