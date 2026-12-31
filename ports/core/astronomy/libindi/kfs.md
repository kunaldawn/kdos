## About
[INDI]{.idx} is how astronomy programs run a telescope, a camera, a focuser or a filter wheel. A
*driver* is a program that knows one family of devices. `indiserver` starts the drivers you name and
serves them on TCP port 7624, so the program that uses them can be on another machine.
[KStars](#port-kstars) is the client in the tree.

The port installs the server, the client and driver libraries, the drivers of the main INDI source
tree, and simulators of each kind of device (`indi_simulator_telescope`, `indi_simulator_ccd` and
others), which need no hardware. The drivers INDI keeps in its third-party repository, for ZWO, QHY
and most other makers' cameras, are not in it.

## Flags
- `-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0"` — Compiles without debugging information. The build adds
  `-g` to the flags itself, and `-g0`, which comes later on the command line, turns it off again.
- `-D FIX_WARNINGS=OFF` — Leaves compiler warnings as warnings. Upstream turns each into an error, so a
  newer compiler would stop the build.
- `-D UDEVRULES_INSTALL_DIR=/usr/lib/udev/rules.d` — Where the rules go that let the person at the
  machine open these devices. The build looks for the directory through pkg-config otherwise.
- `-D INDI_BUILD_XISF=OFF` — Leaves out PixInsight's XISF picture format, whose library, libXISF, is
  not a port. Pictures are written as FITS.
- `-D INDI_SYSTEM_JSONLIB=ON` — Uses [nlohmann-json](#port-nlohmann-json) instead of the copy in the
  source.
- `-D INDI_SYSTEM_HIDAPILIB=ON` — Uses [hidapi](#port-hidapi) instead of the copy in the source.
- `-D INDI_BUILD_QT_CLIENT=OFF` — Builds no second client library over Qt. KStars uses the C++ one.

## Notes
- **Nothing starts the server at boot.** KStars starts one for the devices you pick, and
  `indiserver indi_simulator_telescope indi_simulator_ccd` starts one by hand.
- **`indiserver` accepts every connection to its port**, with no password. The firewall keeps the
  port closed to other machines until you open it.
- **The device permissions are the recipe's own.** Upstream's rules open every FTDI, Prolific, CP210x
  and Microchip USB device to every account on the machine. The recipe's give the drivers' HID and
  USB devices to the `dialout` group, which owns the serial ports already. Microchip's vendor
  number, `04d8`, is on keyboards and other people's devices too, so that rule names the product
  number of each device a driver opens; a new driver for such a device needs its number added.
- **One upstream rule file stays**, `80-dbk21-camera.rules`. It hands two cameras of The Imaging Source
  to the kernel's `uvcvideo` driver and grants nobody access.
- **The camera simulator draws no stars.** It asks a program named `gsc` for the stars of the Guide
  Star Catalogue, and that program is not a port. Its pictures hold noise and nothing else, so
  focusing and plate solving cannot be tried on them.
