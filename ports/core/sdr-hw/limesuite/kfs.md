## About

LimeSuite is the driver library for LimeSDR boards, a family of software-defined radios. A program
uses it to control one of them and exchange samples with it. This port installs:

- `libLimeSuite` and its headers;
- the command-line utility `LimeUtil`;
- `LimeQuickTest`, the board self-test;
- the SoapySDR module `libLMS7Support.so`, which lets a program written for
  [soapysdr](#port-soapysdr) use the board.

The wxWidgets control panel built from the same tarball is the port
[limesuite-gui](#port-limesuite-gui).

## Flags

- `-DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON` — Makes CMake's search for the FLTK toolkit fail, so
  `LimeQuickTest` is built as a command-line program. `QuickTest/CMakeLists.txt` turns on its
  FLTK window whenever `find_package(FLTK)` succeeds, and no option controls that, so the result
  would otherwise depend on whether [fltk](#port-fltk) happens to be in the tree. With it present
  and this flag gone the build stops on `cairo.h`: `FL/Fl.H` includes it, and the include
  directory CMake's `FindFLTK` reports does not reach it.
- `-DENABLE_SIMD_FLAGS=none` — Adds no compiler options for SIMD, the processor instructions that
  work on several values at once. Upstream's default is `native`, which tunes the code to the
  build machine, and with a `/usr` prefix on x86 it is `SSE3`, which adds `-msse3` and
  `-mfpmath=both` among others.
- `-DCMAKE_INSTALL_LIBDIR=lib` — Places the SoapySDR module under `lib`. The module's directory
  comes from SoapySDR's `GNUInstallDirs`, CMake's standard module for install directories, not
  from `LIB_SUFFIX`.
- `-DENABLE_GUI=OFF` — Leaves the control panel out. It belongs to
  [limesuite-gui](#port-limesuite-gui).
