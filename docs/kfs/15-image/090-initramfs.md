# The initramfs

This step builds the [initramfs]{.idx}, the small root the kernel unpacks into memory and runs first.
It has one job: find the real root, on a disk or on the boot medium, and hand over to it.

The step makes an empty tree, copies in the programs and
[kernel modules]{.idx term="kernel module"} early boot needs, writes the [`init`]{.idx} script, and
packs the lot with the [microcode]{.idx} in front. Read this page to add a program or a module. What
`init` does has [its own page](091-initramfs-init.md), and why each part is carried is in
[Boot and init](../../kdos/03-architecture/boot-and-init.md#the-initramfs).

**Runs in:** the [chroot](../17-appendices/glossary.md#chroot), as a script step of `70_image`\
**Reads:** the programs, libraries, [udev]{.idx} rules and kernel modules of the root: the
[image stage](017-stage.md), or `build/fs` under `KDOS_IMAGE=full`\
**Writes:** the tree `build/initramfs/`, the microcode in `build/ucode/` and `build/ucode.cpio`, the
finished `build/initramfs.cpio.gz`, and [`/boot/initramfs.modules`]{.idx} in the root

After a change, run the image phase again. It builds the initramfs and the ISO that carries it:

```bash
make build BUILD_ARGS="--phases 70_image"
```

## The workspace

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=16-29 pin=7415a8924f1b -->

The tree is made again on every run and left in place afterwards. To see what was carried, look in
`build/initramfs/bin` and `build/initramfs/lib`; `build/initramfs/init` is the script as the kernel
runs it.

## Proving the reader

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=31-58 pin=f70faa51b673 -->

A program starts only if every library it needs is carried too. The step reads those names with
`readelf`, and first tests `readelf` on [`blkid`]{.idx}, whose answer is known. Without that test a
missing `readelf` would make every program look as if it needed nothing.

## copy_closure

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=60-76 pin=6cc03b22393a -->

`copy_closure DEST SRC` copies a program with its
[closure]{.idx term="dependency closure"}: its libraries, and theirs. Use it for any program you add.
A library that is installed nowhere stops the build.

## The GNU programs

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=90-118 pin=d61f96526b19 -->

`init` runs the first row. The others, from [coreutils](#port-coreutils), [grep](#port-grep) and
[sed](#port-sed), are for the [rescue shell](091-initramfs-init.md#the-rescue-shell) and the udev
rules. A program that is missing, or is not GNU's, stops the build.

## The util-linux programs

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=78-88 pin=2104fe8437aa -->

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=120-140 pin=7f4c417aa0ff -->

[`switch_root`]{.idx}, `mount`, [`umount`]{.idx}, [`losetup`]{.idx}, `dmesg` and [`setsid`]{.idx} must
be [util-linux](#port-util-linux)'s own. Another project's `switch_root` boots the machine and leaves
every process chrooted, so no [box](../../kdos/06-reference/glossary.md#box) can start; see
[switch_root](../../kdos/03-architecture/boot-and-init.md#switch_root).

## The splash, the C library and bash

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=142-170 pin=41f57f485d07 -->

- [kdos-splash](#port-kdos-splash) is static, so only its font goes with it. Without it the machine
  boots with no splash. It names the release from the two files copied beside it, until `init` has a
  root to read.
- musl's `libc.so` is also the [dynamic linker]{.idx}, so the loader's name is a link to it.
- [bash](#port-bash) is the shell `init` is written for.

## blkid

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=172-182 pin=13ba4102af85 -->

Every lookup `init` makes by UUID is `blkid -U`, with no fallback. It is held to util-linux for that
reason.

## loadkeys and the keymaps

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=184-196 pin=fc47412fb638 -->

[`loadkeys`]{.idx}, from [kbd](#port-kbd), and every console keymap are carried, so that a disk
passphrase can be typed on any layout. Leave none out: a missing map makes the prompt type US without
saying so. `init` learns the machine's map from
[the ESP](091-initramfs-init.md#the-unlock-function).

`loadkeys` opens `libz` only as it runs, which the closure check cannot see. The [udev](#udev) block
copies it.

## mdadm and e2fsck

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=198-231 pin=8ca658b61abc -->

[mdadm](#port-mdadm) assembles a RAID root, and [`e2fsck`]{.idx} from
[e2fsprogs](#port-e2fsprogs) checks an ext root before it is mounted. Both are optional. Without them
the initramfs assembles no array, and mounts an ext root unchecked. [`mdadm`]{.idx} goes to
`/usr/sbin`, where its udev rules run it.

## udev

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=233-240 pin=c82a6ed7ed75 -->

These are [eudev](#port-eudev)'s programs and the libraries they and their helpers load. The rules
come [later](#the-udev-rules-and-kmod).

## kdos-bootctl

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=242-268 pin=ab88e8816677 -->

[`kdos-bootctl`]{.idx}, from [kdos-tools](#port-kdos-tools), chooses the
[root slot](../../kdos/06-reference/glossary.md#root-slot) and settles the root's `/etc`. Without it
`init` boots the `root=` of the command line and does neither.

## cryptsetup

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=270-288 pin=d9663ad1fab1 -->

[`cryptsetup`]{.idx} unlocks an encrypted root. An image built without the
[cryptsetup](#port-cryptsetup) port cannot unlock one: the boot ends with
`cryptdevice: this initramfs has no cryptsetup`, and nothing in the build stops for it.

## lvm2

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=290-329 pin=d275004527c8 -->

With [lvm2](#port-lvm2) installed, the step carries [LVM]{.idx} whole or stops. `lvm` and
[`dmsetup`]{.idx} stay in `/usr/sbin`, the path the udev rules name. Every
[device-mapper]{.idx term="device mapper"} change waits for that `dmsetup` with no timeout, so at any
other path the boot hangs at the unlock with nothing on the screen.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=331-366 pin=ce328c168448 -->

[`thin_check`]{.idx} and [`cache_check`]{.idx}, from
[thin-provisioning-tools](#port-thin-provisioning-tools), are two names of one program. `lvm` refuses
to activate a thin pool or a cache without them.

## The udev rules and kmod

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=369-394 pin=8b74918ed89a -->

All of the root's rules and helpers are copied here, and the ones that cannot run are
[removed later](#the-udev-check). The links make the paths written in the rules work in this tree.
[kmod](#port-kmod) is one program that acts as [`modprobe`]{.idx}, [`insmod`]{.idx} or
[`depmod`]{.idx} by the name it is run under.

## Kernel modules

### Finding the kernel

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=396-413 pin=4f1656a3e5d6 -->

The step takes the newest kernel in `/lib/modules`, and stops when there is none.

### copy_module

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=415-466 pin=f18c3199a32b -->

`copy_module NAME` copies a module, decompressed, with the modules it depends on. A name that is built
into the kernel costs nothing. A name that is not found is only a warning, so read the log after you
add one.

### The module list

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=468-535 pin=175db9044bf6 -->

Add a module here when a machine cannot reach its root or type its passphrase without it. Three other
places must agree with the list:

- Every root filesystem the installer offers is in it. Only ext4 and btrfs may be missing, because the
  kernel has them built in.
- The driver of every disk controller and keyboard that a PC or a virtual machine offers by default is
  in it, and `kdos.config` builds it.
- `init` can load a module only if the list has it.

`testing/preflight.sh` checks the first two. Do not add `advansys`, `aic94xx`, `qla1280` or `wd719x`,
which need firmware this tree does not hold, or `am53c974`, which panics the kernel on QEMU's
controller. What each group is for, and which disks are left out, is in
[The kernel modules it carries](../../kdos/03-architecture/boot-and-init.md#the-kernel-modules-it-carries).

### The list on the image, and the module index

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=537-558 pin=28265998fce2 -->

`/boot/initramfs.modules` keeps the list on the machine. When a later kernel is installed, the
[linux](#port-linux) package reads it to
[build that kernel's initramfs](../../kdos/03-architecture/boot-and-init.md#a-new-kernel). `depmod`
then indexes the modules this tree holds.

## The init script

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=560-563 pin=1ad9e2d8fa1a -->

The step holds the whole of `init` in a here-document that ends at `EOF` below. The shell would expand
each `$` in it during the build, so every `$` and backquote that belongs to `init` has a backslash
before it, in the comments too. Keep to that when you edit it: an unescaped `$` is filled in from the
build's environment, and text between unescaped backquotes is run as a command.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1721-1722 pin=612d39e844dc -->

## Microcode

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1724-1760 pin=2374498df0b8 -->

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1762-1788 pin=1677e9d765a0 -->

The processor's updates, from [intel-ucode](#port-intel-ucode) and
[firmware-amd](#port-firmware-amd), go into an archive of their own. It must be uncompressed and come
first in the file, or the kernel never applies it and says nothing. Installed microcode that gives an
empty file stops the build. With neither package installed, the processor keeps the microcode its
firmware loaded. See [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode).

## The udev check

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1790-1849 pin=8d290eaeb14f -->

A helper whose library is not carried is removed, and so is a rules file that runs a missing program.
Each prints a `Note:` line. Nothing is lost: the real root replays every rule.

The eight files in `_required` are the exception, because assembling a root waits on them. If one of
them would go, the build stops, and the fix is to carry the program it names.

## The closure check

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1851-1869 pin=efc9486cc771 -->

Every program and library in the tree is read once more. A library that is missing stops the build
with a line such as `bin/cryptsetup:libjson-c.so.5`. Carry that library beside the program.

## Packing

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1871-1879 pin=0b7432e9b2d1 -->

[cpio](#port-cpio) writes the `newc` format, the one the kernel reads. Sorted names and
`--reproducible` keep the filesystem's own order and numbers out of the archive; the files' times stay
in. The finished `build/initramfs.cpio.gz` is the plain microcode archive followed by the one
compressed with [gzip](#port-gzip). [Looking inside](../16-wiki/initramfs-and-rescue.md#looking-inside)
shows how to list both.

## See also

- [The initramfs init](091-initramfs-init.md): the script this step writes, stage by stage
- [The ISO](110-iso.md): where the file goes next
- [The initramfs and the rescue shell](../16-wiki/initramfs-and-rescue.md): using it on a machine
- [Tools that must be util-linux's](../../kdos/03-architecture/boot-and-init.md#tools-that-must-be-util-linuxs)

<!-- book-nav -->
---

*Part XV. The image, chapter 382.* Previous: [381. The image ledger](088-ledger.md) · [Contents](../README.md) · Next: [383. The initramfs init](091-initramfs-init.md)
