## About
SoapySDR lets one program work with radios from many makers. Each radio has a module, such as
[soapyrtlsdr](#port-soapyrtlsdr) or [soapyhackrf](#port-soapyhackrf). `SoapySDRUtil --find` lists
the radios it sees.

## Flags
- `-DENABLE_PYTHON2=OFF`, `-DENABLE_PYTHON3=OFF`, `-DENABLE_LUAJIT=OFF` — Each would be built when
  the tree happens to hold what it needs.

## Notes
Keep `-DCMAKE_INSTALL_LIBDIR=lib`. The library looks for its modules under that directory, and every
module port installs to `/usr/lib/SoapySDR`.
