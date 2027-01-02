## About
[INDI]{.idx} drives telescopes, cameras, focusers and filter wheels. `indiserver` starts a driver for each
device and serves them on TCP port 7624, where [KStars](#port-kstars) connects. Simulators of every
kind of device are in the package. The drivers of INDI's third-party repository are not.

## Flags
- `-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0"` — Cancels the `-g` that the build adds itself.
- `-D FIX_WARNINGS=OFF` — Upstream turns warnings into errors.
- `-D UDEVRULES_INSTALL_DIR=/usr/lib/udev/rules.d` — Where the device rules go; otherwise pkg-config is asked.
- `-D INDI_BUILD_XISF=OFF` — No XISF pictures; they are written as FITS.
- `-D INDI_SYSTEM_JSONLIB=ON`, `-D INDI_SYSTEM_HIDAPILIB=ON` — The ports, not the copies in the source.
- `-D INDI_BUILD_QT_CLIENT=OFF` — KStars uses the C++ client library.

## Notes
- **`indiserver` has no password.** It accepts every connection, and only the firewall keeps the port
  closed to other machines.
- **The device rules are the recipe's.** Upstream's open every FTDI, CP210x and Microchip device to
  every account; these give the drivers' devices to `dialout`. Keyboards use Microchip's vendor number
  too, so that rule lists product numbers: a new driver for such a device needs its number added.
- **The camera simulator draws no stars**, because `gsc` is not a port. You cannot try focusing or
  plate solving on it.
