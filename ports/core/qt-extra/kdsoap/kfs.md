## About

KD SOAP is KDAB's library for Qt programs that speak SOAP, a protocol that carries requests and
replies as XML messages. It has three parts:

- `libkdsoap-qt6`, for clients.
- `libkdsoap-server-qt6`, for servers.
- `kdwsdl2cpp-qt6`, which turns a WSDL description (an XML file that describes a SOAP service)
  into C++ client and server classes at build time.

[kdsoap-ws-discovery-client](#port-kdsoap-ws-discovery-client) is generated with it, and through
that the smb worker of kio-extras finds Windows and Samba hosts on the local network. Consumers
find it with `find_package(KDSoap-qt6)`.

## Flags

- `-D CMAKE_INSTALL_LIBDIR=lib` — Sets the directory the libraries are installed in. KD SOAP is
  a plain CMake project: its `KDInstallLocation` module includes `GNUInstallDirs` and installs
  to `CMAKE_INSTALL_LIBDIR`.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Puts the qmake `.pri` files in Qt's own
  `mkspecs/modules` directory instead of a `mkspecs/` at the top of the prefix. The flag is read
  by the copy of ECM's `ECMGeneratePriFile` that KD SOAP carries.
- `-D KDSoap_QT6=ON` — Builds against Qt 6, which names every library, header directory and
  CMake package with a `-qt6` suffix. On is upstream's default. The recipe names it because the
  Qt 5 build installs under the same names without the suffix and is not what any consumer
  here asks for.
- `-D KDSoap_STATIC=OFF` — Builds shared libraries, which is upstream's default.
- `-D KDSoap_EXAMPLES=OFF` — Builds none of the example programs, which upstream builds by
  default.
- `-D KDSoap_TESTS=OFF` — Builds no tests. KD SOAP reads this switch and not `BUILD_TESTING`.
- `-D KDSoap_DOCS=OFF` — Builds no API documentation, which needs Doxygen.

## Notes

`kdwsdl2cpp` is compiled with libkode, KDAB's code-generation library, which the release carries
in `kdwsdl2cpp/libkode/`. libkode is LGPL-2.0-or-later and the libraries are MIT, so `license`
names both. Upstream states that the code `kdwsdl2cpp` generates may carry any licence.

The install also copies upstream's `README.md` and `LICENSES/` into
`/usr/share/doc/KDSoap-qt6`.
