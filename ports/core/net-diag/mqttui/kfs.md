## About
A terminal program that shows an MQTT broker's topics as a tree. It can also publish, log, and read one
value for a script.

## Notes
The program carries its own AWS-LC, through the crate `aws-lc-sys`. When a new bundle moves that crate,
change mqttui's row in `/usr/share/kdos/bundled.txt`, which `kdos cve` reads; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
