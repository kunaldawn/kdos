## About
libcap-ng is a second capability library, beside [libcap](#port-libcap).
[util-linux](#port-util-linux), [openvpn](#port-openvpn), [qemu](#port-qemu) and
[virtiofsd](#port-virtiofsd) link it. Its `pscap`, `netcap` and `filecap` show which programs hold
capabilities.

## Flags
- `--without-python` — Otherwise the bindings are built whenever swig is installed.
- `--disable-cap-audit` — The tool needs libaudit, which
  [has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port).

## Notes
The GitHub archive has no `configure`, so `./autogen.sh` runs first.
