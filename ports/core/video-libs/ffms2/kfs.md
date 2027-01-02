## About

FFmpegSource opens a video through [ffmpeg](#port-ffmpeg) and returns any frame by its number, which
it makes exact by indexing the file first. [siril](#port-siril) reads films of planets and the Moon
through it.

## Notes

`configure` turns the AviSynth plugin on for `--disable-avisynth` as well as for
`--enable-avisynth`. Its headers are not a port, so the recipe names neither.
