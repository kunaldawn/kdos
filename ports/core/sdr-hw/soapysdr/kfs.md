## About

SoapySDR is a vendor-neutral C and C++ API for software-defined radio hardware. An API is the set
of functions a program calls to use a library, and vendor-neutral means it is not tied to one
maker's radios. A program written against it, such as [gnuradio](#port-gnuradio),
[gr-osmosdr](#port-gr-osmosdr), [sdrangel](#port-sdrangel), [sdrpp](#port-sdrpp),
[cubicsdr](#port-cubicsdr) or [rtl-433](#port-rtl-433), drives any radio that has a SoapySDR
module.

The modules are separate ports: [soapyrtlsdr](#port-soapyrtlsdr),
[soapyhackrf](#port-soapyhackrf), [soapyairspy](#port-soapyairspy),
[soapybladerf](#port-soapybladerf), and the LimeSDR one from [limesuite](#port-limesuite). Each
installs a shared object, a library file loaded while a program runs, into
`/usr/lib/SoapySDR/modules<ABI version>/`. The library loads it when a program asks for a device.
`SoapySDRUtil --find` and `--probe` list what it sees.

## Flags

- `-DCMAKE_INSTALL_LIBDIR=lib` — Installs into `/usr/lib`. The library compiles
  `<prefix>/<libdir>/SoapySDR/modules<ABI version>` into its module search path, and every module
  port installs there under `/usr/lib`. Without the flag, `GNUInstallDirs`, CMake's standard
  module for install directories, would choose `lib64` on a 64-bit host, and the library would
  look for its modules where none are.
- `-DENABLE_PYTHON2=OFF`, `-DENABLE_PYTHON3=OFF` — Builds neither the Python 2 nor the Python 3
  binding module, which would let a Python program call the library. Both are generated with
  SWIG, a tool that writes such bindings from C and C++ headers, and each is on by default
  whenever SWIG and its interpreter and headers are found.
- `-DENABLE_TESTS=OFF` — Builds no unit tests.
- `-DENABLE_DOCS=OFF` — Generates no Doxygen documentation, the API reference Doxygen makes from
  comments in the source. Upstream builds it whenever doxygen is found.
- `-DENABLE_LUAJIT=OFF` — Installs no LuaJIT bindings, which upstream installs whenever LuaJIT is
  found.
