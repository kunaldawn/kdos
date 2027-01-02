## About

libpcap captures network packets and reads and writes pcap files. [tcpdump](#port-tcpdump),
[wireshark](#port-wireshark), [nmap](#port-nmap) and [aircrack-ng](#port-aircrack-ng) are built on
it.

## Flags

- `--with-libnl` — needed for a Wi-Fi monitor interface (`tcpdump -I`); named, so that a missing
  library stops configure.
- `--enable-usb`, `--enable-bluetooth` — capture from USB buses and Bluetooth adapters too.
- `--disable-netmap`, `--disable-rdma`, `--without-dag`, `--without-snf` — capture hardware whose
  libraries are not ports.
