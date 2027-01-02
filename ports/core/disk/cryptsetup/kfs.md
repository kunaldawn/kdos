## About
cryptsetup makes and opens [LUKS]{.idx} encrypted disks. The installer uses it, and the initramfs
[unlocks an encrypted root](../../../../docs/kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root)
with it. [libblockdev](#port-libblockdev) and [kpmcore](#port-kpmcore) use its library.

## Flags
- `--disable-asciidoc` — Installs the release's ready pages; otherwise configure asks for asciidoctor.
- `--without-tmpfilesdir` — No systemd file.
- `--disable-ssh-token` — No key over SSH.

## Notes
The initramfs carries the libraries it links from a list in
`script/phases/70_image/090_initramfs.sh`. A switch that links another needs it added there, or the
image build stops and names it.
