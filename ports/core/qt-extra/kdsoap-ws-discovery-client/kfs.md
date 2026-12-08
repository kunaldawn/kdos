## About

kdsoap-ws-discovery-client is a client library for WS-Discovery, a protocol for finding devices
on the local network. It multicasts SOAP `Probe` messages on UDP port 3702, which means it sends
them to a group address that many machines listen on, and it collects the `ProbeMatch` replies
of the devices that answer. That is how Windows machines, Samba servers with WSD and network
printers and cameras announce themselves.

The smb worker of kio-extras requires it to list the hosts of the local network under `smb:/`.

The SOAP client classes are generated at build time by `kdwsdl2cpp` from
[kdsoap](#port-kdsoap). That tool reads the WS-Discovery WSDL files, the XML descriptions of
the service, which the release carries in `wsdl/`.

## Flags

- `-D BUILD_WITH_QT6=ON` — Builds against Qt 6 and `KDSoap-qt6`. The project asks ECM, KDE's
  shared set of CMake scripts, for a version older than KDE Frameworks 6, so ECM's
  `QtVersionOption` would otherwise pick Qt 5 and the Qt 5 KD SOAP package.
- `-D BUILD_QCH=OFF` — Builds no API documentation in Qt Help format. Off is upstream's default
  too; the recipe names it.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON` — Builds no HTML API reference, by telling CMake
  not to look for Doxygen. `docs/` builds and installs a reference under
  `/usr/share/doc/KDSoapWSDiscoveryClient` whenever Doxygen is found, and has no switch of its
  own. Without this flag, whether the package carried the reference would depend on whether
  [doxygen](#port-doxygen) happened to be installed when the port was built.

## Notes

The `onvif-discover` example is built whatever the switches say, because `examples/` is added
unconditionally. It is not installed.

A probe goes to the multicast group 239.255.255.250 on port 3702. Each host replies with a
unicast datagram, a packet addressed to one machine, sent from its own address and not from the
group the probe went to. The firewall must admit those replies for discovery to list anything.
