## About

cxx-rust-cssparser reads CSS style sheets for C++ programs, through Mozilla's `cssparser` and Servo's
`selectors`. [union](#port-union), the style engine plasma-workspace requires, reads its styles with
it.

## Flags

- `-D BUILD_DOCS=OFF` — no QDoc pages, which are on upstream and need Qt; the port is built before
  Qt.

## Notes

Unpack the vendor bundle into `rust/`, as `vendordir` says. [corrosion](#port-corrosion) runs cargo
there, and cargo looks for its configuration upwards from that directory.

The crates are linked into the library, so their licences belong in `license`. Read them again when
the bundle changes.

`cxx-rust-cssparser-parse`, installed with the library, prints what it parsed from a CSS file. It is
the quickest check.
