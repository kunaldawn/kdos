# Virtual machines

A [virtual machine]{.idx} is a second computer imitated in software. The system inside it is the
*guest*, and your machine is the *host*. This page shows how to run guests on KDOS, with QEMU alone or
with Virtual Machine Manager, and how to run KDOS itself as a guest.

## Installation

The kernel's part, [KVM]{.idx}, is on the image, and every account may use it. Add the programs you
want:

```bash
sudo kdos update install virt-manager   # the graphical manager; brings in libvirt and qemu
sudo kdos update install libvirt        # the service and virsh
sudo kdos update install qemu           # QEMU alone
sudo kdos update install swtpm virtiofsd   # for a guest's TPM, and for shared folders
```

| Port | Provides |
|---|---|
| [qemu](#port-qemu) | `qemu-system-x86_64`, `-aarch64` and `-riscv64`, `qemu-img`, and the firmware in [`/usr/share/qemu`]{.idx} |
| [libvirt](#port-libvirt) | `libvirtd`, which keeps and runs guests, its log daemon `virtlogd`, and `virsh` |
| [virt-manager](#port-virt-manager) | Virtual Machine Manager, `virt-install`, `virt-clone` and `virt-xml` |
| [swtpm](#port-swtpm) | The [TPM]{.idx} of a guest |
| [virtiofsd](#port-virtiofsd) | Folders shared with a guest |

`virtlogd` and `libvirtd` start at every boot once libvirt is installed. Start them the first time by
hand:

```bash
sudo service start virtlogd
sudo service start libvirtd
```

On the live medium the programs and the guests' disks are in memory. Put a disk image on a mounted disk
there.

## Configuration

### Who may manage system guests

`libvirtd`'s guests are at the address `qemu:///system`. Who is asked for a password depends on the
account:

| Account | To connect |
|---|---|
| In `wheel`, at the machine | Its own password, kept for a few minutes |
| In the [`libvirt`]{.idx} group, and not in `wheel`; or in the group and over SSH | No password |
| Any other | An administrator's password |

To add an account to the group, run `sudo usermod -aG libvirt <name>` and log in again.

### libvirt's files

| Path | Holds |
|---|---|
| [`/etc/libvirt`]{.idx} | Settings, all at their defaults, and the system guests |
| [`/etc/libvirt/qemu/networks/default.xml`]{.idx} | The `default` network: `virbr0`, `192.168.122.1/24` |
| [`/etc/nftables.d/40-libvirt.nft`]{.idx} | The firewall rules that let guests out |
| `/var/lib/libvirt` | The guests' disks and state |

Both [A/B slots](ab-slots-and-rollback.md#what-both-slots-share) use the same `/var/lib/libvirt`. The
guests run as the account [`qemu`]{.idx}.

### Guest firmware

libvirt offers these UEFI images by itself. All are in `/usr/share/qemu`:

| Machine | Firmware | Its variables |
|---|---|---|
| x86_64 | `edk2-x86_64-code.fd` | `edk2-i386-vars.fd` |
| x86_64 `q35`, [Secure Boot]{.idx} | `edk2-x86_64-secure-code.fd` | `edk2-i386-vars.fd` |
| aarch64 `virt` | `edk2-aarch64-code.fd` | `edk2-arm-vars.fd` |
| riscv64 `virt` | `edk2-riscv-code.fd` | `edk2-riscv-vars.fd` |

A Secure Boot guest starts with no keys enrolled.

## Usage

### Checking that KVM is available

```bash
grep -cE 'vmx|svm' /proc/cpuinfo     # 0: off in the firmware set-up, or absent
lsmod | grep kvm                     # kvm_intel or kvm_amd
ls -l /dev/kvm                       # crw-rw-rw-
```

If the module is not loaded, run `sudo modprobe kvm_intel` or `sudo modprobe kvm_amd`.

### Running a guest with QEMU directly

This needs no service and no root.

1. Make a directory, a disk, and a copy of the firmware's variables:

   ```bash
   mkdir -p ~/vm/test && cd ~/vm/test
   qemu-img create -f qcow2 disk.qcow2 32G
   cp /usr/share/qemu/edk2-i386-vars.fd vars.fd
   ```

2. Start it from an installer image:

   ```bash
   qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
     -drive if=pflash,format=raw,readonly=on,file=/usr/share/qemu/edk2-x86_64-code.fd \
     -drive if=pflash,format=raw,file=vars.fd \
     -drive file=disk.qcow2,if=virtio,format=qcow2 \
     -cdrom installer.iso \
     -device virtio-vga -display gtk \
     -nic user,model=virtio-net-pci
   ```

3. After the install, leave out the `-cdrom` line.

For the [passt](#port-passt) network in place of QEMU's own, use
`-netdev passt,id=n0 -device virtio-net-pci,netdev=n0` instead of `-nic`. There is no `qemu` manual
page; `qemu-system-x86_64 -help` lists the options.

### Managing guests with Virtual Machine Manager

1. Open **Virtual Machine Manager** from the menu. It connects to `qemu:///system` and asks for the
   password.
2. Choose **File → New Virtual Machine**. When it offers to start the `default` network, accept.

Creating a guest here, its TPM and its shared folders have not yet been tried on KDOS.

The guest's screen uses VNC, unless you choose SPICE in its display settings.

From a terminal:

```bash
virsh -c qemu:///system list --all
virsh -c qemu:///system start <guest>
virsh -c qemu:///system shutdown <guest>
```

Without `-c`, `virsh` shows your own account's guests, at `qemu:///session`. Those run as you and need
no service. Add that connection to the manager with **File → Add Connection**.

### The default network

The `default` network gives guests an address and a way out through the host. It is off until you start
it:

```bash
virsh -c qemu:///system net-list --all
virsh -c qemu:///system net-start default
virsh -c qemu:///system net-autostart default    # at every boot
```

### A TPM for a guest

In the guest's details, choose **Add Hardware → TPM**, type *Emulated*. libvirt runs one `swtpm` for
each guest and keeps its state in `/var/lib/libvirt/swtpm`.

### A shared folder

1. In the guest's **Memory** settings, turn on shared memory.
2. Choose **Add Hardware → Filesystem**, driver *virtiofs*. Give the folder on the host as the source,
   and a tag of your own as the target.
3. In a Linux guest, mount the tag:

   ```bash
   sudo mount -t virtiofs <tag> /mnt
   ```

### 3D for a guest

A Linux guest can draw on the host's graphics card:

```bash
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
  -device virtio-vga-gl -display gtk,gl=on \
  -cdrom installer.iso
```

`-device virtio-vga-gl,venus=on,blob=on,hostmem=4G` adds Vulkan, when the host has a Vulkan driver. In
the manager, choose the video model **Virtio** with **3D acceleration**, and **OpenGL** on a SPICE
display.

### Running KDOS as a guest

Use the command in
[Running a guest with QEMU directly](#running-a-guest-with-qemu-directly) with the KDOS ISO. From a
checkout of the repository, `make run` does it. **Give it `-m 4G`**: with QEMU's default of 128 MiB the
boot loader stops with `PANIC: High memory allocator: Out of memory`. Below 2.75 GiB the splash shows a
failed `MEMORY` stage, and the boot goes on.

What differs from a real machine:

- **Graphics.** KWin uses the host's card with `virtio-vga-gl`, and VirtualBox's 3D with VMSVGA. With any
  other adapter the processor draws: the desktop is slower, and Phosphor mode does not start. To see
  which is in use: `qdbus6 org.kde.KWin /KWin supportInformation | grep -i renderer`.
- **Idle.** The screen does not dim, turn off or lock by itself, and the guest does not go to sleep. See
  [Session and environment](session-and-environment.md#where-the-kdos-defaults-live).
- **Sleep.** There is none on a virtio display, because a resume can leave the guest hanging. See
  [Power management](power-management.md#elogind).
- **Screen size.** It follows the window on QEMU's virtio display, VirtualBox's VMSVGA and VMware. On QXL,
  set it in System Settings.
- **Sound.** PipeWire uses larger blocks, so that the sound does not break up. See
  [The quantum](../../kdos/03-architecture/session.md#the-quantum-and-why-a-virtual-machine-gets-a-bigger-one).
- **Checks.** `smartd` finds no disk to watch and stops, and `kdos doctor` skips what the machine does not
  have.

The guest tools are on the image, and each starts only under its own hypervisor:

| Hypervisor | Service | Gives |
|---|---|---|
| QEMU with a SPICE display | `spice-vdagentd` | The clipboard |
| VirtualBox | `vboxservice` | The clock, the clipboard, shared folders, and the screen following the window |
| VMware | `vmtoolsd` | The clock, the host's power buttons, the screen following the window, and `vmhgfs-fuse` for shared folders |

`kdos in-vm --name` prints which one KDOS sees.

### Running KDOS on VirtualBox

Set these by hand in VirtualBox 7:

- **Type Linux, version Other Linux (64-bit).** VirtualBox guesses from the name. A name with `DOS` in it
  gives a 32 MB machine with no 64-bit mode, which cannot start KDOS.
- **4096 MB of memory.**
- **Graphics controller VMSVGA.** With VBoxVGA or VBoxSVGA the screen stays black or on the splash. Turn
  on 3D acceleration for Phosphor mode.
- **A SATA controller with no more ports than devices.** Each empty port slows the boot. When you use
  `VBoxManage storagectl <vm> --add sata`, add `--portcount 2`.

EFI is optional. Do not insert the Guest Additions CD: the tools and drivers are in KDOS.

- For the clipboard, set *Devices → Shared Clipboard* to *Bidirectional*.
- A shared folder marked *Auto-mount* appears at `/media/sf_<name>`, for members of the group `vboxsf`.
  The first desktop account is one. Add another with `sudo usermod -aG vboxsf <user>`. Mount a folder
  that is not marked with `sudo mount -t vboxsf <name> <directory>`.

## Tips

- To keep the two services from starting at boot, run `sudo service disable libvirtd` and
  `sudo service disable virtlogd`.
- `qemu-img convert -O qcow2 disk.vmdk disk.qcow2` brings in a disk from another hypervisor: VMDK, VHDX,
  VDI or VPC.
- `-display sdl` gives a window with no menu bar.

## Troubleshooting

`Could not access KVM kernel module`, or `failed to initialize kvm`
: Work through [Checking that KVM is available](#checking-that-kvm-is-available). When the host is itself
  a guest, its own host must allow nested virtualisation.

Virtual Machine Manager cannot connect to libvirt
: Run `service status libvirtd`. If it is down, start it, and read `sudo cat /run/kdos-svc.libvirtd.log`.
  If it is up, the password was refused or the dialog was closed.

A guest has no network
: Check that `default` is active with `virsh -c qemu:///system net-list --all`. Then check the firewall:

  ```bash
  sudo nft list chain inet filter forward | grep virbr
  sudo nft -c -f /etc/nftables.conf
  ```

  The first must print `iifname "virbr*" accept`. If it prints nothing, the second says what is wrong in
  the rules. See [Firewall](firewall.md).

A guest with a TPM does not start
: `/var/lib/swtpm-localca` must belong to `tss`:

  ```bash
  sudo chown -R tss:root /var/lib/swtpm-localca
  sudo chmod 0750 /var/lib/swtpm-localca
  ```

A guest stops, or does not start
: Its messages are in `/var/log/libvirt/qemu/<guest>.log`.

`Could not find ROM image`
: The machine type needs firmware that KDOS's QEMU does not have. Use the default machine.

`-netdev bridge` fails with `bridge helper failed`
: Only root can join a guest to a bridge of the host. Use QEMU's own network or a libvirt network.

## Known gaps

- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used)
- [qemu carries firmware only for its three targets' default machines](../../kdos/06-reference/known-gaps.md#qemu-carries-firmware-only-for-its-three-targets-default-machines)
- [A qemu guest cannot join a host bridge as an ordinary user](../../kdos/06-reference/known-gaps.md#a-qemu-guest-cannot-join-a-host-bridge-as-an-ordinary-user)
- [A SPICE viewer redirects only the USB devices you can already open](../../kdos/06-reference/known-gaps.md#a-spice-viewer-redirects-only-the-usb-devices-you-can-already-open)
- [A copy in a SPICE guest reaches the host only from an X11 window](../../kdos/06-reference/known-gaps.md#a-copy-in-a-spice-guest-reaches-the-host-only-from-an-x11-window)
- [A VirtualBox guest has no drag and drop or seamless mode](../../kdos/06-reference/known-gaps.md#a-virtualbox-guest-has-no-drag-and-drop-or-seamless-mode)

## See also

- [Running the result](../../kdos/05-developer/developing.md#running-the-result): booting a KDOS you built
- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall)
- [Services](services.md), [Firewall](firewall.md), [Containers](containers.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 442.* Previous: [441. Containers](containers.md) · [Contents](../README.md) · Next: [443. Session and environment](session-and-environment.md)
