## About
rtl_433 receives and decodes short radio messages from weather stations, tyre pressure monitors,
door sensors, remote controls and meters. It reads an RTL-SDR stick, or any radio with a
[soapysdr](#port-soapysdr) module. It prints what it decodes, or sends it on as JSON, MQTT or
InfluxDB data. Example settings are in `/etc/rtl_433/`.

## Flags
- `-DENABLE_SOAPYSDR=ON`, `-DENABLE_OPENSSL=ON` — Stop when the library is missing. The default,
  `AUTO`, leaves the feature out.

## Patches
- `proflame2-bound.patch` — Stops the Proflame 2 decoder after seven frames, the size of its buffer.
  Without it a longer message writes past the end.
