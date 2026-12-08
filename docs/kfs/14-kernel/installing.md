# Installing the kernel

This chapter follows what happens after the [linux](#port-linux) package is installed. Read it to
learn why a kernel upgrade does more than copy files.

Installing the package puts the kernel in `/boot` and its modules under `/lib/modules`. A module
is a part of the kernel, often a driver, that lives in its own file and is loaded when it is
needed. Neither the kernel nor the modules is yet something a machine boots.

The port's `postinstall.sh` does the rest. kpkgadd, the command that installs a package, runs this
script after it has put the package's files in place. The script does these things, in order:

1. It removes module trees, the per-kernel directories under `/lib/modules`, that nothing can boot
   any more.
2. It indexes the new modules.
3. It builds an [initramfs]{.idx} that matches the new kernel. The
   [initramfs](../../kdos/06-reference/glossary.md#initramfs) is the small archive the kernel
   unpacks into memory and runs first, to get the real system mounted.
4. On a running installed system, it copies the kernel and that initramfs to the EFI system
   partition, the [ESP]{.idx term="EFI system partition"}. The
   [ESP](../../kdos/06-reference/glossary.md#esp) is the partition the machine's UEFI firmware
   loads its boot program from.

This chapter takes the script in order. An installed KDOS disk has two root filesystems, called
[slots](../../kdos/06-reference/glossary.md#root-slot) A and B, and one ESP. How the two root
slots and the ESP fit together is in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection); this chapter
assumes it.

## How the script is run

A script that a package carries, and that runs when the package is installed, is called a hook.
`kpkg` packages `postinstall.sh` into the package as a hook, with the recipe's metadata in front of
it, so the script can read `$version`.

kpkgadd runs the hook once the package's files are installed. It sets two variables for it:

- `PKG_ROOT` is the root it installed into, that is, the directory that holds the system's whole
  file tree.
- `PKG_OLD_VERSION` is the `<version>-<release>` it replaced. It is empty on a first install.

A hook that fails is reported as a warning and does not undo the install.

`$version` is also the name of the module directory, `/lib/modules/$version`. Once the kernel
runs, `uname -r`, the command that prints the running kernel's release, reports the same string.
That holds for two reasons: `kdos.config`, the port's kernel configuration, sets no
`CONFIG_LOCALVERSION`, and the source is a release archive rather than a git tree. So nothing is
appended to the release string. `build.sh` and this script both depend on it.

## The root and the ESP

The script first works out which root it is working on:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=15-16 pin=d35e37221d3a -->

Every path the script touches is under `$root`, the root the package went into. On a running
system that is `/`. The second line turns `/` into an empty string, so that `"$root"/lib` reads
`/lib`.

`kdos update` installs into the inactive slot instead, which is mounted elsewhere. If the script
worked on `/` in that case, it would strip the running system's modules and index the wrong tree.

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=24-24 pin=9e4783b0f9df -->

The ESP is always the running system's, mounted at [`/boot/efi`]{.idx}, whichever root the package is
going into. There is one ESP, and both slots boot from it. A kernel can be in three places on it,
and the script reads all three:

- `kinstall`, the installer, puts slot A's kernel and initramfs in `EFI/kdos/a/`.
- `kdos-bootctl deploy` puts each slot's in its own directory, so slot B's is in `EFI/kdos/b/`.
- An ESP whose [boot menu]{.idx} points at a flat pair in `EFI/kdos/` itself, which either slot
  boots, is read too.

The files look like this:

```text
/boot/efi/EFI/kdos/a/vmlinuz              slot A's kernel
/boot/efi/EFI/kdos/a/initramfs.cpio.gz    and the initramfs built with it
/boot/efi/EFI/kdos/b/vmlinuz              slot B's, once an update has deployed one
/boot/efi/EFI/kdos/b/initramfs.cpio.gz
/boot/efi/EFI/kdos/vmlinuz                a flat pair, on an ESP set up without per-slot directories
/boot/efi/EFI/kdos/initramfs.cpio.gz
```

[One kernel per slot](../../kdos/03-architecture/boot-and-init.md#one-kernel-per-slot) explains
the layout and the boot menu that goes with it.

## Reading a kernel's version

To know which module trees are still needed, the script must know which kernels are on the ESP.
A file called `vmlinuz` says nothing about its version in its name. The kernel image itself does:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=29-40 pin=6d0daeb8e2d9 -->

A bzImage is the compressed kernel file an x86 machine boots. The x86 boot protocol puts a setup
header near the start of every bzImage, and that part of the file is never compressed, so the
script can read it directly:

- Offset 514 (0x202) holds the magic `HdrS`, a fixed marker. A file without it is not a bzImage,
  and the function prints nothing.
- Offset 526 (0x20E) holds `kernel_version`, a two-byte little-endian value (lowest byte first)
  that `od -tu2` reads. Zero means the image carries no version string.
- Otherwise the string is at that value plus 0x200, that is plus 512, from the start of the file.
  It begins with the release, as in `<release> (kdos@kdos) #1 …`, so the script cuts at the first
  NUL (a zero byte) and then at the first space.

The loop collects the versions of the flat kernel and of both slots' kernels, those that exist,
into `esp_versions`. Where [`/boot/efi/EFI/kdos`]{.idx} holds no kernel, the list stays empty. That is
the case in the build [chroot](../17-appendices/glossary.md#chroot).

## Pruning old module trees

This step removes the module trees of kernels that nothing can boot any more:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=48-58 pin=fc482b3ae53d -->

Each kernel upgrade installs a new `/lib/modules/<version>/`, and nothing else removes the old
one. The script removes every module tree under the root except three kinds:

- **The new kernel's own**, `$version`.
- **The running kernel's**, when the root is the running system. Its modules must keep loading
  until the reboot.
- **Every kernel's on the ESP**, in every root. Until this root's own new kernel reaches the ESP,
  the next boot of this root runs one of those kernels. A root stripped of that kernel's modules
  boots with no GPU, network or sound driver and no message saying why.

Each tree removed is named on a `Removing stale kernel modules:` line.

Inside the chroot during the KDOS build, `uname -r` is the build machine's kernel. That kernel has
no tree in the target root, so only the new kernel's tree survives.

## The module index

Next the script writes the index that lets the system find a module by name:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=60-65 pin=41e843eabb41 -->

`build.sh` installed the modules with `DEPMOD=/bin/true`, so the package holds no `modules.dep`
and no other index. `modules.dep` is the file that lists which modules each module needs.
`depmod -b` writes these files for the new version, in the root the package went into rather than
in `/`.

The index matters because [`modprobe`]{.idx}, the command that loads a module and the modules it
needs, looks modules up in it. Without the index `modprobe` finds no module by name, and udev,
the service that loads drivers as devices appear, loads nothing.

## A kernel already on the ESP

Sometimes the script has nothing left to do after the index, and this part detects that:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=67-95 pin=d6368ea49723 -->

Some installs put the same version back:

- A source build (`kdos update install --source`), which first restores the development files of
  `linux` and of everything else it compiles against.
- `kdos update install --dev linux`, the same restore asked for by name.
- A forced reinstall.

When nothing on the ESP would change, the script prints `linux <version> is already on the ESP`
and stops. That is the case when all of these hold:

- The package went into the running system.
- The version it replaced, `PKG_OLD_VERSION`, is its own `<version>-<release>`.
- `/boot/efi` is mounted, and the directory this boot came from (the one the menu entry's
  `kdos_slot=` names, or the flat `EFI/kdos/`) holds a `vmlinuz` of this version, byte-identical
  to `/boot/vmlinuz-kdos`.
- Beside it is an initramfs byte-identical to the one `kdos-bootctl deploy` would take. That is
  `/boot/initramfs-kdos.cpio.gz` where the root has one, else the image's
  `/boot/initramfs.cpio.gz`, which is all a freshly installed root has and what the installer
  copied to the ESP.

By this point the prune and `depmod` above have already run. The initramfs build and the deploy
below would only write the same files to the ESP again, so the script skips them.

Two cases differ from the ESP's copy, and so go through both steps: a kernel rebuilt at the same
version, and an `initramfs-kdos` built and never deployed.

## The new kernel's initramfs

This section shows how the script makes an initramfs for the new kernel.

The image ships one initramfs, `/boot/initramfs.cpio.gz`, built by the build phase `70_image` for
the image's own kernel. Its modules are of that kernel's version and do not load into any other,
so a new kernel needs an initramfs of its own.

The script does not build one from nothing. It keeps the image's initramfs as the base and appends
a second archive with the new kernel's copies of the same modules:

- **The base stays first** for two reasons. It carries the processor [microcode]{.idx}, the
  vendor's updates to the processor's internal code, which the kernel's early loader finds only at
  the very start of the file. It also carries the init script itself. See
  [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode) and
  [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs).
- **The appended archive** holds `lib/modules/$version/`. The kernel unpacks concatenated archives
  in order into one tree, and the init's `modprobe` looks under `uname -r`, so it finds the new
  set beside the old one.

### Which modules

The script needs a list of the modules to copy. The set is the image's own list,
`/boot/initramfs.modules`, which the image's initramfs step writes beside the initramfs. A root
without that file takes the set the base itself carries, read out of the archive:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=112-137 pin=0139d6ba7d9d -->

To read the base, the function has to find where its compressed part starts. The front of the base
is one or more uncompressed `newc` cpio archives, which hold the microcode. cpio is an archive
format, and `newc` is the variant of it the kernel unpacks. The rest of the file is a
gzip-compressed archive.

The `while` loop walks the uncompressed archives header by header:

- Each `newc` header starts with the magic `070701`.
- The size of the file's data is at offset 54 and the size of its name at offset 94, both as eight
  hexadecimal digits.
- The name follows the 110-byte header, and the name and the data are each padded to four bytes.
- After the archive whose last entry is `TRAILER!!!`, the loop skips the zero words that pad it and
  starts again.

When no header follows, `off` is the start of the compressed part, which `gzip -dc | cpio -t`
lists. Every `lib/modules/*/….ko*` path becomes a module name.

The set matters. Without one, the new initramfs would hold no module of the new kernel's version,
and the init could load none of the drivers it carries as modules. With this configuration those
include the f2fs filesystem, the device mapper under LUKS (disk encryption) and LVM (logical
volumes), and software RAID, so a root on any of them would not mount. vfat and xfs, which the
script's comment also names, are built into this kernel and need no copy.

### Building the archive

This function gathers the new kernel's modules and joins them to the base:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=139-181 pin=7e8a1c726f2b -->

It works in these steps:

1. `modprobe -d "$root" -S "$version" --show-depends` prints, for each module in the set, an
   `insmod` line for it and for every module it needs, in the order they load. It finds them in
   the new kernel's tree in the target root.
2. A module built into the kernel prints a `builtin` line instead, which the `read` loop skips.
3. Each module file is copied into a scratch tree under the same relative path, decompressed if it
   is a `.zst`.
4. The three files depmod reads besides the modules, `modules.order`, `modules.builtin` and
   `modules.builtin.modinfo`, are copied too, and `depmod -b` indexes the scratch tree on its own.
5. The tree is written as a `newc` archive, compressed with `gzip -9`, and appended to a copy of
   the base.

### Keeping it, or removing the old one

The last part of the build decides which initramfs file the root is left with:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=186-193 pin=95bc937213d2 -->

The result is written beside the target and renamed over [`/boot/initramfs-kdos.cpio.gz`]{.idx}, so a
failure part-way never leaves a truncated file under the real name.

A build that fails removes the previous `/boot/initramfs-kdos.cpio.gz` as well, because it belongs
to the kernel this package has just replaced. `kdos-bootctl deploy` then finds only the image's
initramfs, and refuses it beside a kernel whose modules it does not carry. The slot keeps the
kernel it had until an initramfs is built.

During the KDOS build itself, `60_kernel` runs before `70_image` has made the image's initramfs.
So the first build of a tree prints the `No /boot/initramfs.cpio.gz` message and the warning that
follows it. That is expected. A later rebuild of the kernel in the same tree finds the image's
initramfs and builds one. `110_iso.sh` removes `/boot/initramfs-kdos.cpio.gz` from the tree again,
so the medium carries only the kernel and initramfs built together.

## Putting the kernel on the ESP

The last part of the script puts the new kernel on the ESP, which is where a machine boots it from:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=200-212 pin=4b79b322d608 -->

The last step depends on the root the package went into:

| Installed into | What happens |
|---|---|
| Another root, such as the inactive slot during `kdos update` | Nothing yet. The script prints the `kdos-bootctl deploy` command. `kdos update apply` runs it once every package of the run is in, so the slot's kernel never reaches the ESP beside a half-updated root |
| The running system, with `/boot/efi` mounted and `EFI/kdos` on it | `kdos-bootctl deploy /` copies the kernel and initramfs into the ESP directory of the slot this root is. The next boot runs the new kernel |
| The running system, with no ESP mounted, as on the live medium or in the build chroot | Nothing |
| The running system, without `kdos-bootctl` | A warning that the new kernel is not on the ESP |

If `deploy` fails, the warning says that the next boot runs the kernel it ran before. What
`deploy` checks before it writes anything is in
[A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel) and
[the kdos-bootctl section](../../kdos/03-architecture/boot-and-init.md#kdos-bootctl).

## See also

- [Building the kernel](building.md): what the package contains
- [A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel): the same steps, from the boot path's side
- [One kernel per slot](../../kdos/03-architecture/boot-and-init.md#one-kernel-per-slot): the ESP layout and the menu
- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): the update that installs into the inactive slot

<!-- book-nav -->
---

*Part XIV. The kernel, chapter 360.* Previous: [359. Building the kernel](building.md) · [Contents](../README.md) · Next: [Part XV. The image](../15-image/intro.md)
