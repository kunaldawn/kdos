# Installing the kernel

Installing the [linux](#port-linux) package puts the kernel in `/boot` and its modules in
`/lib/modules`, where no machine boots them. The port's `postinstall.sh` does the rest:

1. It removes the modules of kernels that nothing can boot.
2. It indexes the new modules.
3. It builds an [initramfs]{.idx} for the new kernel.
4. On a running installed system, it copies both to the [ESP]{.idx term="EFI system partition"}.

[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection) explains the two
root slots and the ESP they share.

## How the script is run

`kpkg` runs the script when the package's files are in place, and sets two variables: `PKG_ROOT`, the
root it installed into, and `PKG_OLD_VERSION`, the `<version>-<release>` it replaced. A failure is
printed as a warning and does not undo the install.

## The root and the ESP

Every path in the script is under `$root`:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=15-16 pin=d35e37221d3a -->

It is empty on the running system. `kdos update` installs into the other slot, which is mounted
elsewhere, and working on `/` would then remove the running system's modules.

The ESP is always the running system's, at [`/boot/efi`]{.idx}. It holds one kernel for each slot:

```text
/boot/efi/EFI/kdos/a/vmlinuz              slot A
/boot/efi/EFI/kdos/a/initramfs.cpio.gz
/boot/efi/EFI/kdos/b/vmlinuz              slot B
/boot/efi/EFI/kdos/b/initramfs.cpio.gz
/boot/efi/EFI/kdos/vmlinuz                an ESP with no slot directories
/boot/efi/EFI/kdos/initramfs.cpio.gz
```

See [One kernel per slot](../../kdos/03-architecture/boot-and-init.md#one-kernel-per-slot).

## Reading a kernel's version

The script has to know which release a kernel file is, and reads it from the file:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=29-51 pin=2953f566b57e -->

The start of an x86 kernel is not compressed. It has the mark `HdrS` at offset 514 and, at offset
526, a pointer to the release string.

`krel` is the release of the kernel just installed, such as `7.4.0`, and `esp_versions` holds those of
the kernels on the ESP. If the script cannot read `krel`, or its module directory is missing, it
removes nothing, builds nothing and exits 1.

## Pruning old module trees

Each kernel brings a directory of modules, and nothing else removes the old ones:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=59-69 pin=708fc8491cac -->

Three kinds stay: the new kernel's, those of every kernel on the ESP, and, when the package goes into
the running system, the running kernel's. The next boot may still use a kernel from the ESP, and
without its modules it would have no graphics, network or sound.

## The module index

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=71-76 pin=d28c6e2dfa9c -->

Without this index [`modprobe`]{.idx} finds no module, and udev loads no driver.

## A kernel already on the ESP

Installing the same version again, as `kdos update install --dev linux` does, often changes nothing on
the ESP. The script then prints `linux <release> is already on the ESP` and stops here. It does so
only on the running system, when the ESP directory this boot came from already holds the same kernel
and the same initramfs, byte for byte.

## The new kernel's initramfs

The image's `/boot/initramfs.cpio.gz` holds modules for the image's own kernel, which no other kernel
can load. The script keeps that file whole and appends a second archive with the new kernel's copies
of the same modules:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=150-192 pin=ecf62234e9ce -->

The image's file has to come first. It starts with the processor
[microcode](../../kdos/03-architecture/boot-and-init.md#microcode), which the kernel finds only at the
very start, and it holds the init script. The kernel unpacks both archives into one tree, and
`modprobe` takes the modules of the running release.

The list of modules is `/boot/initramfs.modules`, which the image build writes. A root without it
takes the list from the image's initramfs itself. `modprobe --show-depends` adds the modules each one
needs. Without this set the initramfs could not open an f2fs, encrypted, LVM or RAID root.

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=197-204 pin=393166fb692e -->

The result is [`/boot/initramfs-kdos.cpio.gz`]{.idx}. If the build fails, the old one is removed too,
because it belongs to the kernel that was replaced. `kdos-bootctl deploy` then refuses this root, and
the slot keeps the kernel it had until an initramfs is built.

**In a build from nothing, this step prints `No /boot/initramfs.cpio.gz` and a warning.** That is
expected: `70_image` has not made the image's initramfs yet. `110_iso.sh` deletes any
`initramfs-kdos.cpio.gz`, so the medium carries only the pair built together.

## Putting the kernel on the ESP

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=211-223 pin=b19ff2e5be6c -->

| Installed into | What happens |
|---|---|
| Another root, such as the inactive slot | Nothing yet. `kdos update apply` runs `kdos-bootctl deploy <root>` when every package is in. After an install by hand, run it yourself |
| The running system, with `/boot/efi` mounted | The kernel and initramfs are copied now, and the next boot uses them |
| The live medium, or the build chroot | Nothing |
| A system without `kdos-bootctl` | A warning that the kernel is not on the ESP |

If the copy fails, a warning says that the next boot runs the kernel it ran before. What
`kdos-bootctl deploy` checks first is in
[A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel).

## See also

- [Building the kernel](building.md): what the package contains
- [A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel): the same steps, seen from the boot
- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): the update that fills the other slot

<!-- book-nav -->
---

*Part XIV. The kernel, chapter 363.* Previous: [362. Building the kernel](building.md) · [Contents](../README.md) · Next: [Part XV. The image](../15-image/intro.md)
