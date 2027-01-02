## About
json-c is a small C library for JSON. [cryptsetup](#port-cryptsetup) keeps LUKS2 metadata with it.
[nvme-cli](#port-nvme-cli), [crun](#port-crun), [libvirt](#port-libvirt) and [gdal](#port-gdal) link
it too.

## Flags
- `-DDISABLE_EXTRA_LIBS=ON` — without it, configure links libbsd for `arc4random()` when that happens to
  be installed.
