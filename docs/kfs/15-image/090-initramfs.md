# The initramfs

This chapter is for anyone who wants to know exactly what goes into the KDOS initramfs, or who has
to add a program or a kernel module to it.

The [initramfs]{.idx} (initial RAM filesystem) is the small root the kernel unpacks into memory and
runs first. A root is the directory tree a system runs from. The initramfs has one job: find the
real root, on a disk or on the boot medium, and hand over to it.

`script/phases/70_image/090_initramfs.sh` builds it from the finished root. That root is the
[image stage](017-stage.md), or `build/fs` under `KDOS_IMAGE=full`. In order, the step:

1. lays out a directory tree;
2. copies into it the programs early boot runs, with every library they need;
3. picks the [kernel modules]{.idx term="kernel module"}, which are the drivers and other parts of
   the kernel that are stored as separate files and loaded when they are wanted;
4. writes the [`init`]{.idx} script, the first program the kernel runs from the initramfs;
5. puts the processor [microcode]{.idx}, the processor maker's updates for the chip itself, in
   front;
6. checks the udev rules and the library closure (that every library a program needs is in the
   tree), and packs the lot into one file.

This chapter goes through the script in that order. The `init` it writes is long enough to have
[a chapter of its own](091-initramfs-init.md).

This chapter is about how the file is made. What the initramfs does at boot, and why each part is
there, is described in [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs)
and the sections after it.

**Runs in:** the chroot, as a script step of `70_image`\
**Reads:** the programs, libraries, [udev]{.idx} rules and kernel modules installed in the root\
**Writes:** the tree `build/initramfs/`, the microcode tree `build/ucode/` and its archive
`build/ucode.cpio`, the finished `build/initramfs.cpio.gz`, and
[`/boot/initramfs.modules`]{.idx} in the root

Three words in that summary come up throughout the chapter:

