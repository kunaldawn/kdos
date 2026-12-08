## About

rtl_433 listens to low-power radio devices and shows what they send. It is a receiver and decoder
for the low-power radio traffic on the 433.92, 868, 315, 345 and 915 MHz ISM bands, which are
frequencies that devices may use without a licence. The devices are weather stations, tyre
pressure monitors, door and motion sensors, remote controls and utility meters. It has a decoder
for each device protocol it knows.

It reads samples, the raw signal as numbers, from an RTL-SDR stick directly, or from any other
radio with a module for [soapysdr](#port-soapysdr). It prints what it decodes, or sends it on as
JSON, MQTT or InfluxDB data. The example configuration files it ships land in `/etc/rtl_433/`.

## Flags

- `-DENABLE_RTLSDR=ON` — Builds the RTL-SDR input on [rtl-sdr](#port-rtl-sdr)'s `librtlsdr`, and
  makes configure fail if that library is not found. This is upstream's default.
- `-DENABLE_SOAPYSDR=ON` — Builds the SoapySDR input, so every radio with a SoapySDR module can
  feed rtl_433. Upstream's default is `AUTO`, which leaves the input out with only a status line
  when SoapySDR is not found. `ON` makes a missing SoapySDR a configure error.
- `-DENABLE_OPENSSL=ON` — Builds TLS, the encryption used for network connections, into the
  network outputs (for example `influxs://` and an MQTT connection with TLS options) with
  [openssl](#port-openssl). Upstream's default is `AUTO` again, and `ON` makes it a configure
  error when OpenSSL is missing.

## Patches

- `proflame2-bound.patch` — Bounds the frame loop of the Proflame 2 fireplace-remote decoder, `proflame2_mc()`, at seven frames. Its caller hands it a seven-byte buffer. Without the bound, the loop keeps decoding while the row holds more valid frames and writes each one to `out[f]` past the end of that buffer. The decoder accepts only a seven-frame result, so stopping at seven changes no decoded message.

## Notes

rtl_433 links [libusb](#port-libusb) itself whenever CMake finds it, and uses it to print
readable USB error messages. That is why libusb is in `depends` in its own right, and does not
only arrive through rtl-sdr.
