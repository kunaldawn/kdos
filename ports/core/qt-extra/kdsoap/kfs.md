## About

KD SOAP lets Qt programs speak SOAP, and its `kdwsdl2cpp-qt6` generates the C++ classes for a
service. [kdsoap-ws-discovery-client](#port-kdsoap-ws-discovery-client) is generated with it.

## Flags

- `-D KDSoap_TESTS=OFF` — KD SOAP reads this and not `BUILD_TESTING`.
- `-D KDSoap_EXAMPLES=OFF` — Upstream builds them by default.

## Notes

`license` names two licences: the generator holds a copy of libkode, which is LGPL-2.0-or-later, and
the libraries are MIT.
