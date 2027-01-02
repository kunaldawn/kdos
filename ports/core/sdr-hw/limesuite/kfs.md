## About
LimeSuite is the driver library for LimeSDR radios, with the commands `LimeUtil` and `LimeQuickTest`
and a module for [soapysdr](#port-soapysdr). Its control panel is the port
[limesuite-gui](#port-limesuite-gui).

## Flags
- `-DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON` — Without it `LimeQuickTest` uses [fltk](#port-fltk) when
  the tree has it, and the build stops on `cairo.h`.
- `-DENABLE_SIMD_FLAGS=none` — The default fits the build machine's processor.
- `-DCMAKE_INSTALL_LIBDIR=lib` — Places the SoapySDR module, which ignores `LIB_SUFFIX`.
