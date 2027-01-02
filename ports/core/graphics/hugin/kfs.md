## About
[Hugin]{.idx} stitches overlapping photographs into panoramas and aligns bracketed shots for
exposure fusion. Every step is a command too, such as `cpfind` and `nona`.

## Flags
- `-DBUILD_WITH_EGL=ON` — Matches the GL canvas of [wxwidgets](#port-wxwidgets).
- `-DBUILD_HSI=ON` — The Python modules the Actions menu runs.
- `-DCMAKE_DISABLE_FIND_PACKAGE_FLANN=ON` — FLANN is not a port; the bundled copy is used.
- `-DGZIP:STRING='gzip;-n'` — Manual pages without a time stamp, so builds reproduce.

## Notes
- **`USE_GDKBACKEND_X11` stays off.** Turned on, the program forces itself onto Xwayland.
- [digikam](#port-digikam)'s panorama and exposure blending tools run this port's commands and
  [enblend-enfuse](#port-enblend-enfuse)'s.
