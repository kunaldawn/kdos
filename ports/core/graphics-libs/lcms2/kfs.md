## About

Little CMS converts colours between devices by their ICC profiles. [ffmpeg](#port-ffmpeg),
[imagemagick](#port-imagemagick) and [gst-plugins-bad](#port-gst-plugins-bad) are among the many
ports that link it. Its `jpgicc` and `tificc` apply a profile to an image file.

## Notes

`--with-jpeg`, `--with-tiff` and `--with-zlib` only mean "try": configure drops a missing library
silently, and `jpgicc` or `tificc` with it. So `build.sh` looks for the three in the generated
`Makefile` and stops when one is missing.
