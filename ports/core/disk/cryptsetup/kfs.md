## About

cryptsetup sets up encrypted disks and partitions. It handles [LUKS]{.idx}, the usual format for an
encrypted disk on Linux, and the other formats of dm-crypt, the kernel's disk encryption layer.
`cryptsetup luksFormat` creates an encrypted container, and `cryptsetup open` maps it to a plain
device under `/dev/mapper`. Both work through the kernel's device mapper and crypto API.
`libcryptsetup` is the library under it.

It is on the ISO, not only on an installed system, for two reasons:

- `kinstall` creates the LUKS container for an encrypted install.
- `script/phases/70_image/090_initramfs.sh` copies `cryptsetup` and its libraries into the
  initramfs, the small system the kernel starts first. There the boot unlocks an encrypted root
  before it looks for a filesystem; see
  [Unlocking an encrypted root](../../../../docs/kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root).

The desktop unlocks an encrypted stick or disk through [udisks2](#port-udisks2), whose
[libblockdev](#port-libblockdev) crypto plugin links `libcryptsetup`; see
[Removable media and devices](../../../../docs/kdos/02-user-guide/desktop.md#removable-media-and-devices).
[libblockdev](#port-libblockdev), [volume_key](#port-volume_key), [kpmcore](#port-kpmcore) and
[gparted](#port-gparted) depend on it.

## Flags

- `--with-crypto_backend=openssl` — Takes hashing, ciphers and key derivation (turning a passphrase
  into a key) from OpenSSL's libcrypto. It is upstream's default, named here; the library is one
  the initramfs carries.
- `--enable-udev` — Uses libdevmapper's udev synchronisation. udev is the service that manages
  the entries under `/dev`, and with this libcryptsetup waits for udev to finish with a
  device-mapper node it creates or removes. It is upstream's default.
- `--enable-blkid` — Uses util-linux's libblkid to detect an existing filesystem or other
  signature on a device before formatting it, and to wipe it. It is upstream's default.
- `--disable-pwquality`, `--disable-passwdqc` — Check no passphrase against a quality library, a
  library that judges how strong a passphrase is. Both are off by default.
- `--without-tmpfilesdir` — Installs no systemd `tmpfiles.d` fragment, a file that tells systemd
  which files and directories to create at boot. KDOS has no systemd.
- `--disable-asciidoc` — Generates no manual pages with asciidoctor. The switch is on by default,
  and configure then stops when `asciidoctor` is not installed; [asciidoctor](#port-asciidoctor)
  is not in `depends`. The release tarball carries the pages already built, and configure reuses
  those, so they are installed either way.
- `--disable-rpath` — Turns off the run path, a list of directories recorded in a program where
  the loader looks for its libraries. Gettext's library search macros in configure add one for
  the libraries they find, an entry of `/usr/lib`. The tree's package lint warns on such an
  entry, since `/usr/lib` is the default search path; see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses).
- `--disable-ssh-token` — Builds no LUKS2 SSH token plugin, which unlocks a container with a key
  fetched over SSH through libssh.

## Notes

The initramfs carries `cryptsetup` with an explicit list of libraries: `libcryptsetup`,
`libdevmapper`, `libjson-c`, `libpopt`, OpenSSL's two libraries, `libargon2`, `libuuid`,
`libblkid` and `libz`. Each is copied when `/usr/lib` has it.

If you add a switch here that makes `cryptsetup` or `libcryptsetup` link a further library, add
that library to the list in `090_initramfs.sh` as well. Until it is there, the closure check at the
end of that step stops the image build and names the missing library. The check exists because an
initramfs `cryptsetup` that cannot start leaves an encrypted root locked at boot.

`--disable-nls` builds no translations, which the package prune would remove anyway. It also means
the build needs no libintl, the library that looks up translated messages; see
[Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).
