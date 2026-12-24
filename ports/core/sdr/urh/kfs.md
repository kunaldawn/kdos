## About

Universal Radio Hacker (URH) is a tool for studying wireless protocols. It records, demodulates,
decodes and replays them: it captures a signal from a software-defined radio or a file, turns it
into bits, and helps you work out the protocol inside them. A software-defined radio is one in
which the computer does the tuning and decoding in software.

URH is a Python program on PyQt6 ([python3-pyqt6](#port-python3-pyqt6)). Its signal processing is
in Cython extensions, which are compiled modules that Python loads. It also has one native
extension per radio family, built against that radio's own library: [airspy](#port-airspy),
[bladerf](#port-bladerf), [hackrf](#port-hackrf), [rtl-sdr](#port-rtl-sdr),
[limesuite](#port-limesuite), [libiio](#port-libiio) for the PlutoSDR and [uhd](#port-uhd) for
USRP radios.

## Flags

- `--with-airspy` — and `--with-bladerf`, `--with-hackrf`, `--with-rtlsdr`, `--with-limesdr`,
  `--with-plutosdr`, `--with-usrp`: build the native extension for each of these radios
  unconditionally. Without a switch, `setup.py` (`ExtensionHelper.py`) compiles a small probe
  program against the radio's library and quietly skips the extension when the probe fails. A
  library missing at build time would then leave a radio out of the package. `ExtensionHelper.py`
  reads these switches from `setup.py`'s own command line and removes them before setuptools sees
  the rest, which is why they are given to `setup.py bdist_wheel` directly.
- `--without-sdrplay` — no SDRplay extension. It links SDRplay's `mirsdrapi-rsp` library, which
  is proprietary and is not a port.

## Patches

- `app-id.patch` — In `src/urh/main.py`, calls `app.setDesktopFileName("urh")` right after the `QApplication` is made, so that the window's app id is `urh`. Qt's Wayland plugin takes the app id from the desktop file name. When that is empty, it uses the base name of the running executable, which for a Python program is the interpreter, `python3`. With the patch the app id matches the name of the desktop entry the recipe writes, and the panel can match the window to it (see [`kdos appid`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-appid)).

## Notes

`build.sh` first builds a wheel, Python's package archive, and then installs it with
`pip --no-deps --no-index --no-build-isolation`. With those options pip neither reaches the
network nor resolves anything: every Python dependency is a port in `depends`.

The last lines of `build.sh` check that each of the seven radio extensions (`airspy`, `bladerf`,
`hackrf`, `rtlsdr`, `limesdr`, `plutosdr`, `usrp`) landed under `urh/dev/native/lib` in
site-packages. The build then fails instead of packaging a URH that cannot open one of those
radios.

Upstream installs no desktop entry, the file that lists a program in the application menu, and
no PNG icons. `build.sh` writes `urh.desktop`. It also rasterises `data/icons/appicon.svg` to 48,
64, 128 and 256 pixel PNGs with `rsvg-convert` from [librsvg](#port-librsvg), and installs them
beside upstream's 512 pixel `appicon.png`.
