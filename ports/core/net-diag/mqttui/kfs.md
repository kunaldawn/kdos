## About

[mqttui]{.idx} is a terminal program for watching an MQTT broker. MQTT is a messaging protocol in
which programs publish messages under named topics and a central server, the broker, passes each
message on to whoever has subscribed to its topic. mqttui subscribes to a broker and shows the
topic tree in the terminal, with each topic's payloads as they arrive.

Its subcommands also publish, log topics to standard output, read one value for a script
(`read-one`) and clean retained topics. Where `mosquitto_sub` prints a stream of messages, mqttui
shows the topic tree they belong to.

## Notes

mqttui is written in Rust, and its dependencies, which Rust calls crates, come from the vendor
bundle `mqttui-vendor-<version>.tar.xz`. The bundle is pinned with its own `sha256 =` line in the
recipe and unpacked at the top of the source tree. cargo, Rust's build tool, then builds
`--frozen --offline` from it (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

Its TLS, the encryption that protects a network connection, goes through rustls with the default
AWS-LC provider. AWS-LC is a cryptography library, and the crate `aws-lc-sys` compiles a copy of
it into the binary. mqttui has no build feature that moves its TLS onto the system OpenSSL, so the
copy is listed in `/usr/share/kdos/bundled.txt`, which `kdos cve` reads; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
A vendor bundle that moves `aws-lc-sys` to another version changes mqttui's row there.

The manual pages are `mqttui.1` and one for each subcommand. The crate's `build.rs`, a script that
cargo runs as part of the build, generates them with `clap_mangen` into `target/manpages`, and
`build.sh` installs them from there. The shell completions that `build.rs` writes beside them, into
`target/completions`, are not installed.
