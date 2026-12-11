## About
[gr-osmosdr]{.idx} lets one program work with many kinds of radio hardware. It is one GNU Radio
source block and one sink block (a source brings a signal in, a sink sends one out) that front
those radios behind a single device string, such as `rtl=0` or `hackrf=0`. A program written
against it opens whichever radio is plugged in without code of its own for each.

In KDOS it is how [gqrx](#port-gqrx) reaches a radio, and it installs `osmocom_fft` and the
other `osmocom_*` tools.

## Flags
- `-DENABLE_DEFAULT=OFF` — starts from no device support, so that each wanted device is then
  named `ON`. The build uses GNU Radio's component machinery, so a device named `ON` whose
  library is missing is a configure error. Without that, it would be a device the string parser
  silently does not know.
- `-DENABLE_RTL=ON` — and the other devices named `ON`: these turn on each kind of device
  support by name. They are RTL-SDR dongles and an `rtl_tcp` server, HackRF, bladeRF, Airspy and
  Airspy HF+, and MiriSDR, RFSPACE and Red Pitaya receivers. The list also covers anything
  SoapySDR drives, IQ files (recordings of a raw radio signal), and Ettus radios through GNU
  Radio's gr-uhd. The FUNcube Dongle comes through [gr-funcube](#port-gr-funcube), and I/Q imbalance
  correction through [gr-iqbal](#port-gr-iqbal). Each library is a port in `depends`.
- `-DENABLE_FREESRP=OFF` — with `-DENABLE_XTRX=OFF`: builds no FreeSRP or XTRX support. Their
  libraries, libfreesrp and libxtrx, are not ports.
- `-DENABLE_NONFREE=OFF` — stops configure from ever looking for the SDRplay API, a closed
  library and the one component upstream marks nonfree. This is upstream's default, and the
  recipe states it explicitly.
- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — makes `find_package(Boost)` read [Boost](#port-boost)'s
  own CMake package, which knows Boost.System is header-only. The old `FindBoost` module looks
  for a `libboost_system` library.
- `-DPYTHON_INCLUDE_DIR` — with `-DPYTHON_LIBRARY`: give Python's header directory and shared
  library, as `sysconfig` reports them for `/usr/bin/python3`. CMake's `FindPythonLibs` runs
  twice. One run is through `GrPython.cmake`, which [GNU Radio](#port-gnuradio)'s CMake package
  includes and which asks for the interpreter's exact version. The other is through the
  configure's own `find_package(PythonLibs 3)`. With both cache variables set, each run takes
  these paths instead of searching for them.
- `-Dpybind11_DIR` — gives the CMake package directory of
  [python3-pybind11](#port-python3-pybind11), for the `osmosdr` Python module.

## Notes
The last two lines of `build.sh` stop the build when `libgnuradio-osmosdr.so` or `osmocom_fft` is
missing from the package.
