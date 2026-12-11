## About
[keyring]{.idx} lets a Python program store a secret, such as a password, in the system's
password store and read it back later. It gives every program one API for this, and it installs
a `keyring` command.

On Linux its backend is the freedesktop Secret Service. keyring reaches that service through
SecretStorage, which talks over jeepney's pure-Python D-Bus client (D-Bus is the message bus
desktop programs use to call one another). The secret goes to whichever program owns the name
`org.freedesktop.secrets` on the session bus. In a Plasma session that is `ksecretd`, from
[kwallet](#port-kwallet); see
[A login that typed no password leaves the wallet locked](../../../../docs/kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked).

[cura](#port-cura) and [spyder](#port-spyder) depend on it.

## Notes
Some of what keyring needs at run time is not a port: the three `jaraco` packages,
`more-itertools`, `jeepney` and `secretstorage`. They are the `pypackages` of the vendor bundle,
the tarball of Python sources fetched beside the main source. `build.sh` installs them into this
package by name, with `--no-deps` so that pip installs only what is named.
[python3-cryptography](#port-python3-cryptography), which SecretStorage needs, is a port in
`depends`.

keyring, `jaraco.context` and `jaraco.functools` build with setuptools and the
`coherent.licensed` plugin, which is not a port. `build.sh` installs the plugin from the bundle
into `$SRC_ROOT/backends` and puts that directory on `PYTHONPATH` for the build alone, so
nothing of it lands in the build root or the package.

The bundle is unpacked into `$SRC_ROOT/vendor`, outside the source tree. keyring keeps its
package at the top of the tree and lists no packages, so setuptools looks for packages by
itself. It would take a `vendor` directory there for a second top-level package and stop; see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).

The last line, `test -x "$PKG/usr/bin/keyring"`, checks that the command was installed.
