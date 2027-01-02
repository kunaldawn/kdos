## About
[CubicSDR]{.idx} is a software-defined radio receiver with a spectrum and a waterfall. It tunes any
device that [soapysdr](#port-soapysdr) has a module for, and plays AM, FM, SSB and other analogue
modes.

## Flags
- `-DUSE_HAMLIB=ON` — Control a transceiver through [hamlib](#port-hamlib), which is off by default.
- `-DUSE_SYSTEM_RTAUDIO=OFF` — Use the copy in the source. The [rtaudio](#port-rtaudio) port reports
  errors in a way that CubicSDR cannot read.
- `-DENABLE_DIGITAL_LAB=OFF` — Leave out testing features.

## Notes
Upstream's desktop entry names its icon by full path, which the panel does not find. `build.sh`
writes its own, and `StartupWMClass` must stay `CubicSDR`, the program's name.
