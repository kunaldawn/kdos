## About
GNU sed edits text by a short script. Configure scripts need its GNU extensions, and the image build
checks that the [initramfs](../../../../docs/kdos/03-architecture/boot-and-init.md#the-initramfs)
carries this one.

## Flags
- `--bindir=/bin` — The same directory as `/usr/bin`, through a link.
- `--enable-acl` — Keep ACLs in `sed -i`, and stop if [acl](#port-acl) is missing.
- `--enable-xattr` — Copy them through [attr](#port-attr). configure only warns when that is
  missing.
- `--without-libsmack` — It is not a port.
