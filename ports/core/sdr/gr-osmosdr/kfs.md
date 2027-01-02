## About
[gr-osmosdr]{.idx} gives GNU Radio one source block and one sink block for many kinds of radio. A
short device string, such as `rtl=0` or `hackrf=0`, picks the radio. [gqrx](#port-gqrx) reaches its
hardware this way. The port also installs `osmocom_fft` and the other `osmocom_*` tools.

## Flags
- `-DENABLE_DEFAULT=OFF` — Build only the devices named `ON`, and stop when a library for one is
  missing. The default leaves that device out.
- `-DENABLE_FREESRP=OFF`, `-DENABLE_XTRX=OFF` — Their libraries are not ports.
- `-DPYTHON_INCLUDE_DIR`, `-DPYTHON_LIBRARY`, `-Dpybind11_DIR` — Give Python's own paths, so that
  CMake does not search.
