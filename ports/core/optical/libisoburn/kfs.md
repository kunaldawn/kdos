## About
libisoburn installs `xorriso`, which builds and burns ISO images. The image step makes `kdos.iso` with
it, and [k3b](#port-k3b) runs it as `mkisofs`.

## Notes
`configure` drops line editing without an error when [readline](#port-readline) is missing, so
`depends` is what keeps it.

`xorriso` accepts a boot option it does not implement and says nothing. After a version bump build the
ISO: `110_iso.sh` checks that it has its boot records.

`-j1` on the install avoids
[a parallel install race](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-parallel-install-race).
