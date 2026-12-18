# Virtual machines

A virtual machine is a whole computer imitated in software, so that a second operating system (the
*guest*) runs on the machine you are using (the *host*). This page is for anyone who
wants to run [virtual machines]{.idx term="virtual machine"} on KDOS, or to run KDOS itself inside
one.

It covers:

- checking that the processor's virtualisation reaches QEMU, the program that emulates the guest's
  hardware;
- starting a guest with `qemu-system-x86_64` from a prompt;
- managing guests through libvirt, whose daemon keeps and runs guests for you, and Virtual Machine
  Manager, its graphical front end;
- giving a guest UEFI firmware (the kind a modern PC starts from), a [TPM]{.idx} (Trusted Platform
  Module) and a shared folder;
- what changes when KDOS is the guest.

This page gives the procedures. Two other pages explain the mechanisms behind them. How the
services start is explained in
[rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts).
Who may ask polkit for what is in the
[security model](../../kdos/03-architecture/security-model.md); polkit is the service that decides
whether a program run by an ordinary account may carry out an administrative action.

## Installation

### What the base system already has

Hardware virtualisation lets a guest run its code directly on the processor, with the kernel's KVM
(Kernel-based Virtual Machine) driver supervising it. That part belongs to the kernel and to the
base system, so there is nothing to install for it:

