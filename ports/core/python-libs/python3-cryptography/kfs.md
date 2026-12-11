## About
[cryptography]{.idx} is the Python package of cryptographic recipes and primitives (Fernet,
X.509, the hazmat layer). Python programs use it to encrypt data and to work with keys and
certificates.

Its core is written in Rust. PyO3 binds it to Python, and the `openssl` crate (a crate is a Rust
package) binds it to OpenSSL. [maturin](#port-python3-maturin) builds it from the vendor bundle,
an archive beside the recipe that holds the Rust crates the build needs. The compiled module
`cryptography/hazmat/bindings/_rust.abi3.so` links the system [openssl](#port-openssl)
(`libssl.so`, `libcrypto.so`).

The rest of its OpenSSL binding is C. [python3-cffi](#port-python3-cffi) generates that C from
`src/_cffi_src` during the cargo build, and the build script compiles it into the same module.

## Notes
The Rust crate that maturin builds sits in a subdirectory. Its manifest is `src/rust/Cargo.toml`
(`manifest-path` in the package's `[tool.maturin]`), so the recipe sets `vendordir = src/rust`,
which makes `ports/fetch` vendor from there.

`build.sh` unpacks the bundle at the top of the tree all the same. maturin runs cargo, the Rust
build tool, from the top with `--manifest-path`. Cargo finds `.cargo/config.toml` by walking up
from the directory it runs in, not from the manifest. A configuration beside the manifest is
never read, and every crate then resolves as missing. See
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
