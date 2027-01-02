## About
Protocol Buffers for C: a small library and `protoc-gen-c`, which generates the C code.
[libomemo-c](#port-libomemo-c) needs it.

## Notes
Rebuild it after every [protobuf](#port-protobuf) bump. The generator links protobuf's versioned
libraries and uses a C++ API that changes between releases; the patch is for one such change.
