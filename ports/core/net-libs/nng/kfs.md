## About

[nng]{.idx} (nanomsg next generation) is a brokerless messaging library: request/reply,
publish/subscribe, pipeline and the other scalability protocols over TCP, IPC and in-process
transports, with a small HTTP server beside them. [kicad](#port-kicad) answers its API requests
over an nng reply socket, and [satdump](#port-satdump) publishes and subscribes to its sample
streams and serves its status pages through it. The package also installs `nngcat`, the
command-line client.

## Notes

`series = 1` holds the port on nng's 1.x line. nng 2 drops the per-protocol headers
(`nng/protocol/reqrep0/rep.h`, `nng/protocol/pubsub0/pub.h`) and the `nng_http_res_*` calls that
kicad and satdump use, so neither builds against it until both move to the 2.x API; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
