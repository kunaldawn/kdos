## About

An RNode is a small radio that sends data over LoRa, a long-range, low-power radio technique.
Firmware is the program that runs inside such a device. rnode-firmware is the set of firmware
images that RNode radios run, one per supported board, as upstream publishes them for each
release.

Nothing in this package runs on your computer. The images are code for the radio's ESP32 or nRF52
processor, which makes them one of the exempt classes of
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

They are here so that `rnodeconf`, from [python3-rns](#port-python3-rns), can flash and update an
RNode with no network. To flash a device is to write new firmware into it. How `rnodeconf` does
it depends on the processor:

- For an ESP32 board, it unpacks the board's archive and flashes it with the `esptool.py` packed
  inside.
- For an nRF52, it runs `adafruit-nrfutil`, which is why
  [python3-adafruit-nrfutil](#port-python3-adafruit-nrfutil) is a dependency.

## Notes

The images are installed under `/usr/share/rnode-firmware/<version>/`, beside the release's
`release.json`. They carry the names `rnodeconf` asks for: each board's
`rnode_firmware_<board>.zip`, and `console_image.bin`.

The recipe saves every download under a name that carries the version, and `build.sh` gives each
file its upstream name back as it installs it.

For each image, `build.sh` also writes `<file>.version`. That file holds `<version> <sha256>` as
read from `release.json`. It is the record `rnodeconf` otherwise writes from the `release.json`
it downloads, so `rnodeconf` checks each image against the hash upstream published for it. A hash
here is a short fingerprint of a file's contents, which changes if the file does.

`/usr/share/rnode-firmware/version` names the version the package carries.

`rnodeconf` keeps its images in `~/.config/rnodeconf/update/<version>/` and downloads whatever is
missing there. The port installs a script, `rnodeconf-local`, that fills that directory from the
package first.

The script links each packaged file into that directory. These are links, not copies, so the
cache follows the package when it is upgraded.

The one exception is `console_image.bin`, which the script copies. `rnodeconf` unpacks an ESP32
board's archive into that same directory, and most archives carry a `console_image.bin` of their
own. Unpacking onto a link would write through it to the root-owned packaged file and fail.

The script then runs `rnodeconf --nocheck --fw-version <version>` with the arguments it was given:

- `--nocheck` turns off the online check for a newer release.
- `--fw-version` names the packaged version.

With both set, flashing and updating reach no network.