- The [chroot](../17-appendices/glossary.md#chroot) is the tree being built, entered so that it
  looks like `/` to the commands that run in it.
- udev is the service that reacts when the kernel finds a device. Its rules are small text files
  that say what to do for each kind of device.
- A cpio archive is many files packed into one. It is the form in which the kernel accepts an
  initramfs.

## The workspace

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=16-29 pin=7415a8924f1b -->

This part makes the empty tree that everything else is copied into.

`/kdos` is the repository inside the chroot, so the tree is `build/initramfs` in the checkout. The
step deletes it and makes it again on every run, so nothing from an earlier initramfs survives
into the next. The directories are of two kinds:

- the mount points `init` uses: `proc`, `sys`, `dev`, `run`, `mnt/iso` and `newroot`;
- the places the copies below go.

`etc/passwd` and `etc/group` are the root's own.

The tree is left in place when the step ends, so you can look at it afterwards.
`build/initramfs/init` is the generated script as the kernel will run it, and
`ls build/initramfs/bin build/initramfs/lib` shows what was carried.

## Proving the reader

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=31-58 pin=f70faa51b673 -->

A shared library is code kept in a file of its own that programs load when they start. A program
in the initramfs can only start if every shared library it was linked against is there too. So the
script needs a reliable way to ask a program which libraries it needs. This part sets that up, and
tests it before anything depends on it.

The script does not ask `ldd`, the usual command for listing a program's libraries. It reads them
from the program's dynamic section instead, the table in a program file that names the shared
libraries it was linked against. `readelf -d` prints one `(NEEDED)` line for each of those
libraries, and `needed_libs` keeps the name in brackets. Those are the direct needs only. The
libraries of a library are found by reading the library in turn, which is what
[copy_closure](#copy_closure) does.

Before the script trusts that reader, it tries it on a program whose answer it knows. util-linux's
[`blkid`]{.idx} links `libblkid`, so a reader that works must print a `NEEDED` line for it.
`readelf` comes from [binutils](#port-binutils); `llvm-readelf` prints the same lines and is the
second choice. If neither passes, the step stops.

The comment says why the test has to be explicit. The step runs under `set -e`, the shell setting
that stops a script at the first command that fails. `needed_libs` runs inside `$(...)`, which
captures a command's output, and a command that fails there does not stop a `set -e` script. A
missing reader would therefore make every program look as if it needed nothing.

## copy_closure

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=60-76 pin=6cc03b22393a -->

This function is how most programs reach the initramfs. A program's
[closure]{.idx term="dependency closure"} is the program plus every library it needs, plus every
library those need, and so on.

`copy_closure DEST SRC` copies one program. Then, for each library the program names, it copies
the library itself by calling itself on it. A library already in `lib/` is skipped, so a library
that many programs need is copied once and the recursion ends.

Libraries are looked for in `/usr/lib` and then `/lib`. When one is in neither, the step stops and
names the program that wanted it. A broken closure is therefore a failed build, and never a
program that cannot start at boot.

`cp` follows symbolic links (a symbolic link is a file that points at another file). A library
reached through its `.so.N` link is therefore copied as a regular file under that name, which is
the name the program asks the [dynamic linker]{.idx} for. The dynamic linker is the program that
loads a program's shared libraries when it starts.

## The GNU programs

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=90-118 pin=d61f96526b19 -->

These are the everyday command-line tools. The first row is what `init` itself runs. The rest are
there for the [rescue shell](091-initramfs-init.md#the-rescue-shell) and for the udev rules, of
which `63-md-raid-arrays.rules` runs `readlink` and `basename`.

Each program is looked for in `/usr/bin` and then `/usr/sbin`. Before it is copied, it must answer
`--version` with a GNU package name: `(GNU coreutils)`, `(GNU grep)` and so on, or ` (coreutils) `
for `dd`, the one program of the set whose banner leaves out the word GNU. A program that is
missing, or that is some other userland's (another project's set of basic tools), stops the step.

The programs come from [coreutils](#port-coreutils), [grep](#port-grep) and [sed](#port-sed).

## The util-linux programs

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=78-88 pin=2104fe8437aa -->

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=120-140 pin=7f4c417aa0ff -->

These are the tools `init` uses to mount filesystems and hand over to the real root, with two for
the rescue shell. The script checks that each one really is the util-linux version, because a
look-alike with the same name can behave differently.

`util_linux_only` runs the program with `--version` and accepts it only if the answer contains
` from util-linux `. [`switch_root`]{.idx}, `mount`, [`umount`]{.idx}, [`losetup`]{.idx}, `dmesg`
and [`setsid`]{.idx} are held to it here and `blkid` a little further down, all from
[util-linux](#port-util-linux).

The reason for `switch_root` is given at length in the comment, and in
[switch_root](../../kdos/03-architecture/boot-and-init.md#switch_root). A stand-in boots the
machine and leaves every process chrooted, that is, confined to a directory it sees as `/`. That
only shows when something tries to start a [box](../../kdos/06-reference/glossary.md#box).

Each program is copied with `copy_closure`, under its own name in `bin/`.

## The splash, the C library and bash

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=142-170 pin=41f57f485d07 -->

This part copies three things by hand: the boot splash, the C library that every program uses, and
the shell that runs `init`.

**The splash.** [kdos-splash](#port-kdos-splash) is statically linked, which means its libraries
are built into the program file. It is therefore copied alone, with the font it draws in. When it
is not installed, the step prints a warning and carries on, and the machine boots without a
splash. Every call to it in `init` first tests that `/bin/kdos-splash` exists.

The image's `/etc/os-release` and, when the build had a commit, its `/etc/kdos-release` go into
the initramfs's `etc/` beside it. [identity](045-identity.md) stamps them before this step. The
splash names the release from them while no root is open, until `sp_root_release` sends the booted
root's (see [the splash](091-initramfs-init.md#the-splash)).

**The C library.** [musl](../../kdos/06-reference/glossary.md#musl) is the C library KDOS is built
on. musl's `libc.so` is its own dynamic linker. So the link `ld-musl-x86_64.so.1`, the interpreter
every program in the tree names, points at it.

**bash.** [bash](#port-bash) and the three libraries beside it are listed by hand rather than
walked with `copy_closure`: bash names `libreadline`, which names `libncursesw`, and `libhistory`
comes with them. `bin/sh` is bash under its other name, and `init` is a bash script.

The [closure check](#the-closure-check) at the end of the step reads every program in the tree,
these included, so a library missing from this list stops the build there.

## blkid

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=172-182 pin=13ba4102af85 -->

`blkid` finds a disk or partition by the UUID of what it holds. A UUID is the unique identifier
written into a filesystem or an encrypted container when it is made. Every lookup `init` makes by
UUID is `blkid -U`, so this is the one program whose failure would stop every installed machine
from finding its root. It is held to util-linux like the programs above.
[blkid](../../kdos/03-architecture/boot-and-init.md#blkid) lists what each lookup is and what a
stand-in breaks.

## loadkeys and the keymaps

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=184-196 pin=fc47412fb638 -->

A keymap tells the console which character each key types. The initramfs carries all of them so
that a disk passphrase can be typed on any keyboard layout.

The disk passphrase is typed before any root is open, so the machine's `/etc/keymap` cannot be
read then, and this one image serves every machine. The step therefore copies two things:

- [`loadkeys`]{.idx} from [kbd](#port-kbd), with its closure (`libxkbcommon`);
- the whole of `/usr/share/keymaps`, which goes to `usr/share/keymaps/`, about 1.4 MB.

The text installer offers every map in that tree, so a map left out of the image would be one
whose prompt silently types with the US map. `init` loads the map the
[ESP](../../kdos/06-reference/glossary.md#esp) names in `EFI/kdos/keymap` before the prompt; see
[The unlock function](091-initramfs-init.md#the-unlock-function).

The maps are gzipped. `loadkeys` opens `libz` with `dlopen`, a call that loads a library while the
program is running. ELF is the file format of compiled programs and libraries on Linux. No ELF
header names a library opened that way, and the closure check cannot see it. The copy `loadkeys`
uses is the one the [udev](#udev) block makes for `kmod`.

## mdadm and e2fsck

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=198-231 pin=8ca658b61abc -->

These two are for machines whose root is on a software RAID array (several disks combined into
one device) or on an ext filesystem.

[mdadm](#port-mdadm) is optional. Without it the initramfs cannot assemble an array, and `init`
skips the `RAID` stage. It is copied with its closure (`libudev`) to `usr/sbin/`, the path its
udev rules run. `bin/mdadm`, which `init` runs, is a link to it.

[`e2fsck`]{.idx} from [e2fsprogs](#port-e2fsprogs) checks an ext root before it is mounted. It is
copied only when its three e2fsprogs libraries are installed, and then with them. Otherwise the
step prints a note, `init` finds no `/bin/e2fsck`, and an ext root is mounted unchecked.

`e2fsck` also names `libblkid` and `libuuid`, which this block does not copy. They reach `lib/`
with `blkid` and [`cryptsetup`]{.idx}, and the closure check stops the build if they do not.

## udev

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=233-240 pin=c82a6ed7ed75 -->

This part copies the udev programs themselves. The rules they read are copied
[further down](#the-udev-rules-and-kmod).

`udevd` and `udevadm` come from [eudev](#port-eudev). They name two libraries:

- `libkmod`, which names `liblzma`, `libz` and `libzstd`;
- `libblkid`, which `blkid` has already brought.

Neither names `libudev`. It is copied for the programs built on it: [`mdadm`]{.idx}, lvm2's
programs, `pdata_tools` and udev helpers such as `hid2hci`.

This list, too, is written out by hand, and the closure check holds it to what the binaries name.

## kdos-bootctl

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=242-268 pin=ab88e8816677 -->

[`kdos-bootctl`]{.idx} decides which
[root slot](../../kdos/06-reference/glossary.md#root-slot) to boot when a machine has two; see
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection). It also
settles an installed root's `/etc` before `init` reads it; see
[Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc).

It is one name of the multi-call `ksvc` binary from [kdos-tools](#port-kdos-tools). A multi-call
binary is one program file that does a different job for each name it is run under. `cp` copies
the binary through the link, so the initramfs gets all of it, and with it its `libpng16`.

The script looks only for `/usr/bin/kdos-bootctl`, the link the port installs. Either the binary
and libpng are both copied, or neither is and the step prints a note. With no `kdos-bootctl`,
`init` skips the `BOOT SLOT` stage and the settle, and boots the `root=` on the command line.

## cryptsetup

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=270-288 pin=d9663ad1fab1 -->

[cryptsetup](#port-cryptsetup) unlocks an encrypted root. When it is installed it is copied with
the libraries in the list. Each library is copied when it exists and skipped quietly when it does
not. The closure check at the end of the step then stops the build if `cryptsetup` names one that
was skipped.

Nothing later in the build asks whether cryptsetup was carried. When cryptsetup is not installed,
`init` still parses `cryptdevice=`, and the unlock fails with
`cryptdevice: this initramfs has no cryptsetup`.

## lvm2

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=290-329 pin=d275004527c8 -->

[LVM]{.idx} (the Logical Volume Manager) pools disks and divides the pool into volumes that can be
resized. It is built on the kernel's [device-mapper]{.idx term="device mapper"}, which presents
one virtual disk made out of other disks and partitions. This part carries the LVM programs, so
that a root on an LVM volume can be found.

The test for [lvm2](#port-lvm2) is its package database entry or its device-mapper udev rule. On
any image where either is present, the step either carries LVM or stops. Two things are tested:

1. `lvm` and [`dmsetup`]{.idx} must both exist.
2. Every udev rule that runs one of them must name it under `/usr/sbin`. This test reads every
   rule file, drops comment lines, and collects each path ending in `/dmsetup ` or `/lvm ` that
   does not start with `/usr/sbin/`. Any such path, or a `95-dm-notify.rules` without the
   `udevcomplete` call, stops the step and prints what it found.

The two programs are then copied with their closures to `usr/sbin/`, the path the rules name, with
links from `bin/` so that `PATH=/bin` finds them too.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=331-366 pin=ce328c168448 -->

[`thin_check`]{.idx} and [`cache_check`]{.idx} are installed by
[thin-provisioning-tools](#port-thin-provisioning-tools) as links to one program. `readlink -f`
finds it, `copy_closure` copies it once under its own name, and the two names are made links to it
again.

On an image with lvm2, a missing `thin_check` or `cache_check` stops the step, as a missing `lvm`
does. The reason is that lvm runs the matching one before it activates a thin pool or a cache, and
refuses the volume when it cannot. The generated `lvm.conf` names those two paths and nothing
else. Activation itself is in
[Activating volume groups](../../kdos/03-architecture/boot-and-init.md#activating-volume-groups).

## The udev rules and kmod

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=369-394 pin=8b74918ed89a -->

This part copies the udev rules and the helper programs they call, and then makes the paths
written in those rules work inside the initramfs.

The rules come from both rule directories, and then the whole of `/usr/lib/udev` is copied, which
brings the helper programs the rules call. `hwdb.d` is removed again: udev reads only the compiled
`hwdb.bin`, and the tree does not carry one. Every `2>/dev/null || true` here means that a missing
directory is not an error. Which rules and helpers stay is decided at the end of the step, in
[the udev check](#the-udev-check).

The rules name the real root's paths:

- helpers under `/usr/lib/udev` (where udevd also runs a bare helper name from);
- programs under `/usr/bin`, `/usr/sbin` and `/sbin`.

The links make each of those paths answer here: `usr/lib/udev` is `lib/udev`, `usr/bin` and `sbin`
are `bin`, and `usr/sbin/blkid` is `bin/blkid`. lvm2's and mdadm's programs are in `usr/sbin`
itself.

[kmod](#port-kmod) is the program that loads kernel modules. It is one program that behaves as
[`modprobe`]{.idx}, [`insmod`]{.idx} and [`depmod`]{.idx} according to the name it is run under,
so those three are links to it.

## Kernel modules

The kernel can only reach a disk if it has the driver for it, and many drivers are modules. The
initramfs has to carry every module a machine might need to reach its root. The sections below
find the kernel, copy one module with the modules it depends on, list the modules to copy, and
write that list and the module index.

### Finding the kernel

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=396-413 pin=4f1656a3e5d6 -->

The modules belong to the newest kernel in `/lib/modules`, taken with `sort -V`, which sorts by
version number. With none there, the [linux](#port-linux) port has not been installed and the step
stops.

`depmod -a` runs only when that kernel has no `modules.dep`. That file is the index
[`modinfo`]{.idx} uses to turn a module's name into its file.

### copy_module

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=415-466 pin=f18c3199a32b -->

`copy_module NAME` does for one module what `copy_closure` does for a program:

1. A name listed in `modules.builtin` is part of the kernel image and has nothing to copy.
2. `modinfo -k <version> -n` prints the module's file. When `modinfo` gives nothing, or answers
   `(builtin)`, [`find`]{.idx} looks for `NAME.ko*` instead.
3. A module not found at all is a warning, and the list goes on.
4. The file keeps its path relative to `/lib/modules/<version>`. A `.ko.zst` is decompressed on the
   way in and stored as `.ko`; anything else is copied as it is.
5. `modinfo -F depends` lists the modules it needs, and each is copied by the same function. A
   module already in the tree ends the recursion.

### The module list

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=468-535 pin=175db9044bf6 -->

The list grows in groups:

- the live medium's needs (`overlay`, `squashfs`, `isofs`, the CD drive and `loop`) with the
  common storage controllers and USB storage;
- the disk transports the installer can install to;
- the SCSI controllers hypervisors offer in place of AHCI or virtio (VMware's LSI Logic and
  BusLogic, and the LSI 53C895A of QEMU and Proxmox);
- every other local-disk controller the kernel builds a driver for: Intel UFS, the SATA and PATA
  chipsets AHCI and PIIX do not drive, and the RAID, SAS and parallel SCSI adapters. The Fibre
  Channel, FCoE and iSCSI adapters stay out; so do `advansys`, `aic94xx`, `qla1280` and
  `wd719x`, which load firmware the initramfs does not hold, and `am53c974`, whose driver panics
  this kernel on QEMU's controller and which `/etc/modprobe.d/kdos-am53c974.conf` also blacklists;
- the keyboards beyond USB and PS/2, which are built in: Hyper-V's synthetic keyboard, and an
  I2C-HID laptop keyboard with Intel LPSS and the Intel pinctrl drivers;
- `vfat` and its two code pages for the ESP;
- the root filesystems the installer offers beyond [ext4]{.idx} and btrfs (`xfs` and `f2fs`);
- device-mapper and the LUKS ciphers (LUKS is the on-disk format `cryptsetup` uses for an
  encrypted disk);
- software RAID;
- the device-mapper targets an LVM root can use.

This kernel builds ext4, btrfs and xfs in and f2fs as a module, so of the two only `f2fs` is
copied. `xfs` stays in the list so that a kernel with xfs as a module still boots an xfs root. Why
each group is there is in
[The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs).

A name in the list that is built into the kernel costs nothing. So the list names what a boot
needs rather than what this kernel happens to build as modules.

Three other parts of the tree have to agree with the list:

- Every root filesystem `ki_filesystems[]` in the installer offers must be in it.
  `testing/preflight.sh` checks that, with ext4 and btrfs exempt; xfs is held to the list although
  this kernel builds it in.
- The driver of every disk controller and keyboard a hypervisor or a PC offers by default must be
  in it, and built by `kdos.config`. `testing/preflight.sh` holds that list and checks both.
- `modprobe` in `init` loads modules by these names, so a module `init` asks for must be in the
  list to be in the tree at all.

### The list on the image, and the module index

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=537-558 pin=28265998fce2 -->

The list is written to `/boot/initramfs.modules` in the root, one name per line. The `linux` port's
`postinstall.sh` reads it when a later kernel is installed and builds that kernel's initramfs from
the same set; see [A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel).

The module tools also need index files. `modules.order` and `modules.builtin` are copied beside
the modules, with `modules.builtin.modinfo` when the kernel has one. Then `depmod -b .` writes the
initramfs's own `modules.dep` and indexes, for the modules it holds and nothing else.

`System.map` is the kernel's symbol map, the list of its named functions and variables. When
`/boot/System.map-<version>` exists, `-F` names it, read where the kernel installed it; the
tree does not carry the map. depmod's manual describes the map as what `-e` checks modules'
symbols against, and this call passes no `-e`.

## The init script

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=560-563 pin=1ad9e2d8fa1a -->

The step holds the whole of `init` inside itself and writes it out as a file. How it does that
explains the backslashes you will see in the next chapter.

`init` is written by `cat` from a here-document that ends at the `EOF` line below. A here-document
is a block of text inside a shell script that is fed to a command as its input. The delimiter is
not quoted, so the shell expands `$` and backquotes inside it while the step runs.

Every `$` that belongs to `init` is therefore written `\$`, and every backquote `` \` ``:
`\$ROOT_UUID` in the step becomes `$ROOT_UUID` in the file. None is left unescaped, so nothing
from the build's environment reaches the script.

The next chapter shows the script piece by piece as it stands in the step, backslashes included.
`build/initramfs/init` is the same text with those escapes undone, and with every line that ends
in a backslash joined to the next one, which an unquoted here-document also does.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1645-1646 pin=612d39e844dc -->

## Microcode

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1648-1684 pin=2374498df0b8 -->

Microcode updates have to reach the processor very early in a boot. This part collects the Intel
and AMD files and packs them so that the kernel finds them.

The processor's early microcode loader runs before the kernel unpacks anything, and reads two
literal paths from the start of the initrd as it is in memory. (Initrd is the name for the file
the boot loader hands the kernel as its initramfs.) Those paths are built here in a tree of their
own, `build/ucode`.

The Intel file is the bundle the [intel-ucode](#port-intel-ucode) port builds, copied under the
name the loader wants. An empty bundle stops the step, and so does an installed `intel-ucode`
package with no bundle. With neither, Intel processors keep the microcode their firmware loaded,
and the step says so.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1686-1712 pin=1677e9d765a0 -->

The AMD containers come from [firmware-amd](#port-firmware-amd), one per processor family, and
are concatenated into one file in the order the shell's glob sorts them (a glob is a file-name
pattern such as `*.bin`). A `.bin.zst` is expanded
first, because the early loader cannot decompress. A directory that yields an empty file stops the
step.

The microcode tree is then packed as a cpio archive of its own, uncompressed, and only when at
least one vendor's file is in it. Why the archive must be uncompressed and first is in
[Microcode](../../kdos/03-architecture/boot-and-init.md#microcode).

## The udev check

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1714-1773 pin=8d290eaeb14f -->

This check removes the udev helpers and rules that cannot run in the initramfs, and stops the
build if that would remove a rule the boot depends on.

A rule whose program is absent costs nothing in function, since the root's
`/etc/init.d/01_udev.sh` replays every rule. But udevd logs `failed to execute` for every device
the rule matches, early in every boot. So the step keeps only what can run:

1. A helper in `lib/udev` is read with the same `needed_libs` as the closure check below, and goes
   when a library it names is not in `lib/`, as `mtp-probe` (libmtp) and libinput's and libgpod's
   helpers do.
2. Each rules file's `RUN`, `PROGRAM` and `IMPORT{program}` values are cut down to their first
   word. An absolute path is looked up in the tree through the links above, a bare name in
   `lib/udev`, and anything else (a `$env{}` or a `%` substitution) is passed over.
3. The first program that is not there removes the whole rules file, with a `Note:` line naming
   both. The whole file goes, because removing single lines would leave its `GOTO`s and `LABEL`s
   unbalanced.

Eight files in `_required` are the ones a root's assembly waits on:

- the device-mapper rules (`10-dm`, `11-dm-lvm`, `13-dm-disk`, `95-dm-notify`);
- md's two (`63-md-raid-arrays`, `64-md-raid-assembly`);
- `64-btrfs`;
- `60-persistent-storage`.

If one of them would be removed, or is on the root and not in the initramfs, the step stops.

## The closure check

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1775-1793 pin=efc9486cc771 -->

This is the check every hand-written list above relies on. It makes sure that no program in the
initramfs is missing a library.

Every regular file in `bin/` and `usr/sbin/`, and every shared library in `lib/`, is read with the
reader proven at the start, and every library it names must be in `lib/`. Two kinds of file pass
without being measured:

- Links are skipped, because their targets are read under their own names.
- A file that is not an ELF binary, such as a script, prints no `NEEDED` lines and passes.

Any gap stops the step with one line per program and library, in the form
`bin/cryptsetup:libjson-c.so.5`.

## Packing

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1795-1803 pin=0b7432e9b2d1 -->

The last part turns the tree into one file.

The tree is listed with `find`, sorted byte by byte so that the order does not depend on the
filesystem, and written by [cpio](#port-cpio) in copy-out mode (`-o`) in the `newc` format, the one
the kernel unpacks.

`--reproducible` is GNU cpio's alias for `--device-independent`. It does three things, so that the
archive does not depend on the filesystem the tree sits on:

- it records no number for the device a file is stored on;
- it numbers the inodes in archive order from 0 (an inode is the filesystem's numbered record of a
  file);
- it records every directory with a link count of 2.

It keeps each file's modification time.

[gzip](#port-gzip) `-9` compresses the archive. Reading from a pipe, gzip writes zero in its
header's time field and stores no file name.

The finished `build/initramfs.cpio.gz` is the microcode archive followed by the gzipped one, or the
gzipped one alone when there is no microcode. Despite its name, then, it starts with a plain cpio
archive. The kernel unpacks the two one after the other.

## Contents of the initramfs

This section lists what the finished tree holds.

**Programs in `bin/`:**

- `bash` (and `sh`);
- the GNU programs `cat`, `chmod`, `cut`, `ls`, `mkdir`, `mknod`, `seq`, `sleep`, `cp`, `mv`, `rm`,
  `ln`, `rmdir`, `head`, `tail`, `wc`, `stat`, `df`, `dd`, `sync`, `uname`, `readlink`, `touch`,
  `basename`, `sort`, `tr`, `grep` and `sed`;
- util-linux's `switch_root`, `mount`, `umount`, `losetup`, `dmesg`, `setsid` and `blkid`;
- `udevd`, `udevadm` and `kmod` (as `modprobe`, `insmod` and `depmod`);
- kbd's `loadkeys`;
- each when its package is installed, `kdos-splash`, `e2fsck`, `kdos-bootctl`, `cryptsetup`, and
  links to `mdadm`, `lvm` and `dmsetup`.

**Programs in `usr/sbin/`:**

- `blkid` as a link to `bin/blkid`;
- when mdadm is installed, `mdadm`;
- when lvm2 is installed, `lvm`, `dmsetup`, thin-provisioning-tools' `pdata_tools`, and
  `thin_check` and `cache_check` as links to it.

**Links:** `usr/bin` and `sbin` to `bin`, and `usr/lib/udev` to `lib/udev`.

**Other files:**

- `init`;
- `lib/` with musl and every library above;
- `lib/udev/` with the rules and helpers that passed the udev check;
- `lib/modules/<version>/` with the modules and their index;
- `etc/passwd`, `etc/group`, `etc/udev/rules.d/` and, with lvm2, `etc/lvm/lvm.conf`;
- `usr/share/kdos/splash.psf` with the splash;
- `usr/share/keymaps/` with kbd's console maps.

## See also

- [The initramfs init](091-initramfs-init.md): the script this chapter writes, stage by stage
- [The ISO](110-iso.md): where `initramfs.cpio.gz` goes next
- [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs): what it carries and
  why
- [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode): the early loader's rules
- [Tools that must be util-linux's](../../kdos/03-architecture/boot-and-init.md#tools-that-must-be-util-linuxs)
- [A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel): how an installed machine
  rebuilds it

<!-- book-nav -->
---

*Part XV. The image, chapter 379.* Previous: [378. The image ledger](088-ledger.md) · [Contents](../README.md) · Next: [380. The initramfs init](091-initramfs-init.md)
