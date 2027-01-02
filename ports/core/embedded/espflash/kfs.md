## About

espflash writes programs into ESP32-family boards over USB and shows their serial output. It does not
know the ESP8266; [python3-esptool](#port-python3-esptool) flashes that.

## Flags

- `--bin espflash` — leaves out `cargo-espflash` and upstream's own maintenance tool.

## Notes

The stubs, bootloaders and ROM files inside the program are code for the chip, carried as upstream
publishes them; see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
