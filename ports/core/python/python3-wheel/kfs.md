## About

The [wheel]{.idx} package and command, which unpack and repack Python's `.whl` archives. Many ports
need it to build, [qemu](#port-qemu) among them.

## Notes

pip builds it in isolation, with the flit_core in the vendor bundle. The `packaging` in the bundle
is not used: [python3-packaging](#port-python3-packaging) is.
