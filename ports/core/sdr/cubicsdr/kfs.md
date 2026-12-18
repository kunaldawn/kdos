## About

[CubicSDR]{.idx} is a software-defined radio receiver: a program that does the work of a radio
set in software, using the raw signal a receiver device hands to the computer. It draws a
spectrum (signal strength against frequency) and a waterfall (the spectrum scrolling over time)
with OpenGL.

It tunes any receiver [soapysdr](#port-soapysdr) has a module for. It demodulates AM, FM, SSB and
the other analogue modes, which means it recovers the sound from the radio signal, with
[liquid-dsp](#port-liquid-dsp), and plays the audio. Its interface is wxWidgets on GTK 3.

## Flags

- `-DUSE_HAMLIB=ON` — Builds the radio-control panel, which tunes a transceiver (a radio that
  both sends and receives) through [hamlib](#port-hamlib). Upstream leaves it off.
- `-DUSE_SYSTEM_RTAUDIO=OFF` — Builds the copy of RtAudio, an audio library, that CubicSDR
  carries. The tree's [rtaudio](#port-rtaudio) reports errors by return code, while CubicSDR
  catches the `RtAudioError` exception that older RtAudio releases throw.
- `-DUSE_AUDIO_PULSE=ON`, `-DUSE_AUDIO_JACK=OFF`, `-DUSE_AUDIO_ALSA=OFF`, `-DUSE_AUDIO_OSS=OFF` —
  Give that copy of RtAudio its PulseAudio backend and no other. On KDOS pipewire-pulse answers
  it. These are upstream's defaults for the bundled copy.
- `-DENABLE_DIGITAL_LAB=OFF` — Leaves out the "Digital Lab" testing features.
- `-DBUILD_DEB=OFF`, `-DBUNDLE_APP=OFF`, `-DCUSTOM_BUILD=OFF` — Turn off the Debian package and
  application bundle targets, and the custom-deploy optimisation and debugging options.

## Notes

A desktop entry is the `.desktop` file that lists a program in the application menu. Upstream's
entry names its icon by absolute path, which the panel does not resolve. `build.sh` therefore
installs `src/CubicSDR.png` into the hicolor icon theme and writes an entry that names the icon
as `CubicSDR`.

The entry also says which windows belong to it. wxGTK leaves the program name as `argv[0]`, the
name the program was started under, so the Wayland app id and the X11 class are both `CubicSDR`.
The entry's `StartupWMClass` names that value.

`build.sh` ends by checking that `/usr/bin/CubicSDR` is executable and that its font directory,
`/usr/share/cubicsdr/fonts`, is in the package.