- The kernel is configured with `CONFIG_KVM`, `CONFIG_KVM_INTEL` and `CONFIG_KVM_AMD` as modules,
  and with `vhost-net`, `vhost-vsock`, `tun` and the bridge driver, in
  `ports/core/boot/linux/kdos.config`. See [linux](#port-linux).
- [eudev](#port-eudev) is the device manager, which sets the owner and permissions of the entries
  under `/dev`. Its own rules, in `/usr/lib/udev/rules.d/50-udev-default.rules`, make `/dev/kvm`,
  [`/dev/vhost-net`]{.idx} and `/dev/vhost-vsock` owned by the `kvm` group with mode `0666`, so
  every account can open them. You do not need to be a member of `kvm` to run a guest.
- The service script `01_udev` creates `/dev/vhost-net` before `udevd` starts, so the node exists
  before its module is loaded.

### What you install

The emulator and the management stack are [ports](../17-appendices/glossary.md#port), which is
what KDOS calls one piece of software as the tree describes it:

| Port | Provides |
|---|---|
| [qemu](#port-qemu) | `qemu-system-x86_64`, `qemu-system-aarch64` and `qemu-system-riscv64` (the three targets the recipe builds), `qemu-img`, `qemu-nbd` and the other tools, and the guest firmware under [`/usr/share/qemu`]{.idx} |
| [libvirt](#port-libvirt) | `libvirtd`, `virtlogd` and `virsh`, and the [service scripts]{.idx term="service script"} `62_virtlogd` and `63_libvirtd` |
| [virt-manager](#port-virt-manager) | Virtual Machine Manager, with `virt-install`, `virt-clone` and `virt-xml` |
| [swtpm](#port-swtpm) | The software TPM that a guest's emulated TPM runs on |
| [virtiofsd](#port-virtiofsd) | The daemon that shares a host directory with a guest over virtio-fs |
| [passt](#port-passt) | User-mode networking with no tap device and no privilege |
| [spice-gtk](#port-spice-gtk), [gtk-vnc](#port-gtk-vnc) | The SPICE and VNC console widgets Virtual Machine Manager draws a guest's screen with |
| [libosinfo](#port-libosinfo), [osinfo-db](#port-osinfo-db) | The operating-system facts `virt-install` and Virtual Machine Manager choose defaults from |
| [virglrenderer](#port-virglrenderer) | A guest's OpenGL and Vulkan drawn on the host's GPU; see [3D for a guest](#3d-for-a-guest) |

None of the ports in the table but passt is in the [base](../17-appendices/glossary.md#base) the
ISO carries. The guest side, for KDOS itself running in a virtual machine, is in the base:
[spice-vdagent](#port-spice-vdagent), [virtualbox-guest-additions](#port-virtualbox-guest-additions)
and [open-vm-tools](#port-open-vm-tools); see
[Running KDOS as a guest](#running-kdos-as-a-guest).

Install the ones you need with `kdos update install`; see
[Installing software](updating.md#installing-software). This works on an installed machine and on
the live medium (the ISO booted without installing), where the packages go into the overlay in
RAM. Each command below installs one port:

```bash
sudo kdos update install qemu
sudo kdos update install libvirt
sudo kdos update install virt-manager
```

### The two libvirt services

The libvirt package brings its two service scripts with it. A service script is a file in
`/etc/init.d` that the boot script `rcS` runs at boot. The image ships no
`/etc/service.disabled` marker for either script, so `virtlogd` and `libvirtd` start at every boot
while the package is installed. Removing the package removes the scripts.

Two commands tell you where you stand. `kpkg info libvirt` says whether the package is installed.
With it installed, `service status` shows both services as `[ OK ]`.

### What has been confirmed on KDOS

These parts are confirmed on KDOS with these packages installed, inside a virtual machine with
nested virtualisation, which is a host passing hardware virtualisation on to its guest so that the
guest can run guests of its own:

- the KVM checks;
- a UEFI guest started with `qemu-system-x86_64`;
- passt;
- the `default` network and its firewall fragment;
- Virtual Machine Manager opens from the application menu.

These parts follow polkit's rules, the recipes and upstream's documentation, and are not yet
confirmed on KDOS:

- the password request when connecting to `qemu:///system`;
- the Virtual Machine Manager steps for creating and running a guest;
- an emulated TPM;
- a virtio-fs share.

See [Known gaps](#known-gaps).

On the live medium, a guest's disk image is written to the overlay in RAM and is gone at
power-off, unless you put it on a mounted disk.

## Configuration

This section describes what the packages and the base system set up for you. Read it when you want
to know why something behaves as it does, or where to change it.

### The service scripts

The libvirt recipe writes both scripts as heredocs, which are blocks of text a shell script
carries inside itself. Each script runs its daemon under `ksvc supervise`, in the foreground.
[`ksvc`](../../kdos/06-reference/glossary.md#ksvc) is the KDOS supervisor: it watches the daemon
and restarts it after a crash:

<!-- kfs:include ports/core/virt/libvirt/build.sh lines=148-166 pin=66465bf63e11 -->

`62_virtlogd` has the same shape. Each gives its daemon a pid file under `/run/libvirt`, libvirt's
own run directory; the supervisor's is `/run/kdos-svc.<name>.pid`.

`-Dremote_default_mode=legacy` makes clients connect to the single `libvirtd`, which serves
`qemu:///system` and the other drivers. The recipe writes no service script for upstream's
per-driver daemons.

### Who may manage system guests

`qemu:///system` is the address of the system-wide set of guests, the ones `libvirtd` runs. A
connection to it asks polkit for the action `org.libvirt.unix.manage`.

`wheel` is the group an administrator's account is in. For a member of `wheel` at the machine,
the KDOS rules file answers the request by asking for that member's own password. It keeps the
answer for a few minutes, so one password covers the connections Virtual Machine Manager makes in
that time:

<!-- kfs:include fs/etc/polkit-1/rules.d/50-kdos.rules lines=139-153 pin=53a96d09dfbc -->

Every other request falls through to the rules after it. libvirt installs its own,
`/usr/share/polkit-1/rules.d/50-libvirt.rules`, which grants the action to members of the
[`libvirt`]{.idx} group with no password. polkit reads the rules files of `/etc` and `/usr/share`
together in name order, and `50-kdos.rules` sorts before `50-libvirt.rules`. The result is:

- a `wheel` member at the machine is always asked for a password, whatever groups they are in;
- an account outside `wheel`, or any account over SSH, is let in with no password if it is in
  `libvirt`, and otherwise gets polkit's default, an administrator's password.

To put an account in the group, run `sudo usermod -aG libvirt <name>`, then log in again. The
command changes the system's list of groups, which is why it needs `sudo`.

The group has no member until you add one. The package creates it, and it also creates the
[`qemu`]{.idx} account its guests run as, a member of `kvm`:

<!-- kfs:include ports/core/virt/libvirt/postinstall.sh lines=12-15 pin=134700f1675e -->

Who polkit asks for a password, and which actions KDOS's rule grants without one, is in
[polkit and the authentication agent](../../kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent).

### The firewall

Guests on a libvirt network reach the outside through the host, so the host's firewall has to let
their traffic pass. The libvirt package adds a fragment to the firewall for that. It forwards the
traffic of libvirt's NAT bridges (`virbr0` and the rest) and lets guests reach the network's
[`dnsmasq`]{.idx} for DHCP and DNS. A NAT bridge is a virtual network switch on the host whose
guests share the host's address when they talk to the outside, and `dnsmasq` is the small server
that hands the guests their addresses and answers their name lookups:

<!-- kfs:include ports/core/virt/libvirt/build.sh lines=112-123 pin=3abe04949ded -->

It is installed as [`/etc/nftables.d/40-libvirt.nft`]{.idx} and loaded with the rest of the
ruleset; see [The firewall](../../kdos/02-user-guide/administration.md#the-firewall).

### libvirt's own configuration

`libvirtd.conf`, `qemu.conf` and the other files under [`/etc/libvirt`]{.idx} are upstream's,
installed with every setting commented out at its default. The recipe sets the defaults that
matter here at build time:

- guests run as the `qemu` account in the `kvm` group;
- the firewall back end is nftables;
- there is no SELinux or AppArmor driver.

Upstream also installs the `default` network, [`/etc/libvirt/qemu/networks/default.xml`]{.idx}. It
is a NAT bridge `virbr0` on `192.168.122.1/24`, handing out addresses from `.2` to `.254`. The
recipe removes upstream's mark that starts it with the daemon, so no bridge or `dnsmasq` runs
until a guest needs one.

### Guest firmware

Firmware is the first program a machine runs, the one that finds a disk and starts the operating
system from it. A guest needs its own. The recipe compiles SeaBIOS, iPXE, EDK2 for x86_64 and
aarch64, and OpenSBI from the sources in QEMU's tarball, and installs them in `/usr/share/qemu`.
The riscv64 UEFI images are the prebuilt ones the tarball carries, decompressed.

A firmware descriptor is a small file that tells libvirt which firmware image suits which kind of
guest. Four firmware descriptors are written to `/usr/share/qemu/firmware`, which is where libvirt
looks when a guest asks for UEFI:

<!-- kfs:include ports/core/virt/qemu/build.sh lines=257-260 pin=7dbd1bdc39d5 -->

| Descriptor | Firmware | Machines |
|---|---|---|
| `60-edk2-x86_64.json` | `edk2-x86_64-code.fd`, variables from `edk2-i386-vars.fd` | `pc-i440fx-*`, `pc-q35-*` |
| `50-edk2-x86_64-secure.json` | `edk2-x86_64-secure-code.fd` ([Secure Boot]{.idx}, needs SMM), variables from `edk2-i386-vars.fd` | `pc-q35-*` |
| `60-edk2-aarch64.json` | `edk2-aarch64-code.fd`, `edk2-arm-vars.fd` | aarch64 `virt` |
| `60-edk2-riscv64.json` | `edk2-riscv-code.fd`, `edk2-riscv-vars.fd` | riscv64 `virt` |

The Secure Boot descriptor has no `enrolled-keys` feature, and its variable template is the same
`edk2-i386-vars.fd` as the plain build's, so a Secure Boot guest starts with no keys enrolled.

### Shared folders

A shared folder is a host directory that the guest can read and write, served by the virtiofsd
daemon. virtiofsd's recipe writes the descriptor libvirt reads to find the daemon:

<!-- kfs:include ports/core/virt/virtiofsd/build.sh lines=18-31 pin=111562c7b602 -->

### Virtual Machine Manager

VNC and SPICE are two protocols that carry a guest's screen to a viewer. The recipe makes VNC the
default console for a new guest and QEMU the default hypervisor:

<!-- kfs:include ports/core/virt/virt-manager/build.sh lines=12-18 pin=0483d8dbc89d -->

## Usage

### Checking that KVM is available

Do this first: the QEMU commands on this page pass `-enable-kvm`, which needs KVM.

1. Check that the processor offers hardware virtualisation. The command counts the lines of
   `/proc/cpuinfo` that carry the flag: `vmx` is Intel's flag, `svm` AMD's. A count of zero means
   it is off in the firmware set-up or absent:

   ```bash
   grep -cE 'vmx|svm' /proc/cpuinfo
   ```

2. Check that the module is loaded and the device node is there. `lsmod` lists the loaded kernel
   modules, and `ls -l` shows the node with its owner and permissions:

   ```bash
   lsmod | grep kvm
   ls -l /dev/kvm
   ```

   With no `kvm_intel` or `kvm_amd` line, load the one for your processor. Loading a kernel module
   is an administrator's action, so it needs `sudo`:

   ```bash
   sudo modprobe kvm_intel
   ```

3. Check that the node is open to you. `ls -l /dev/kvm` should show `crw-rw-rw-` and the group
   `kvm`; any account can then use it. On an AMD machine:

   ```text
   kvm_amd               266240  0
   kvm                  1470464  1 kvm_amd
   crw-rw-rw- 1 root kvm 10, 232 … /dev/kvm
   ```

   `/dev/vhost-net` and `/dev/vhost-vsock` show the same owner and mode.

### Running a guest with QEMU directly

Use this when you want to start a guest with no management layer. It needs no daemon and no root.
The example boots an installer image on UEFI with a virtio disk, virtio graphics in a window, and
user-mode networking. Virtio devices are ones designed for virtual machines, and user-mode
networking gives the guest a network through an ordinary program on the host.

1. Make a directory for the guest, a disk image in it, and a private copy of the UEFI variable
   store. The disk image is the file that holds the guest's disk, here in QEMU's qcow2 format. The
   variable store is where the guest's firmware keeps its settings:

   ```bash
   mkdir -p ~/vm/test && cd ~/vm/test
   qemu-img create -f qcow2 disk.qcow2 32G
   cp /usr/share/qemu/edk2-i386-vars.fd vars.fd
   ```

2. Boot it:

   ```bash
   qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
     -drive if=pflash,format=raw,readonly=on,file=/usr/share/qemu/edk2-x86_64-code.fd \
     -drive if=pflash,format=raw,file=vars.fd \
     -drive file=disk.qcow2,if=virtio,format=qcow2 \
     -cdrom installer.iso \
     -device virtio-vga -display gtk \
     -nic user,model=virtio-net-pci
   ```

   `-nic user` is QEMU's built-in user-mode network. For passt instead, replace it with
   `-netdev passt,id=n0 -device virtio-net-pci,netdev=n0`. Neither needs privilege. passt prints
   `No IPv6 nameserver available for NDP/DHCPv6` on a host with no IPv6 resolver, and runs.

   With an empty disk and no `-cdrom`, the firmware tries the disk, then
   `>>Start PXE over IPv4.`, which is the sign that the UEFI images and KVM both work.

3. After the install, drop the `-cdrom` line and boot again from the disk.

Every option is described in `qemu-system-x86_64 -help` and in QEMU's own documentation. The
recipe builds without QEMU's documentation, so there is no `qemu(1)` page on the machine:
`man qemu` answers `No entry for qemu in the manual.`

`qemu-system-x86_64 -display help` lists the display back ends built: `none`, `gtk`, `sdl`,
`egl-headless`, `curses`, `spice-app` and `dbus`.

### Managing guests with Virtual Machine Manager

Use this when you want a window to create, start and stop guests.

1. Check that both daemons are running, and start them if they are not. Starting a system service
   needs `sudo`:

   ```bash
   service status virtlogd
   service status libvirtd
   sudo service start virtlogd
   sudo service start libvirtd
   ```

2. Open **Virtual Machine Manager** from the application menu, or run `virt-manager`. On its first
   run it connects to `qemu:///system`, and the authentication dialog asks for an administrator's
   password. A member of `wheel` types their own. Any other account needs a `wheel` member to type
   theirs, unless it is in the `libvirt` group, which connects with no password. To avoid the
   system connection altogether, use the per-user `qemu:///session` (see [Tips](#tips)).

3. Create a guest with **File → New Virtual Machine**. Its console opens in VNC unless you choose
   SPICE under the guest's display settings.

`virsh` is libvirt's command-line client. It reaches the same guests from a prompt. The three
commands list every guest, start one and shut one down:

```bash
virsh -c qemu:///system list --all
virsh -c qemu:///system start <guest>
virsh -c qemu:///system shutdown <guest>
```

On a fresh machine `virsh -c qemu:///system list --all` answers with an empty table, once the
administrator's password has been given.

### The default NAT network

The `default` network gives the guests on it addresses and a way out through the host. It does not
start with the daemon, so you start it yourself.

1. List the networks and see whether `default` is active:

   ```bash
   virsh -c qemu:///system net-list --all
   ```

   As shipped it is defined and not started, and there is no `virbr0`:

   ```text
    Name      State      Autostart   Persistent
   ----------------------------------------------
    default   inactive   no          yes
   ```

2. Start it with `net-start`. If guests should find it up at every boot, also mark it to start
   with the daemon, with `net-autostart`. virt-manager offers to start it when a new guest is set
   up on it. Once it is up, `virbr0` holds `192.168.122.1/24`; on an active network `net-start`
   answers `Requested operation is not valid: network is already active`:

   ```bash
   virsh -c qemu:///system net-start default
   virsh -c qemu:///system net-autostart default
   ```

3. Check that the firewall fragment is loaded, which is what lets the guests out. The line it
   prints is `iifname "virbr*" accept`:

   ```bash
   sudo nft list chain inet filter forward | grep virbr
   ```

   The network's own `dnsmasq`, two processes started with
   `--conf-file=/var/lib/libvirt/dnsmasq/default.conf`, runs beside NetworkManager's.

### A TPM for a guest

A TPM is a chip that keeps cryptographic keys for the operating system. To give a guest an
emulated one, open the guest's details and choose **Add Hardware → TPM**, with the *Emulated*
type.

libvirt starts one `swtpm` per guest, as the `tss` account, keeping its state under
`/var/lib/libvirt/swtpm`. The swtpm package's install script gives
[`/var/lib/swtpm-localca`]{.idx} to `tss` (owner `tss`, group `root`, mode `0750` on a booted
image), which `swtpm_setup` needs to create the TPM's certificates.

### A shared folder over virtio-fs

virtio-fs lets a guest mount a directory of the host.

1. In the guest's **Memory** settings, enable shared memory; virtio-fs needs it.
2. **Add Hardware → Filesystem**, driver *virtiofs*, with the host directory as the source and a
   tag of your choosing as the target.
3. In a Linux guest, mount it by its tag. Mounting needs `sudo` there, and `/mnt` is the directory
   the share appears under:

   ```bash
   sudo mount -t virtiofs <tag> /mnt
   ```

### Running KDOS as a guest

A KDOS image runs under QEMU on any host with [KVM]{.idx}. The build tree's `make run` target is
the command line KDOS is developed against; it is in the repository's `Makefile`:

<!-- kfs:include Makefile lines=406-411 pin=f6593b8c0706 lang=make -->

That target runs on the build machine and expects its OVMF (a UEFI firmware image for guests) at
`/usr/share/ovmf/OVMF.fd`. On a KDOS host, use the firmware paths from
[Running a guest with QEMU directly](#running-a-guest-with-qemu-directly).

Give the guest enough memory. With too little it stops right after the boot menu with the boot
loader's own panic, `PANIC: High memory allocator: Out of memory` or `PANIC: linux: Failed to
allocate memory for kernel`, followed by a stack trace. QEMU's default of 128 MiB is one of those,
so pass `-m 4G`. A guest with enough to boot but well under the 4 GB minimum (under 2.75 GiB) shows
a failed `MEMORY` stage on the boot splash naming its size, and boots on. A 2 GB guest reached the
desktop and ran a browser with four applications beside it; a 1.5 GB one reached it, and the
memory guard closed the browser under that load. See
[Known gaps](../../kdos/06-reference/known-gaps.md#a-machine-under-the-memory-minimum-has-been-measured-only-in-a-virtual-machine).

The rest of this section lists what the guest does differently from real hardware.

**Graphics.** KWin, the program that draws the desktop, renders with OpenGL through Mesa, the
graphics driver library. Which renderer Mesa uses depends on the display device the guest is
given:

- On a virtio GPU with virgl (`-device virtio-vga-gl`) it is the host's GPU.
- On VirtualBox's VMSVGA with 3D acceleration it is VirtualBox's `SVGA3D`.
- On a display device with no 3D, Mesa falls back to `llvmpipe`, the software renderer. Those
  devices are QEMU's standard VGA (`-vga std`), QXL, a virtio GPU without virgl, VMSVGA without 3D
  acceleration and Hyper-V's synthetic video. The desktop works there, more slowly, and Phosphor
  mode's CRT pass refuses to start.

`qdbus6 org.kde.KWin /KWin supportInformation | grep -i renderer` says which is in use.
VirtualBox's two other adapters do not reach a desktop; see
[Running KDOS on VirtualBox](#running-kdos-on-virtualbox).

**Screen blanking and sleep on idle.** In a virtual machine (`kdos in-vm`) the session puts
`/usr/share/kdos/xdg-vm` first in `XDG_CONFIG_DIRS`, the list of directories programs read their
default settings from. That turns off the idle dimming, the screen blanking, the timed lock, idle
suspend and the lid's suspend, because over a viewer a desktop that blanked or slept looks like one
that stopped. PowerDevil's own guest check asks systemd's manager, which KDOS does not run, so
these keys are what keeps a guest awake; see
[Session and environment](session-and-environment.md#where-the-kdos-defaults-live).

**Screen size.** A viewer that resizes its window resizes the guest's screen on QEMU's virtio GPU,
which reports the window's size to the guest as its display's preferred mode; KWin follows the new
size. On VirtualBox's VMSVGA and on VMware the guest tools hand the window's size to the `vmwgfx`
driver, which reports it the same way. On QXL the screen keeps its size. Set it in System Settings →
Display Configuration, or with `kscreen-doctor`: `kscreen-doctor -o` names the output, and
`kscreen-doctor output.<name>.mode.1920x1080@60` sets it.

**Guest tools.** The guest tools on the medium each start only under their own hypervisor, which
`kdos in-vm --name` names (`qemu`, `virtualbox`, `vmware`, …):

| Hypervisor | Service | What it gives the guest |
|---|---|---|
| QEMU with a SPICE agent channel (`com.redhat.spice.0`, which virt-manager adds to a SPICE display) | `58_spice-vdagentd`, and the session agent `spice-vdagent` from `/etc/xdg/autostart` | The clipboard shared with the SPICE viewer |
| VirtualBox | `58_vboxservice`, and the session agent `VBoxClient --clipboard` from `/etc/xdg/autostart` | The clock kept with the host's, the guest's name, addresses and logged-in users shown to the host, the shared folders marked *Auto-mount* at `/media/sf_<name>` for the group `vboxsf`, the clipboard shared with the host, and, on the VMSVGA controller, the screen following the window (*View → Auto-resize Guest Display*) through `VBoxDRMClient` and the `vmwgfx` driver |
| VMware | `58_vmtoolsd` | The clock kept with the host's, the guest's name and addresses shown to the host, the host's power buttons, the screen following the window through the `vmwgfx` driver, and `vmhgfs-fuse` for shared folders |

On another machine each script prints `[SKIP]` and starts nothing.

SPICE's session agent is an X11 program and shares the clipboard through Xwayland. A copy made on
the host pastes into any program in the guest, but KWin hands the Wayland clipboard to Xwayland only
while an X11 window has the focus, so a copy made in a Wayland program does not reach the host
([known gaps](../../kdos/06-reference/known-gaps.md#a-copy-in-a-spice-guest-reaches-the-host-only-from-an-x11-window)).
Drag and drop does not cross. VirtualBox's agent shares it through KWin's Wayland
data-control protocol. VirtualBox's drag and drop and seamless mode exist only for X11, so they
are not started. A VirtualBox shared folder that is not marked *Auto-mount* is mounted by hand with
`sudo mount -t vboxsf <name> <directory>`.

**Sleep.** On QEMU's virtio GPU the session offers no Sleep. A virtio-gpu driver without freeze
and restore hooks leaves the screen dark and the console and a reboot hanging after a resume. The
kernel's driver has both hooks, but no resume has been measured on it, so `40_elogind.sh` turns
suspend off when that device is present; see
[Power management](power-management.md#elogind).

**Sound.** PipeWire, the sound server, runs a larger quantum under a hypervisor. The
[quantum](../../kdos/06-reference/glossary.md#quantum) is the size of the block of audio it
handles at a time:

<!-- kfs:include fs/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf lines=38-48 pin=3d3c189a4c9e -->

Why an emulated sound card needs it is in
[The quantum, and why a virtual machine gets a bigger one](../../kdos/03-architecture/session.md#the-quantum-and-why-a-virtual-machine-gets-a-bigger-one).

**Pointer.** QEMU's emulated USB tablet is handled as a plain mouse:

<!-- kfs:include fs/etc/udev/rules.d/99-qemu-tablet.rules -->

**Hardware checks.** `smartd`, the disk-health daemon, finds no disk that answers SMART and stops:
`service status smartd` shows `[DOWN]`. `kdos doctor`'s Hardware section reports the wireless
regulatory check and the attached-device check as `skip`, for want of a radio and a device.

### Running KDOS on VirtualBox

The ISO boots on VirtualBox 7 with these settings, chosen by hand in the New VM wizard:

- **Type Linux, version Other Linux (64-bit).** VirtualBox cannot identify the ISO and guesses the
  type from the machine's name. A name containing `DOS`, such as `KDOS`, gives its DOS type: 32
  MB of memory, no 64-bit mode and the VBoxVGA adapter. That stops after the boot menu with the
  boot loader's out-of-memory panic.
- **4096 MB of memory.** The Linux type's default of 512 MB is an eighth of the minimum.
- **Graphics controller VMSVGA**, the default for the Linux types. On VBoxVGA and VBoxSVGA the
  output is named `VGA-1`, and KWin passes over the preferred mode of an output with `VGA` in its
  name for the largest one the adapter lists. At the default video memory that mode's buffers do
  not fit, every commit fails with `Out of memory` in `~/.local/share/sddm/wayland-session.log`,
  and the screen stays on the session splash or black. Enabling 3D acceleration on VMSVGA gives
  KWin hardware OpenGL, and Phosphor mode runs.
- **A SATA controller with as many ports as devices.** The wizard makes one port.
  `VBoxManage storagectl <vm> --add sata` makes 30. VirtualBox's AHCI probes empty ports one
  at a time, most of a second each, which adds about 25 seconds under the boot splash's
  `DEVICE MANAGER` stage; `--portcount 2` avoids it.
- **EFI is optional.** The ISO boots on VirtualBox's BIOS and on its EFI firmware.

The medium carries the programs of the VirtualBox Guest Additions, and the kernel has their
drivers, so nothing is installed in the guest: no Guest Additions CD and no kernel module build.

- On the VMSVGA controller the screen follows the window.
- The clipboard is shared once *Devices → Shared Clipboard* is set to *Bidirectional*. VirtualBox's
  default is *Disabled*.
- A shared folder marked *Auto-mount* appears at `/media/sf_<name>`, open to the group `vboxsf`,
  which the desktop account is in. An account made later, in System Settings or by Plasma Setup,
  is not in it. Add it with `sudo usermod -a -G vboxsf <user>`, and it reads the folder from its
  next login.
- Drag and drop and seamless mode are not offered.

### 3D for a guest

Use this when the guest's desktop or programs need accelerated graphics. QEMU is built with
[virglrenderer](#port-virglrenderer), so a guest whose Mesa has the `virgl` driver, KDOS among
them, draws OpenGL on the host's GPU. The command boots an installer image with such a device:

```bash
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
  -device virtio-vga-gl -display gtk,gl=on \
  -cdrom installer.iso
```

The device needs a display with OpenGL: `gtk,gl=on`, `sdl,gl=on`, `egl-headless`, or SPICE with
`gl=on`. `-device virtio-vga-gl,venus=on,blob=on,hostmem=4G` also gives the guest Vulkan, through
Venus, where the host has a Vulkan driver.

In virt-manager the same is the video model **Virtio** with **3D acceleration**, and the SPICE
display's **OpenGL** box.

## Tips

- On its first run Virtual Machine Manager adds `qemu:///system` and connects to it at every start,
  because it finds `qemu-system-*` in `/usr/bin`. The per-user `qemu:///session` is a separate
  connection whose guests run as you and need no daemon at boot. Add it with
  **File → Add Connection**. Its guests are not in the system connection's list.
- A machine that never runs guests can stop the two daemons at boot with
  `sudo service disable libvirtd` and `sudo service disable virtlogd`; see [Services](services.md).
- `qemu-img convert -O qcow2 disk.vmdk disk.qcow2` brings in a disk from another hypervisor. The
  recipe enables VMDK, VHDX, VDI and VPC among other formats (the `--enable-` lines of
  `ports/core/virt/qemu/build.sh`).
- Use `-display sdl` in place of `-display gtk` for a window with no menu bar; both are built.
- `kdos why /etc/nftables.d/40-libvirt.nft` names the package that owns the fragment.

## Troubleshooting

**QEMU prints "Could not access KVM kernel module" or "failed to initialize kvm".** The module is
not loaded, or the processor's virtualisation is off in the firmware set-up. Work through
[Checking that KVM is available](#checking-that-kvm-is-available). A KDOS that is itself a guest
needs nested virtualisation from its host.

**Virtual Machine Manager says it cannot connect to libvirt.** The daemon is down or refused you.

1. Run `service status libvirtd`. If the daemon is down, start it and read what it printed:

   ```bash
   sudo service start libvirtd
   sudo cat /run/kdos-svc.libvirtd.log
   ```

   The supervisor keeps the daemon's output in that file, readable by root only, and in the
   system log. That is why the second command needs `sudo`; `service start` itself prints only
   the script's own lines.

2. If it is up, the connection was refused at the password. It needs the password of a member
   of `wheel`, or an account outside `wheel` in the `libvirt` group (`id <name>` lists an
   account's groups). Cancelling the authentication dialog refuses the connection.

**A guest has no network.** Check three things:

- that `default` is active (`virsh -c qemu:///system net-list --all`; without `-c`, `virsh` run as
  an ordinary account lists the per-user `qemu:///session` networks, of which there are none);
- that a `dnsmasq` is running for it (`pgrep -a dnsmasq`);
- that the firewall loaded the libvirt fragment.

When `/etc/nftables.conf` with its drop-ins does not load at boot, the `nftables` service loads it
without `/etc/nftables.d` and reports `[FAIL]`, and the libvirt fragment is then missing. Checking
the file prints the error without changing what is loaded:

```bash
sudo nft -c -f /etc/nftables.conf
```

See [Firewall](firewall.md).

**A guest with an emulated TPM does not start.** Check that `/var/lib/swtpm-localca` belongs to
`tss` with mode `0750`:

```bash
ls -ld /var/lib/swtpm-localca
```

If it does not, give it back, as the swtpm package's install script does. The first command makes
`tss` the owner and the second sets the mode:

```bash
sudo chown -R tss:root /var/lib/swtpm-localca
sudo chmod 0750 /var/lib/swtpm-localca
```

**A guest's log.** `virtlogd` keeps each guest's console and QEMU output in
`/var/log/libvirt/qemu/<guest>.log`. The directory is the package's, and the image carries it
empty, so before the first guest it holds nothing.

**QEMU stops with "Could not find ROM image".** The machine type needs firmware the recipe does not
build; see the qemu firmware item under [Known gaps](#known-gaps).

**`-netdev bridge` fails as an ordinary user.** QEMU prints
`failed to parse default acl file '/etc/qemu/bridge.conf'` and `bridge helper failed`.
`qemu-bridge-helper` is installed without its setuid bit, the permission that would let it run
with root's rights for an ordinary account, and no `bridge.conf` is shipped, so the helper serves
only root. That is a known gap; use user-mode networking, or a libvirt network.

## Known gaps

- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used)
- [qemu carries firmware only for its three targets' default machines](../../kdos/06-reference/known-gaps.md#qemu-carries-firmware-only-for-its-three-targets-default-machines)
- [A qemu guest cannot join a host bridge as an ordinary user](../../kdos/06-reference/known-gaps.md#a-qemu-guest-cannot-join-a-host-bridge-as-an-ordinary-user)
- [A SPICE viewer redirects only the USB devices you can already open](../../kdos/06-reference/known-gaps.md#a-spice-viewer-redirects-only-the-usb-devices-you-can-already-open)
- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)

## See also

- [Services](../../kdos/02-user-guide/administration.md#services): `62_virtlogd`, `63_libvirtd` and every other service script
- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall): the ruleset the libvirt fragment joins
- [Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups): the groups an account is in, and what each grants
- [The security model](../../kdos/03-architecture/security-model.md): polkit with no agent, and the setuid list
- [Running the result](../../kdos/05-developer/developing.md#running-the-result): booting a KDOS image under QEMU on the build machine
- [Services](services.md), [Firewall](firewall.md), [Users and groups](users-and-groups.md),
  [sudo, PAM and polkit](sudo-pam-polkit.md), [Containers](containers.md), [Logs](logs.md),
  [Xwayland and X11 applications](xwayland-and-x11-apps.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 438.* Previous: [437. Containers](containers.md) · [Contents](../README.md) · Next: [439. Session and environment](session-and-environment.md)
