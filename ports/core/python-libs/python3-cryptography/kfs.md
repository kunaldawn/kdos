## About
[cryptography]{.idx} gives Python programs encryption, keys and certificates. Its core is Rust and uses
the [openssl](#port-openssl) port.

## Notes
The crate is in `src/rust`, as `vendordir` says, but unpack the bundle at the top of the source. cargo
runs there and looks for its configuration upwards, never beside the manifest; placed wrongly, every
crate is reported missing.
