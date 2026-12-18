## About
[bcrypt]{.idx} is the bcrypt password hash for Python. A program uses it to store a password as
a value it can check later, without keeping the password itself. It is implemented in Rust and
built with setuptools and [python3-setuptools-rust](#port-python3-setuptools-rust) from the
vendor bundle, an archive beside the recipe that holds the Rust packages (crates) the build
needs. [spyder](#port-spyder) depends on it.

## Notes
The manifest of the Rust crate is `src/_bcrypt/Cargo.toml`, the `path` in the package's
`[[tool.setuptools-rust.ext-modules]]`, with its own `Cargo.lock` beside it. The recipe's
`vendordir = src/_bcrypt` therefore makes `ports/fetch` vendor there.

`build.sh` unpacks the bundle at the top of the tree. That is where pip, and through it
setuptools-rust, runs cargo, the Rust build tool. Cargo walks up from that directory to find its
configuration, so it finds the bundle's `.cargo/config.toml`. See
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
