## About
QCA, a cryptography API for Qt programs, built for Qt 5 and used by [quassel](#port-quassel).
[qca](#port-qca) is the Qt 6 build of the same source, and the two are bumped together.

## Flags
- `make build_generated` — Generate the OpenSSL 3 headers and build nothing else of OpenSSL.
- `-D BUILD_WITH_QT6=OFF`, `-D QCA_SUFFIX=qt5` — Build for Qt 5, under names that do not collide with
  [qca](#port-qca)'s.
- `-D BUILD_PLUGINS="ossl;gnupg;cyrus-sasl;logger;softstore"` — `auto` would build a provider for
  every library it finds.
- `-D QCA_FEATURE_INSTALL_DIR=/usr/lib/qt5/mkspecs/features` — Install the qmake feature file where
  Qt 5 looks.
- `-D OPENSSL_SSL_LIBRARY=/usr/lib/libssl.so.3`, `-D OPENSSL_CRYPTO_LIBRARY=/usr/lib/libcrypto.so.3`
  — Link [openssl3](#port-openssl3), which CMake would pass over for OpenSSL 4.

## Notes
- A Qt 5 process must not load OpenSSL 4; see
  [A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).
  The checks after the install fail the build if the `ossl` provider links it.
- `_openssl` must equal [openssl3](#port-openssl3)'s `version`, and the `./config` switches must be
  that port's. The headers would otherwise describe another library than the one that is loaded.
