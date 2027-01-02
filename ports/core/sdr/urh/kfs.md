## About
Universal Radio Hacker is a tool for studying wireless protocols. It records a signal from a
software-defined radio or a file, turns it into bits, and helps you work out the protocol. It can
also send the signal again.

## Flags
- `--with-airspy`, `--with-bladerf`, `--with-hackrf`, `--with-rtlsdr`, `--with-limesdr`,
  `--with-plutosdr`, `--with-usrp` — Always build support for the radio. Without the switch,
  `setup.py` leaves it out silently when a test program fails.
- `--without-sdrplay` — Its library is closed and not a port.

## Patches
- `app-id.patch` — Names the window `urh`. Qt would name it `python3`, and the panel could not match
  it to its desktop entry.

## Notes
Give the `--with-` switches to `setup.py` itself. It reads them from its own command line, so they
do not work through pip.
