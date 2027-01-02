# The ports catalogue

A port is the recipe for building one piece of software. This chapter lists them all: each of the
2,511 recipes under `ports/core` and the 51 recipes KDOS writes itself under `src/`, 2,562 in all.
Each appears once, with its version, a one-line description and the phase of the build that installs it.

Read [Packaging](../03-architecture/packaging.md) first if ports and packages are new to you.

## How the catalogue is organised

To find a port, search this page for its name. The heading above its table is its **shelf**, the
directory that holds it: `kwin`, under `kde`, is in `ports/core/kde/kwin/`.

On a running system, `kpkg info <name>` prints the version you have installed. For a port that is not
installed it prints the recipe's description, licence and dependencies.

The 102 shelves form a closed list, `ports/shelves`, and this chapter takes them in that file's
order. A shelf is only a place to file a port. Recipes, lists and commands use the bare name, `kwin`,
and no name occurs twice in the tree. KDOS's own programs are filed by area under `src/` instead.

Each row of a shelf's table has four cells:

- **Port**: the name `depends =` and `kpkg` use.
- **Version**: the recipe's `version =`.
- **Description**: the recipe's `description =`, word for word. To change it, change the recipe.
- **Phase**: the phase that first installs the port, and any later one that names it again. "As a
  dependency" means that no list of that phase names it. "Not built" marks a recipe no phase builds.

After you change a recipe's version, `testing/bookcounts.py --write` updates the version cells. A new
port needs a new row, and `testing/bookcounts.py` and `testing/recipemeta.py` fail until it has one.

[Packaging](../03-architecture/packaging.md#phases-package-lists-and-shelves) explains how the lists of a
phase are written, and [the group key](../03-architecture/packaging.md#the-group-key) which ports change
version together.

## The phases

A phase is a directory under `script/phases/`, and the build runs them in this order. "Names" is the
number of ports in the phase's list. "Installs" is the number it installs that no earlier phase did.

| Phase | Title | List | Names | Installs |
|---|---|---|---|---|
| `00_cross` | Cross Toolchain | none: steps | — | — |
| `10_bootstrap` | Base Userland | none: steps | — | — |
| `20_selfhost` | Self-Hosting Bootstrap | `packages.txt` | 9 | 15 |
| `30_foundation` | Build Foundation | `packages.txt` | 138 | 127 |
| `31_compilers` | Compilers | `packages.txt` | 22 | 22 |
| `40_lang` | Languages | `packages.d/`, 13 files | 191 | 191 |
| `41_system` | System | `packages.d/`, 98 files | 1,087 | 1,087 |
| `42_graphics` | Graphics Stack | `packages.d/`, 53 files | 199 | 199 |
| `43_toolkits` | Toolkits | `packages.d/`, 55 files | 356 | 356 |
| `44_apps` | Applications | `packages.d/`, 64 files | 459 | 459 |
| `50_desktop` | Desktop | `packages.txt` | 104 | 104 |
| `60_kernel` | Kernel | `packages.txt` | 2 | 2 |
| `70_image` | Image | none: steps | — | — |
| Total | | | 2,567 | 2,562 |

The lists hold 2,567 lines naming 2,558 distinct ports; 9 of those ports are named by more
than one phase. Following `depends =` from the lists reaches 2,562 ports.

From `30_foundation` on, a list names every port its phase installs. `20_selfhost` installs more than it
names: its closure brings in 6 ports its list does not name. Of those, 4 are named by no list
at all: `gmp`, `mpc`, `mpfr`, `xxhash`.

`ports/unbuilt` is for recipes that no phase builds. They are marked `not built` in their tables; it
lists 0.

### Built by script

The first two phases run before `kpkg` exists, so their steps unpack a port's source and build it by
hand. `00_cross` builds a [cross toolchain](glossary.md#cross-toolchain), and `10_bootstrap` uses it to
compile the first userland. Nothing here is recorded as a package. A later phase installs the same ports
again as packages, and that is the phase the catalogue gives.

| Step | Sources used |
|---|---|
| `00_cross/00_binutils.sh` | `binutils` |
| `00_cross/01_gcc.sh` | `gcc`, `gmp`, `mpfr`, `mpc` |
| `10_bootstrap/010_linux_headers.sh` | `linux` |
| `10_bootstrap/020_musl_libc.sh` | `musl` |
| `10_bootstrap/030_libstdc++.sh` | `gcc` |
| `10_bootstrap/040_ncurses.sh` | `ncurses` |
| `10_bootstrap/050_xz.sh` | `xz` |
| `10_bootstrap/060_gzip.sh` | `gzip` |
| `10_bootstrap/061_tar.sh` | `tar` |
| `10_bootstrap/062_coreutils.sh` | `coreutils` |
| `10_bootstrap/063_diffutils.sh` | `diffutils` |
| `10_bootstrap/064_findutils.sh` | `findutils` |
| `10_bootstrap/065_gawk.sh` | `gawk` |
| `10_bootstrap/066_grep.sh` | `grep` |
| `10_bootstrap/067_patch.sh` | `patch` |
| `10_bootstrap/068_sed.sh` | `sed` |
| `10_bootstrap/070_readline.sh` | `readline` |
| `10_bootstrap/080_bash.sh` | `bash` |
| `10_bootstrap/090_binutils.sh` | `binutils` |
| `10_bootstrap/100_gcc.sh` | `gcc`, `gmp`, `mpfr`, `mpc` |
| `10_bootstrap/110_make.sh` | `make` |

Two steps build programs of KDOS's own: `120_kpkg.sh` compiles `kpkg`, and `130_kinstall.sh` the
installer. The ports `kdos-kpkg` and `kdos-installer` take those files over in `41_system`.

## Ports per shelf

| Shelf or area | Ports |
|---|---|
| [`base`](#base) | 33 |
| [`base-libs`](#base-libs) | 17 |
| [`auth`](#auth) | 29 |
| [`boot`](#boot) | 26 |
| [`toolchain`](#toolchain) | 39 |
| [`buildtools`](#buildtools) | 24 |
| [`lang`](#lang) | 29 |
| [`devtools`](#devtools) | 51 |
| [`vcs`](#vcs) | 11 |
| [`editors`](#editors) | 18 |
| [`doctools`](#doctools) | 28 |
| [`devlibs`](#devlibs) | 37 |
| [`formats`](#formats) | 35 |
| [`database`](#database) | 15 |
| [`archiver`](#archiver) | 31 |
| [`shells`](#shells) | 12 |
| [`cli`](#cli) | 20 |
| [`files`](#files) | 17 |
| [`sysmon`](#sysmon) | 12 |
| [`hardware`](#hardware) | 34 |
| [`input`](#input) | 31 |
| [`mobile`](#mobile) | 15 |
| [`disk`](#disk) | 34 |
| [`filesystem`](#filesystem) | 21 |
| [`optical`](#optical) | 16 |
| [`crypto`](#crypto) | 32 |
| [`security`](#security) | 32 |
| [`containers`](#containers) | 21 |
| [`virt`](#virt) | 30 |
| [`net-libs`](#net-libs) | 40 |
| [`network`](#network) | 37 |
| [`net-diag`](#net-diag) | 16 |
| [`servers`](#servers) | 10 |
| [`transfer`](#transfer) | 21 |
| [`mail`](#mail) | 32 |
| [`chat`](#chat) | 15 |
| [`browsers`](#browsers) | 12 |
| [`web-engines`](#web-engines) | 14 |
| [`x11`](#x11) | 45 |
| [`wl`](#wl) | 10 |
| [`gpu`](#gpu) | 31 |
| [`graphics-libs`](#graphics-libs) | 27 |
| [`image-libs`](#image-libs) | 52 |
| [`graphics`](#graphics) | 33 |
| [`3d`](#3d) | 18 |
| [`cad`](#cad) | 17 |
| [`fabrication`](#fabrication) | 13 |
| [`fonts`](#fonts) | 30 |
| [`themes`](#themes) | 12 |
| [`xdg`](#xdg) | 20 |
| [`accessibility`](#accessibility) | 10 |
| [`i18n`](#i18n) | 21 |
| [`spelling`](#spelling) | 10 |
| [`gtk`](#gtk) | 29 |
| [`qt6`](#qt6) | 32 |
| [`qt5`](#qt5) | 11 |
| [`qt-extra`](#qt-extra) | 31 |
| [`kf6`](#kf6) | 71 |
| [`kde`](#kde) | 72 |
| [`toolkits`](#toolkits) | 4 |
| [`audio-io`](#audio-io) | 18 |
| [`audio-codecs`](#audio-codecs) | 28 |
| [`audio-dsp`](#audio-dsp) | 31 |
| [`music-libs`](#music-libs) | 18 |
| [`studio`](#studio) | 14 |
| [`music-players`](#music-players) | 15 |
| [`video-libs`](#video-libs) | 24 |
| [`media-frameworks`](#media-frameworks) | 19 |
| [`video-players`](#video-players) | 12 |
| [`video-tools`](#video-tools) | 12 |
| [`game-libs`](#game-libs) | 21 |
| [`games-action`](#games-action) | 13 |
| [`games-shooter`](#games-shooter) | 11 |
| [`games-strategy`](#games-strategy) | 13 |
| [`games-rpg`](#games-rpg) | 8 |
| [`games-board`](#games-board) | 48 |
| [`emulators`](#emulators) | 19 |
| [`libretro`](#libretro) | 12 |
| [`education`](#education) | 29 |
| [`office`](#office) | 33 |
| [`documents`](#documents) | 25 |
| [`pim`](#pim) | 49 |
| [`printing`](#printing) | 30 |
| [`math`](#math) | 33 |
| [`sci-libs`](#sci-libs) | 22 |
| [`astronomy`](#astronomy) | 19 |
| [`bioscience`](#bioscience) | 13 |
| [`gis`](#gis) | 27 |
| [`eda`](#eda) | 29 |
| [`embedded`](#embedded) | 30 |
| [`sdr-hw`](#sdr-hw) | 18 |
| [`sdr`](#sdr) | 24 |
| [`hamradio`](#hamradio) | 26 |
| [`ai`](#ai) | 7 |
| [`python`](#python) | 37 |
| [`python-libs`](#python-libs) | 75 |
| [`python-net`](#python-net) | 25 |
| [`python-sci`](#python-sci) | 13 |
| [`python-gui`](#python-gui) | 17 |
| [`python-dev`](#python-dev) | 14 |
| [`python-hw`](#python-hw) | 14 |
| [`perl-cpan`](#perl-cpan) | 20 |
| [`src/system`](#srcsystem) | 11 |
| [`src/art`](#srcart) | 8 |
| [`src/desktop`](#srcdesktop) | 25 |
| [`src/daemons`](#srcdaemons) | 7 |
| Total | 2,562 |

## The shelves

The line under each heading says what belongs on the shelf and how many ports are there. Why a port
passes a flag or carries a patch is on its page in [*KDOS from Scratch*](../../kfs/README.md).

### base

The minimal userland and system daemons that every KDOS image boots with. 33 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bash` | 5.3 | The Bourne-Again SHell | `30_foundation` |
| `bc` | 1.08.2 | An arbitrary precision calculator language | `30_foundation` |
| `ca-certificates` | 3.135 | Bundle of CA Root Certificates from Mozilla | `30_foundation` |
| `coreutils` | 9.12 | The GNU core utilities — the file, text and shell commands, one program each | `30_foundation` |
| `cronie` | 1.7.2 | Cron daemon and crontab: the scheduler for the crontabs users write | `41_system` |
| `dbus` | 1.16.6 | Message bus system for communication between processes | `41_system` |
| `diffutils` | 3.12 | Utility programs for comparing files | `20_selfhost`, named again by `30_foundation` |
| `eudev` | 3.3.0 | Programs for dynamic creation of device nodes | `30_foundation` |
| `execline` | 2.10.0.0 | A non-interactive scripting language of chained programs, and the library s6 links | `41_system` |
| `file` | 5.48 | Identify a file by its content, and the magic database behind it | `30_foundation` |
| `findutils` | 4.11.0 | GNU utilities to locate files | `30_foundation` |
| `gawk` | 5.4.2 | GNU awk pattern scanning and processing language | `20_selfhost`, named again by `30_foundation` |
| `grep` | 3.12 | Searches text for patterns — grep, egrep and fgrep, with PCRE2 for -P | `30_foundation` |
| `gzip` | 1.15 | GNU compression utility | `30_foundation` |
| `iana-etc` | 20261130 | /etc/services, /etc/protocols and /etc/rpc, generated from IANA's registries | `41_system` |
| `kbd` | 2.10.0 | Key-table files, console utilities and the vlock console lock | `42_graphics` |
| `kmod` | 34.4 | Libraries and utilities for loading kernel modules | `30_foundation` |
| `less` | 710 | A text file viewer | `30_foundation` |
| `lsof` | 4.99.7 | Lists open files held by running processes | `41_system` |
| `musl-utils` | 20261006 | getconf, getent and iconv for musl, from Alpine's musl package | `30_foundation` |
| `patch` | 2.8.1 | Applies a diff file to an original | `30_foundation` |
| `procps-ng` | 4.0.7 | Programs for monitoring processes | `41_system` |
| `psmisc` | 23.7 | Programs for displaying information about running processes | `41_system` |
| `s6` | 2.15.1.1 | skarnet's process supervision suite — s6-ipcserver and s6-setuidgid run utmpd and wtmpd | `41_system` |
| `sed` | 4.10 | GNU stream editor, with the extensions upstream build systems assume | `30_foundation` |
| `snooze` | 0.6 | Runs a command at a given time — one process per job in place of a cron daemon | `41_system` |
| `sysklogd` | 2.8.0 | System logging daemon with built-in rotation | `41_system` |
| `sysvinit` | 3.18 | System V init — PID 1, runlevels, telinit, shutdown, halt, reboot and poweroff | `30_foundation` |
| `tar` | 1.35 | Creates, lists and extracts tar archives | `20_selfhost`, named again by `30_foundation` |
| `tzdata` | 2026f | IANA time zone database — musl reads /usr/share/zoneinfo natively | `41_system` |
| `util-linux` | 2.42.4 | Miscellaneous system utilities for Linux | `30_foundation` |
| `util-linux-login` | 2.42.4 | util-linux's login, built against PAM: the console login that registers an elogind session | `41_system` |
| `which` | 2.26 | Shows the full path of a command | `30_foundation` |

### base-libs

Low-level C libraries that the base system links. 17 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `acl` | 2.4.0 | Utilities to administer Access Control Lists, which are used to define more fine-grained discretionary access rights for files and directories | `30_foundation` |
| `attr` | 2.6.0 | Utilities to administer the extended attributes on filesystem objects | `30_foundation` |
| `basu` | 0.2.1 | sd-bus library extracted from systemd (no-systemd sd-bus provider) | `41_system` |
| `keyutils` | 1.6.3 | Tools to control the Linux key management system | `41_system` |
| `libbsd` | 0.12.2 | Functions commonly found on BSD systems, such as strlcpy() | `41_system` |
| `libcap` | 2.78 | Implements the user-space interfaces to the POSIX 1003.1e capabilities | `30_foundation` |
| `libcap-ng` | 0.9.6 | Alternate POSIX capabilities library (required by openvpn 2.6+) | `30_foundation` |
| `libedit` | 20260512 | NetBSD line editor with history, key bindings and tab completion | `41_system` |
| `libffi` | 3.8.2 | Portable foreign function interface library | `30_foundation` |
| `libmd` | 1.3.0 | Message Digest functions from BSD systems | `41_system` |
| `libxdg-basedir` | 1.2.3 | A small C library for the XDG Base Directory specification | `41_system` |
| `ncurses` | 6.6 | System V Release 4.0 curses emulation library | `20_selfhost` (as a dependency), named again by `30_foundation` |
| `newt` | 0.52.25 | Programming library for color text-mode widget UIs (provides libnewt for nmtui) | `41_system` |
| `popt` | 1.19 | Popt libraries which are used by some programs to parse command-line options | `41_system` |
| `readline` | 8.3 | GNU readline library | `20_selfhost` (as a dependency), named again by `30_foundation` |
| `skalibs` | 2.16.0.0 | skarnet's general-purpose C library, under utmps, execline and s6 | `30_foundation` |
| `slang` | 2.3.3 | S-Lang library — multi-platform programmer's library for text-mode UIs (newt dep) | `41_system` |

### auth

Authentication, authorisation, accounts and directory services. 29 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `accountsservice` | 26.27.3 | D-Bus service for querying and changing user accounts (org.freedesktop.Accounts) | `41_system` |
| `cracklib` | 2.10.4 | Password-strength checking library, with its small English word dictionary packed | `41_system` |
| `cyrus-sasl` | 2.1.28 | SASL authentication library — the mechanism loader mbsync authenticates through | `30_foundation` |
| `cyrus-sasl-xoauth2` | 0.2 | The XOAUTH2 SASL mechanism — what mbsync authenticates with where a provider has withdrawn app passwords | `41_system` |
| `elogind` | 255.27 | Standalone logind: seats, sessions, login1 on the system bus, pam_elogind and libelogind | `41_system` |
| `fprintd` | 1.94.5 | The fingerprint daemon and its PAM module, so a reader can unlock a session | `41_system` |
| `kaccounts-integration` | 26.12.0 | Online accounts for KDE: the KAccounts library, its QML module, the Online Accounts settings page and the kded module | `43_toolkits` |
| `kaccounts-providers` | 26.12.0 | Online account providers for KAccounts — Google, ownCloud and Nextcloud | `43_toolkits` |
| `kldap` | 26.12.0 | KDE PIM LDAP client libraries for address lookup, and the ldap:// KIO worker | `43_toolkits` |
| `krb5` | 1.22.5 | Kerberos 5 authentication libraries and tools | `41_system` |
| `kwallet-pam` | 6.8.4 | PAM module that unlocks the KDE wallet with the login password | `50_desktop` |
| `libaccounts-glib` | 1.27.git20250603 | Accounts database library for GLib — accounts, providers and services that applications share | `41_system` |
| `libaccounts-qt` | 1.17 | Accounts database library for Qt 6 — the Qt interface to libaccounts-glib | `43_toolkits` |
| `libfprint` | 1.94.100 | Fingerprint reader drivers | `41_system` |
| `libpwquality` | 1.4.5 | Password quality checking and random password generation library, over cracklib | `41_system` |
| `oath-toolkit` | 2.6.15 | One-time passwords from the command line — HOTP and TOTP | `41_system` |
| `openldap` | 2.6.16 | The LDAP client library and the ldapsearch family of tools | `30_foundation` |
| `pam` | 1.7.4 | Linux Pluggable Authentication Modules (libpam + pam_unix against /etc/shadow) | `41_system` |
| `pam_u2f` | 1.4.0 | PAM module for FIDO2 and U2F security keys, in no PAM stack until you add it | `41_system` |
| `polkit` | 128 | Authorization framework for unprivileged processes (NetworkManager, fwupd, bolt, fprintd) | `41_system` |
| `sddm` | 0.21.0 | Display manager — the QML login greeter, run on kwin_wayland | `50_desktop` |
| `shadow` | 4.20.5 | Password and user-account management programs | `30_foundation` |
| `signon-kwallet-extension` | 26.12.0 | signond extension that keeps the credentials of online accounts in KWallet | `43_toolkits` |
| `signon-plugin-oauth2` | 0.25 | OAuth 1.0 and 2.0 authentication plugin for signond | `43_toolkits` |
| `signon-ui` | 0.17.git20231016 | signond's browser dialog: shows a provider's sign-in page for an OAuth login | `43_toolkits` |
| `signond` | 8.61 | Single sign-on daemon — stores credentials and runs authentication plugins over D-Bus for its clients | `43_toolkits` |
| `sudo` | 1.9.17p2 | Runs commands as root or another user by policy, logging each command and its arguments | `41_system` |
| `turnstile` | 0.1.11 | Per-user service manager launcher: login tracking, the runtime directory and a backend per user | `41_system` |
| `utmps` | 0.1.3.4 | utmp and wtmp for musl — the utmpx library and the utmpd and wtmpd daemons behind it | `30_foundation` |

### boot

Everything before userspace: the kernel, microcode, firmware for the host, bootloader and EFI
tooling; and perf, built from the kernel's source. 26 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `acpica` | 20261217 | ACPI Component Architecture tools — the iasl ASL compiler, acpidump and acpixtract | `41_system` |
| `dtc` | 1.8.1 | The device tree compiler, and libfdt — what qemu needs for arm and riscv | `41_system` |
| `efibootmgr` | 18 | Lists, adds and reorders EFI boot entries | `41_system` |
| `efivar` | 39 | Read and write EFI variables — the library efibootmgr needs | `41_system` |
| `firmware-amd` | 20261224 | AMD device firmware from linux-firmware — amdgpu and radeon graphics, the NPU, the security processor, and AMD CPU microcode | `41_system` |
| `firmware-broadcom` | 20261224 | Broadcom and Cypress device firmware from linux-firmware — brcmfmac Wi-Fi, Bluetooth, and NetXtreme Ethernet | `41_system` |
| `firmware-intel` | 20261224 | Intel device firmware from linux-firmware — i915 and Xe graphics, iwlwifi Wi-Fi, Bluetooth, IPU cameras, the NPU, the ISH sensor hub | `41_system` |
| `firmware-map` | 20261224 | Which firmware port ships each file of linux-firmware — what kdos firmware sync reads | `41_system` |
| `firmware-mediatek` | 20261224 | MediaTek, Ralink, Marvell and TI device firmware from linux-firmware — mt76 and mwifiex Wi-Fi and Bluetooth, and the smaller network cards | `41_system` |
| `firmware-misc` | 20261224 | Device firmware from linux-firmware no vendor port takes — sound amplifiers, server networking, TV tuners, USB serial adapters | `41_system` |
| `firmware-nvidia` | 20261224 | NVIDIA GPU firmware from linux-firmware — the signed and GSP blobs nouveau needs from second-generation Maxwell on | `41_system` |
| `firmware-nvidia-live` | 20261224 | The part of NVIDIA's firmware the installation medium has room for — GeForce GTX 950 to RTX 40, for nouveau | `41_system` |
| `firmware-qualcomm` | 20261224 | Qualcomm and Atheros device firmware from linux-firmware — ath9k to ath12k Wi-Fi, Bluetooth, and the Qualcomm accelerators | `41_system` |
| `firmware-realtek` | 20261224 | Realtek device firmware from linux-firmware — rtw88 and rtw89 Wi-Fi, Bluetooth, and r8169 Ethernet | `41_system` |
| `fwupd` | 2.1.10 | Daemon and client for updating device firmware | `42_graphics` |
| `fwupd-efi` | 1.9 | The EFI program fwupd boots into to hand a firmware capsule to the machine's firmware | `41_system` |
| `fwupd-snapshot` | 20261210 | The LVFS firmware metadata as of a KDOS release, for fwupd's offline kdos-snapshot remote | `42_graphics` |
| `gnu-efi` | 4.0.4 | GNU EFI library | `41_system` |
| `intel-ucode` | 20261110 | Intel processor microcode, bundled for early loading | `41_system` |
| `limine` | 12.11.3 | BIOS and UEFI bootloader and boot manager | `41_system` |
| `linux` | 7.4 | Linux kernel | `60_kernel` |
| `linux-firmware` | 20261224 | All of linux-firmware, as the vendor ports that split it: Intel, AMD, NVIDIA, Realtek, MediaTek, Broadcom, Qualcomm and the rest | `41_system` |
| `memtest86plus` | 9.10 | Standalone memory tester that runs outside the operating system | `41_system` |
| `perf` | 7.4 | The kernel's own profiler: sampling, counters, tracepoints and BPF | `41_system` |
| `sof-firmware` | 2026.09.2 | Intel Sound Open Firmware DSP firmware and topologies | `41_system` |
| `wireless-regdb` | 2026.12.31 | Signed wireless regulatory database — without it the kernel applies the restrictive world domain | `41_system` |

### toolchain

The native compilers, the linker, the C library, and the LLVM family. 39 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `argp-standalone` | 1.4.1 | Standalone version of arguments parsing functions from GLIBC | `30_foundation` |
| `bindgen` | 0.73.2 | Generates Rust FFI bindings from C and C++ headers | `31_compilers` |
| `binutils` | 2.47 | A collection of binary tools | `20_selfhost`, named again by `30_foundation` |
| `bison` | 3.8.2 | The GNU Bison parser generator | `30_foundation` |
| `bmake` | 20260912 | NetBSD make, portable — the make that BSD-style makefiles need | `41_system` |
| `cbindgen` | 0.29.4 | A project for generating C bindings from Rust code | `31_compilers` |
| `clang` | 23.1.6 | The C/C++ compiler, plus clangd, clang-tidy and clang-format | `31_compilers` |
| `clang21` | 21.1.8 | Clang 21 libraries and compiler, installed under /usr/lib/llvm21 for zig | `31_compilers` |
| `compiler-rt` | 23.1.6 | clang's runtime libraries — builtins, the profile runtime and UndefinedBehaviorSanitizer | `31_compilers` |
| `crubit` | 0.20261104 | Crubit's cc_bindings_from_rs, which writes C++ headers for calling Rust crates, and its C++ support library | `40_lang` |
| `elfutils` | 0.197 | utilities and libraries for handling ELF files | `30_foundation` |
| `flex` | 2.7.13 | Lexical analyser generator | `30_foundation` |
| `fortify-headers` | 3.0.2 | Standalone _FORTIFY_SOURCE implementation for musl, as overlay headers | `20_selfhost`, named again by `30_foundation` |
| `gcc` | 16.2.0 | The GNU compiler collection | `20_selfhost`, named again by `30_foundation` |
| `gperf` | 3.3 | Generates a perfect hash function from a key set | `30_foundation` |
| `ispc` | 1.32.0 | Intel SPMD Program Compiler — C-like SIMD kernels compiled for SSE, AVX and AVX-512, with a runtime dispatcher | `41_system` |
| `libclc` | 23.1.6 | Library requirements of the OpenCL C programming language | `40_lang` |
| `libintl` | 1.0 | GNU libintl — the gettext runtime musl does not carry in libc | `30_foundation` |
| `libunwind` | 23.1.6 | LLVM libunwind, installed under /usr/lib/llvm-libunwind beside the system libunwind | `31_compilers` |
| `libunwind-nongnu` | 1.8.3 | The libunwind library — call-chain unwinding of this process, another one over ptrace, or a core file | `40_lang` |
| `lld` | 23.1.6 | Linker from the LLVM project | `31_compilers` |
| `lld21` | 21.1.8 | LLD 21 libraries and linker, installed under /usr/lib/llvm21 for zig | `31_compilers` |
| `lldb` | 23.1.6 | Debugger from the LLVM project, for C, C++, Rust and Zig | `41_system` |
| `llvm` | 23.1.6 | Compiler infrastructure libraries and tools from the LLVM project | `31_compilers` |
| `llvm21` | 21.1.8 | LLVM 21, installed under /usr/lib/llvm21 beside the system LLVM for zig | `31_compilers` |
| `m4` | 1.4.21 | GNU implementation of the traditional Unix macro processor | `20_selfhost`, named again by `30_foundation` |
| `make` | 4.4.1 | GNU make utility | `30_foundation` |
| `musl` | 1.2.6 | musl C standard library and dynamic linker | `20_selfhost`, named again by `30_foundation` |
| `musl-fts` | 1.2.7 | Implementation of fts(3) for musl libc | `30_foundation` |
| `musl-ldd` | 1.2.5 | LDD script for Musl | `40_lang` |
| `musl-locales` | 20260425 | A locale command and message catalogues for musl | `40_lang` |
| `musl-obstack` | 1.2.3 | Obstack standalone library | `30_foundation` |
| `musl-rpmatch` | 1.0 | Implementation of rpmatch(3) for musl libc | `30_foundation` |
| `nasm` | 3.02 | The Netwide Assembler, a portable 80x86 assembler | `30_foundation` |
| `openmp` | 23.1.6 | LLVM's OpenMP runtime, libomp — what clang -fopenmp links | `31_compilers` |
| `patchelf` | 0.19.3 | Utility to modify ELF executables | `30_foundation` |
| `spirv-llvm-translator` | 23.1.2 | Tool and library for translation between LLVM IR and SPIR-V | `41_system` |
| `swig` | 4.5.1 | Generate scripting interfaces to C/C++ code | `30_foundation` |
| `yasm` | 1.3.0 | Assembler for the x86 and AMD64 instruction sets, a rewrite of NASM | `30_foundation` |

### buildtools

Build systems and build helpers. 24 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `autoconf` | 2.73 | Programs for producing shell scripts that can automatically configure source code | `30_foundation` |
| `autoconf-archive` | 2026.11.11 | The AX_* m4 macros a configure.ac reaches for and autoconf does not carry | `40_lang` |
| `automake` | 1.20 | Programs for generating Makefiles for use with Autoconf | `30_foundation` |
| `buildsystem` | 1.10 | NetSurf shared build framework (Makefile fragments used by libnsgif and friends) | `40_lang` |
| `cargo-c` | 0.10.28 | Cargo subcommand to build and install C-ABI-compatible dynamic and static libraries | `31_compilers` |
| `ccache` | 4.14.4 | Compiler cache | `30_foundation` |
| `ccache-manual` | 4.14.4 | The ccache manual page | `31_compilers` |
| `cmake` | 4.5.1 | Cross-platform build-system generator | `30_foundation` |
| `corrosion` | 0.6.1 | The CMake bridge that builds a cargo crate as a CMake target | `40_lang` |
| `gn` | 0.2616 | Chromium's meta-build system, which writes ninja files from BUILD.gn | `40_lang` |
| `grass-sass` | 0.13.4 | Sass compiler command line, written in Rust | `40_lang` |
| `intltool` | 0.51.0 | An internationalization tool used for extracting translatable strings from source files | `30_foundation` |
| `itstool` | 2.0.7 | Translates XML documents with PO files | `30_foundation` |
| `kbuild` | 0.1.9998.3660 | kBuild, the makefile framework and its make, kmk, that VirtualBox builds with | `40_lang` |
| `libtool` | 2.6.2 | The GNU generic library support script | `30_foundation` |
| `meson` | 1.12.1 | Build system that generates Ninja build files | `30_foundation` |
| `muon` | 0.7.0 | An implementation of the meson build system in C99, with a built-in ninja — the build system pkgconf is built with | `30_foundation` |
| `ninja` | 1.13.2 | Low-level build system that runs generated build files | `30_foundation` |
| `pkgconf` | 3.0.11 | Package compiler and linker metadata toolkit | `30_foundation` |
| `sassc` | 3.6.2 | Sass compiler command line, over libsass | `41_system` |
| `scons` | 4.11.1 | Python-based build tool (gpsd builds with it) | `40_lang` |
| `setconf` | 0.7.8 | Utility for changing settings in configuration files | `40_lang` |
| `unifdef` | 2.12 | Selectively remove C preprocessor conditionals | `40_lang` |
| `util-macros` | 1.20.2 | X.Org Autotools macros | `40_lang` |

### lang

Language implementations, plus the modules of any language that has no module shelf of its own. 29
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `R` | 4.6.2 | Language and environment for statistics, with the recommended packages | `42_graphics` |
| `bwidget` | 1.10.1 | High-level Tk widgets written in pure Tcl: trees, notebooks, combo boxes, dialogs | `42_graphics` |
| `cabal-install` | 3.18.2.0 | The cabal command — builds and installs Haskell packages | `31_compilers` |
| `duktape` | 2.7.0 | Embeddable JavaScript engine (polkit's rule engine) and its duk command-line interpreter | `40_lang` |
| `ecl` | 26.5.5 | Embeddable Common Lisp — a Common Lisp that compiles through C, as a program and a library | `41_system` |
| `esbuild` | 0.28.2 | JavaScript and TypeScript bundler and minifier | `40_lang` |
| `ghc` | 9.12.4 | The Glasgow Haskell Compiler, its libraries and GHCi | `31_compilers` |
| `go` | 1.27.5 | The Go programming language toolchain (with bootstrap) | `31_compilers` |
| `guile` | 3.0.11 | Scheme implementation GnuCash and Aisleriot embed, with guild | `41_system` |
| `lua` | 5.5.1 | Lightweight programming language designed for extending applications | `30_foundation` |
| `lua54` | 5.4.9 | Lua 5.4, installed beside Lua 5.5 for software that requires 5.4 | `30_foundation` |
| `lua54-luaexpat` | 1.5.2 | Expat XML parser binding for Lua 5.4 — Prosody reads XMPP stanzas with it | `30_foundation` |
| `lua54-luafilesystem` | 1.9.0 | stat, mkdir and readdir for Lua 5.4 | `30_foundation` |
| `lua54-luasec` | 1.3.2 | TLS for LuaSocket on Lua 5.4 — Prosody encrypts its connections with it | `30_foundation` |
| `lua54-luasocket` | 3.1.0 | TCP, UDP and DNS for Lua 5.4 — Prosody's transport | `30_foundation` |
| `luajit` | 20261117 | Just-in-time compiler and drop-in replacement for Lua | `40_lang` |
| `nodejs` | 26.15.1 | JavaScript runtime built on Chrome's V8 JavaScript engine | `31_compilers` |
| `ocaml` | 5.5.2 | The OCaml native and bytecode compilers, runtime and standard library | `40_lang` |
| `ocaml-facile` | 1.1.4 | Constraint programming library for OCaml, the solver behind Kalzium's equation balancer | `40_lang` |
| `openjdk` | 25.0.5.1 | OpenJDK, the Java Development Kit: the JVM, the compiler and the class library (LTS) | `42_graphics` |
| `quickjs-ng` | 0.18.0 | Small embeddable JavaScript engine: the qjs interpreter, the qjsc compiler and libqjs | `40_lang` |
| `ruby` | 4.0.10 | The Ruby programming language | `31_compilers` |
| `rust` | 1.100.1 | The Rust compiler, with cargo, clippy, rustdoc and rustfmt | `31_compilers` |
| `tcl` | 9.1.0 | The Tcl scripting language — the interpreter yosys and weechat embed | `41_system` |
| `tk` | 9.1.0 | Tk, the GUI toolkit for Tcl — wish and libtcl9tk, drawn through X11 under Xwayland | `42_graphics` |
| `typescript-go` | 7.0.2 | TypeScript 7, the TypeScript compiler written in Go | `40_lang` |
| `vala` | 0.56.19 | Vala compiler and vapigen — C#-like language compiled to GObject C | `41_system` |
| `yarn` | 4.19.0 | JavaScript package manager, the Berry line | `40_lang` |
| `zig` | 0.16.0 | General-purpose programming language and toolchain | `31_compilers` |

### devtools

Debuggers, tracers, profilers, analysers, linters, language servers and developer utilities. 51
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `accessibility-inspector` | 26.12.0 | Accessibility inspector — browse the AT-SPI tree a program shows to screen readers | `44_apps` |
| `antlr2` | 2.7.7 | ANTLR 2 parser generator — the antlr tool and the C++ runtime library | `42_graphics` |
| `bcc` | 0.37.0 | The BPF Compiler Collection library, USDT probe support and the libbpf-tools tracers | `40_lang` |
| `bpftool` | 7.8.1 | Inspect and manage BPF programs and maps, and generate BPF skeletons | `40_lang` |
| `bpftrace` | 0.27.1 | High-level tracing language for eBPF, for tracing inside the kernel | `41_system` |
| `capstone` | 5.0.9 | Disassembly engine library (rizin disassembles with it) | `40_lang` |
| `castxml` | 0.8.0 | C++ declarations as XML, read by Clang — the parser behind pygccxml | `40_lang` |
| `cppcheck` | 2.22.0 | Static analyser for C and C++ that looks for undefined behaviour and bugs the compiler does not report | `41_system` |
| `cutter` | 2.5.0 | Reverse engineering in a window — disassembly, control-flow graphs, hex and debugging over rizin | `43_toolkits` |
| `delta` | 0.23.0 | A syntax-highlighting pager for git, diff, and grep output | `41_system` |
| `difftastic` | 0.72.0 | Syntax-aware structural diff | `40_lang` |
| `dwarves` | 1.32 | pahole and the DWARF tools — encodes the kernel's BTF type information | `60_kernel` |
| `gdb` | 18.1 | GNU Debugger | `41_system` |
| `gef` | 2026.01 | GDB extension with context, heap and ROP views | `41_system` |
| `gopls` | 0.24.0 | The Go language server | `40_lang` |
| `heaptrack` | 1.5.0 | Heap memory profiler — records every allocation of a program and shows leaks, peaks and who allocated | `44_apps` |
| `hotspot` | 1.6.0 | Window for the perf profiler — records a program and shows flame graphs, timelines and hot source lines | `44_apps` |
| `hurl` | 8.1.0 | Runs HTTP requests and their assertions from a plain-text file | `40_lang` |
| `hyperfine` | 2.0.0 | Statistical command-line benchmarking with warmup and outliers | `40_lang` |
| `imhex` | 1.38.1 | Hex editor for reverse engineering — pattern language, disassembler, diffing and data inspectors | `42_graphics` |
| `just` | 1.59.0 | A command runner for project-specific recipes | `40_lang` |
| `kapptemplate` | 26.12.0 | Project template generator — KDE Frameworks, Kirigami, plasmoid and KParts skeletons for a new program | `44_apps` |
| `kcachegrind` | 26.12.0 | Profile data visualiser for Callgrind and Cachegrind — call graphs, treemaps and annotated source | `44_apps` |
| `kde-dev-scripts` | 26.12.0 | KDE developer scripts — include and moc fixers, extractrc, export-header generation and uncrustify settings | `44_apps` |
| `kde-dev-utils` | 26.12.0 | KUIViewer for Qt Designer .ui files, its part and thumbnailer, and the kpartloader test tool | `44_apps` |
| `kdebugsettings` | 26.12.0 | Turns the Qt logging categories of KDE programs on and off | `44_apps` |
| `kdevelop-pg-qt` | 2.4.0 | LL(1) parser generator, for KDevelop's QMake project manager | `43_toolkits` |
| `kirigami-gallery` | 26.12.0 | Gallery of every Kirigami component, for developers of Kirigami applications | `44_apps` |
| `libbpf` | 1.8.0 | The userspace side of BPF — load a program, read a map | `40_lang` |
| `libtraceevent` | 1.9.0 | Parser for the kernel's ftrace event format | `40_lang` |
| `libtracefs` | 1.8.3 | API for the tracefs filesystem | `40_lang` |
| `ltrace` | 0.8.1 | Library call tracer | `40_lang` |
| `massif-visualizer` | 26.12.0 | Viewer for Valgrind Massif heap profiles — memory use over time, peak snapshots and allocation trees | `44_apps` |
| `plasma-sdk` | 6.8.4 | Plasma development tools — plasmoidviewer, lookandfeelexplorer, themeexplorer, iconexplorer, engineexplorer and kqml | `44_apps` |
| `rizin` | 0.9.1 | Reverse-engineering framework — disassembler and binary analysis in the terminal | `41_system` |
| `ruff` | 0.17.6 | The Python linter and formatter, as the ruff command and the Python module that runs it | `40_lang` |
| `rust-analyzer` | 2026.11.30 | The Rust language server | `40_lang` |
| `rz-ghidra` | 0.9.0 | Ghidra's decompiler for rizin and Cutter — turns machine code of many processors back into C | `44_apps` |
| `selenium-webdriver-at-spi` | 0.git20261013 | KDE's WebDriver over AT-SPI2: drives and reads Qt applications through their accessibility tree | `44_apps` |
| `shellcheck` | 0.11.0 | Static analysis for sh and bash scripts — quoting, word splitting and portability | `41_system` |
| `shfmt` | 3.14.1 | Shell parser, formatter and linter | `40_lang` |
| `strace` | 7.4 | System call tracer | `40_lang` |
| `tinyxxd` | 1.3.17 | xxd — hex dump and its reverse, as a small standalone program | `40_lang` |
| `tokei` | 15.0.0 | Counts lines of code by language | `40_lang` |
| `tree-sitter` | 0.27.2 | The parser library and CLI — grammars compiled here, never fetched | `40_lang` |
| `umbrello` | 26.12.0 | UML modeller — class, sequence, state and entity diagrams, code import and code generation | `44_apps` |
| `universal-ctags` | 6.2.1 | Source-code tag index generator | `41_system` |
| `valgrind` | 3.28.0 | Instrumentation framework for memory debugging and profiling | `40_lang` |
| `xh` | 0.26.3 | Command-line HTTP client | `41_system` |
| `zeal` | 0.9.2 | Offline documentation browser — searchable API docsets for languages and libraries | `44_apps` |
| `zls` | 0.16.0 | The Zig language server | `40_lang` |

### vcs

Version control and diff/merge tools. 11 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `gh` | 2.106.0 | Official GitHub command-line client | `40_lang` |
| `git` | 2.56.1 | Distributed version control system | `30_foundation` |
| `git-cola` | 4.20.1 | Git GUI for staging, committing and reviewing, with the git-dag history viewer | `44_apps` |
| `git-lfs` | 3.8.1 | Git extension that stores large files out of band | `40_lang` |
| `jujutsu` | 0.47.1 | Git-compatible version control system with an operation log | `40_lang` |
| `kdiff3` | 1.12.6 | Two- and three-way file and folder comparison and merge | `44_apps` |
| `kompare` | 26.12.0 | Diff and patch viewer — side-by-side differences, applying hunks, and a part other programs embed | `44_apps` |
| `lazygit` | 0.66.3 | Terminal UI for git commands | `40_lang` |
| `libgit2` | 1.9.8 | Portable, linkable C implementation of the Git core methods | `30_foundation` |
| `libkomparediff2` | 26.12.0 | Diff parsing and models, for KDevelop's patch review | `43_toolkits` |
| `tig` | 2.6.1 | ncurses interface for reading a git repository | `40_lang` |

### editors

Text editors, IDEs, notebooks and REPLs. 18 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `emacs` | 31.1 | GNU Emacs: the extensible, customisable text editor and Lisp environment, drawing natively on Wayland through GTK 3 | `44_apps` |
| `geany` | 2.1 | GTK programmer's editor — syntax highlighting, symbols, build commands | `44_apps` |
| `ghostwriter` | 26.12.0 | Markdown editor — distraction-free writing with a live preview, outline, statistics and export | `44_apps` |
| `helix` | 25.07.1 | Modal terminal text editor with tree-sitter syntax and language-server support (Rust) | `41_system` |
| `ipython` | 9.19.1 | Interactive Python shell | `41_system` |
| `jupyterlab` | 4.6.6 | JupyterLab and Jupyter Notebook — computational notebooks served locally to the web browser | `41_system` |
| `kate` | 26.12.0 | KDE advanced text editor — tabs, split views, LSP, projects, search, terminal | `44_apps` |
| `kdev-php` | 26.12.0 | PHP language support for KDevelop — parser, semantic highlighting, code completion and PHPUnit tests | `44_apps` |
| `kdev-python` | 26.12.0 | Python 3 language support for KDevelop — parser, code completion, the pdb debugger and documentation files | `44_apps` |
| `kdevelop` | 26.12.0 | The KDE IDE for C, C++ and more, with libclang code analysis | `43_toolkits` |
| `kimagemapeditor` | 26.12.0 | HTML image-map editor — draw clickable regions over an image and write the map markup | `44_apps` |
| `lite-xl` | 2.1.8 | Text editor written in Lua, drawn with SDL3 and no toolkit | `44_apps` |
| `micro` | 2.0.15 | Terminal text editor with familiar keybindings and mouse support (Go) | `41_system` |
| `nano` | 9.3 | Small terminal text editor in the manner of Pico, with syntax colouring | `41_system` |
| `neovim` | 0.12.6 | Extensible Vim-based text editor with Lua plugins and tree-sitter | `41_system` |
| `novelwriter` | 26.3.1 | novelWriter: a plain-text editor for planning and writing novels, built from many small documents | `44_apps` |
| `qt-creator` | 21.0.0 | The Qt IDE for C++, QML and Python, with a clangd code model | `44_apps` |
| `spyder` | 6.1.9 | The scientific Python IDE: editor, IPython console, variable explorer and plots | `44_apps` |

### doctools

Documentation toolchains, man pages, markup converters and TeX typesetting. 28 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `asciidoc` | 10.2.1 | Text document format for short documents, articles, books and UNIX man pages | `30_foundation` |
| `asciidoctor` | 2.0.26 | AsciiDoc processor in Ruby — HTML, DocBook and manual pages from .adoc | `31_compilers` |
| `cmark` | 0.31.2 | CommonMark reference implementation: libcmark and the cmark converter | `40_lang` |
| `discount` | 3.0.2.0 | Markdown to HTML library and converter — libmarkdown and markdown | `40_lang` |
| `docbook-xml` | 4.5 | Document type definitions for verification of XML data files against the DocBook rule set | `30_foundation` |
| `docbook-xsl` | 1.79.2 | XML stylesheets for Docbook-xml transformations | `30_foundation` |
| `doxygen` | 1.18.0 | Documentation system for C++, C, Java, Objective-C, Python, IDL, PHP, C# | `30_foundation` |
| `fig2dev` | 3.2.9a | Converts Xfig drawings to EPS, PDF, SVG, PNG, LaTeX, PSTricks, TikZ and other formats | `41_system` |
| `go-md2man` | 2.0.7 | Converts Markdown to roff manual pages | `40_lang` |
| `groff` | 1.25.0 | The roff typesetting system — troff, nroff, eqn, tbl, pic and the PDF, PostScript and HTML output devices | `41_system` |
| `gtk-doc` | 1.37.1 | The m4 macro and gtk-doc.make that GNOME-lineage autotools projects include | `40_lang` |
| `help2man` | 1.49.3 | Turns a program's own --help into a man page | `30_foundation` |
| `lowdown` | 3.2.1 | Markdown translator to roff manual pages, HTML and LaTeX | `41_system` |
| `lyx` | 2.5.3 | Document processor that writes LaTeX — structure-first editing with typeset output | `44_apps` |
| `man-pages` | 6.20 | Linux kernel and C library manual pages — system calls, library functions, devices, file formats, overviews | `40_lang` |
| `mandoc` | 1.14.6 | Compact suite of tools for BSD mdoc and man formatting | `30_foundation` |
| `opensp` | 1.5.2 | SGML and XML parser library and the onsgmls, osx, ospam, ospcat, ospent and osgmlnorm tools | `41_system` |
| `pandoc` | 3.14 | Converts between markup formats — Markdown, HTML, LaTeX, DOCX, ODT, EPUB and more | `31_compilers` |
| `scdoc` | 1.11.5 | Simple man page generator for POSIX systems written in C99 | `30_foundation` |
| `sgml-common` | 0.6.3 | Creating and maintaining centralized SGML catalogs | `30_foundation` |
| `smu` | 1.5 | Markdown to HTML in one C file | `40_lang` |
| `texinfo` | 7.3 | Programs for reading, writing, and converting info pages | `30_foundation` |
| `texlive` | 20260301 | TeX, LaTeX, pdfTeX, XeTeX, LuaTeX, MetaPost, BibTeX and dvips from TeX Live 2026, with a curated texmf tree | `42_graphics` |
| `texlive-doc` | 20260301 | The English manuals and examples of every TeX Live 2026 package the texlive port ships, for texdoc | `42_graphics` |
| `texstudio` | 4.9.10 | LaTeX editor — completion, live PDF preview with SyncTeX, spelling and grammar checking | `44_apps` |
| `typst` | 0.15.1 | Markup-based typesetting system | `40_lang` |
| `xmlto` | 0.0.29 | Front-end to an XSL toolchain | `30_foundation` |
| `xmltoman` | 0.6 | Convert manual pages written in XML to groff or HTML | `40_lang` |

### devlibs

General-purpose C and C++ utility libraries with no domain. 37 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `abseil-cpp` | 20260817.0 | Google's C++ common libraries (strings, containers, synchronization, time) | `41_system` |
| `bdwgc` | 8.2.12 | The Boehm conservative garbage collector — w3m allocates through it | `41_system` |
| `boost` | 1.92.0 | Boost C++ libraries — the headers and the compiled components the catalogue links | `41_system` |
| `docopt.cpp` | 0.6.3 | Command-line parser that derives the interface from the usage text | `41_system` |
| `double-conversion` | 3.4.0 | Binary-decimal and decimal-binary routines for IEEE doubles (Qt6 dep) | `41_system` |
| `fast-double-parser` | 0.8.1 | Header-only C++ parser from decimal strings to doubles, several times faster than strtod | `41_system` |
| `fmt` | 12.2.1 | The C++ formatting library std::format was standardised from | `41_system` |
| `gflags` | 2.3.1 | Google's C++ command-line flags library | `41_system` |
| `glog` | 0.7.1 | Google's C++ logging library, with gflags for its command-line switches | `41_system` |
| `gtest` | 1.18.0 | GoogleTest and GoogleMock — the C++ unit-test and mocking frameworks | `41_system` |
| `highway` | 1.4.0 | Performance-portable SIMD library with runtime CPU dispatch | `41_system` |
| `immer` | 0.9.1 | Immutable and persistent data structures for C++ (headers) | `41_system` |
| `jemalloc` | 5.4.0 | A malloc that holds fragmentation down under many threads | `41_system` |
| `lager` | 0.1.3 | Value-oriented unidirectional data-flow architecture for C++ (headers) | `41_system` |
| `libdaemon` | 0.14 | C library for writing UNIX daemons (avahi dependency) | `41_system` |
| `libsass` | 3.6.6 | C/C++ implementation of the Sass stylesheet compiler | `41_system` |
| `libtommath` | 1.3.0 | Multiple-precision integers — tcl bundles a renamed copy and yosys needs the real one | `41_system` |
| `liburcu` | 0.15.7 | Userspace RCU — required by xfsprogs, no --disable option exists | `41_system` |
| `marisa` | 0.3.1 | MARISA, a static and space-efficient trie: compact string dictionaries with prefix, predictive and reverse lookup | `41_system` |
| `microsoft-gsl` | 5.0.1 | Microsoft's Guidelines Support Library — span, not_null and the other C++ Core Guidelines types, headers only | `41_system` |
| `mustache` | 4.1 | Kainjow Mustache, a header-only Mustache template engine for C++11 | `41_system` |
| `onetbb` | 2023.2.0 | oneAPI Threading Building Blocks: task-parallel C++ runtime | `42_graphics` |
| `pcre2` | 10.49 | Perl Compatible Regular Expressions library, version 2 | `30_foundation` |
| `pystring` | 1.2.0 | C++ functions with the behaviour of Python's string methods | `41_system` |
| `range-v3` | 0.12.0 | The header-only C++ ranges library C++20 ranges grew from | `41_system` |
| `re2` | 2025.11.05 | Google's linear-time regular expression library, with full Unicode properties from ICU | `41_system` |
| `rinutils` | 0.10.3 | Header-only C utility macros shared by Shlomi Fish's solvers | `41_system` |
| `rttr` | 0.9.6 | Run-time type reflection library for C++ | `41_system` |
| `sfsexp` | 1.4.1 | Small, fast S-expression parsing and printing library in C | `41_system` |
| `simde` | 0.8.2 | Portable implementations of SIMD intrinsics, header-only | `41_system` |
| `sparsehash` | 2.0.4 | Memory-efficient C++ hash map and set templates | `41_system` |
| `spdlog` | 1.17.0 | C++ logging library, over the system fmt | `41_system` |
| `talloc` | 2.6.0 | Hierarchical reference-counted memory pool library from Samba | `41_system` |
| `tevent` | 0.17.4 | Samba's event loop library on talloc — samba-util and the ndr libraries build on it | `41_system` |
| `uthash` | 2.4.0 | A hash table for C structures (header-only) | `41_system` |
| `xxhash` | 0.8.4 | Non-cryptographic hash algorithm library | `20_selfhost` (as a dependency) |
| `zug` | 0.1.2 | Transducers for C++ (headers) | `41_system` |

### formats

Data-format and serialisation libraries (XML, JSON, YAML, TOML, INI, RDF, protobuf, thrift), plus
data query and convert tools. 35 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `cereal` | 1.3.2 | Header-only C++ serialisation — bpftrace's BTF cache format | `41_system` |
| `cjson` | 1.7.19 | cJSON, a small ANSI C JSON parser (mosquitto links it) | `41_system` |
| `dotconf` | 1.4.1 | Configuration file parser (speech-dispatcher dependency) | `41_system` |
| `expat` | 2.11.0 | A stream oriented C library for parsing XML | `30_foundation` |
| `fx` | 40.0.2 | Interactive viewer and processor for JSON and YAML | `41_system` |
| `gumbo-parser` | 0.14.1 | HTML5 parsing library in C | `41_system` |
| `inih` | r63 | Tiny C library for parsing INI files (exiv2, xfsprogs and imv read their configuration with it) | `41_system` |
| `iniparser` | 4.3.2 | Small C library for parsing INI files | `41_system` |
| `jansson` | 2.15.1 | C library for encoding/decoding/manipulating JSON (NetworkManager dep) | `41_system` |
| `jq` | 1.8.2 | Command-line JSON processor | `41_system` |
| `json-c` | 0.19 | JSON implementation in C | `41_system` |
| `json-glib` | 1.10.8 | JSON parser/serializer library built on GLib (used by xdg-desktop-portal) | `41_system` |
| `jsoncpp` | 1.9.8 | JSON for C++ — recoll stores its index metadata through it | `41_system` |
| `libconfig` | 1.8.3 | Structured configuration file library for C and C++ | `41_system` |
| `libfyaml` | 0.9.6 | Complete YAML 1.2 parser and emitter library, and the fy-tool command | `41_system` |
| `libxml2` | 2.15.4 | Contains libraries and utilities used for parsing XML files | `30_foundation` |
| `libxmlb` | 0.3.30 | Library to help create and query binary XML blobs | `41_system` |
| `libxslt` | 1.1.45 | XSLT libraries used for extending libxml2 libraries to support XSLT files | `30_foundation` |
| `miller` | 6.23.1 | awk for CSV, TSV and JSON — named fields instead of column numbers | `41_system` |
| `nlohmann-json` | 3.12.0 | JSON for Modern C++, header-only | `41_system` |
| `protobuf` | 36.2 | Protocol Buffers — Google's language-neutral data interchange format | `41_system` |
| `protobuf-c` | 1.5.2 | Protocol Buffers for C — the runtime library and the protoc-gen-c code generator | `41_system` |
| `pugixml` | 1.16 | Light XML parser — libkiwix reads its OPDS catalogues with it | `41_system` |
| `rapidjson` | 1.1.0 | Header-only JSON parser and generator for C++ | `41_system` |
| `raptor2` | 2.0.16 | Raptor RDF syntax library — RDF/XML, Turtle and N-Triples parsers and serialisers | `41_system` |
| `thrift` | 0.25.0 | Apache Thrift — the IDL compiler, the C++ library and the Python module; GNU Radio's ControlPort transport | `41_system` |
| `tinyxml` | 2.6.2 | Small C++ XML parser (TinyXML 1) | `41_system` |
| `tinyxml2` | 11.0.0 | Small C++ XML parser (TinyXML-2) | `41_system` |
| `tomlplusplus` | 3.5.1 | TOML parser and serializer for C++17 | `41_system` |
| `visidata` | 3.5 | Terminal spreadsheet for tabular files | `42_graphics` |
| `xerces-c` | 3.3.0 | Validating XML parser library in C++ (DOM, SAX, schema) | `41_system` |
| `yajl` | 2.1.0 | Yet Another JSON Library — small, event-driven C JSON parser | `41_system` |
| `yaml` | 0.2.7 | C library for parsing and emitting YAML | `30_foundation` |
| `yaml-cpp` | 0.9.0 | YAML 1.2 parser and emitter for C++ | `41_system` |
| `yq` | 4.54.3 | Portable YAML / JSON / TOML / XML processor (Go, Mike Farah) | `41_system` |

### database

Database engines, embedded key-value stores, database servers, clients and full-text indexes. 15
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `db` | 5.3.28 | Berkeley DB — the embedded key/value database library, with its C++ binding and db_* utilities | `41_system` |
| `duckdb` | 2.0.1 | In-process SQL database that queries CSV, JSON and Parquet files directly | `41_system` |
| `gdbm` | 1.26 | The GNU Database Manager | `30_foundation` |
| `leveldb` | 1.23 | Embedded key-value store from Google: sorted keys, snapshots and atomic write batches in a directory of files | `41_system` |
| `libspatialite` | 5.1.0 | SpatiaLite — spatial SQL for SQLite, as a library and as mod_spatialite | `41_system` |
| `lmdb` | 0.9.37 | Lightning Memory-Mapped Database: an embedded B+tree key-value store, and its mdb_* tools | `41_system` |
| `postgresql` | 19.0 | PostgreSQL relational database server | `41_system` |
| `recoll` | 1.46.2 | One full-text index across PDFs, ODT, EPUB, mail and source, with a search window | `44_apps` |
| `sqlite` | 3540100 | Self-contained, serverless, transactional SQL database engine | `30_foundation` |
| `sqlitebrowser` | 3.13.1 | DB Browser for SQLite — create, browse, edit and query SQLite databases | `44_apps` |
| `tdb` | 1.4.15 | Trivial database library and tdbtool — Samba's databases, Rhythmbox's metadata cache, libcanberra's sound cache | `41_system` |
| `unixodbc` | 2.3.14 | The ODBC driver manager KiCad and LibreOffice Base connect to databases through | `41_system` |
| `usql` | 0.21.6 | Command-line SQL client for PostgreSQL, SQLite and other databases | `41_system` |
| `valkey` | 9.2.2 | In-memory key-value store — the BSD continuation of Redis | `41_system` |
| `xapian-core` | 2.1.0 | The search engine library recoll indexes into | `41_system` |

### archiver

Compression libraries and archive tools. 31 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `7zip` | 26.06 | Packs and unpacks 7z, zip, rar, tar, iso, cab, deb, rpm and disk images, with 7-Zip's 7zz | `41_system` |
| `ark` | 26.12.0 | Archive manager — browse, extract and create tar, zip, 7z and compressed archives | `44_apps` |
| `brotli` | 1.2.1 | Brotli compression library | `30_foundation` |
| `bzip2` | 1.0.8 | Block-sorting compressor: libbz2 and the bzip2, bunzip2 and bzcat commands | `30_foundation` |
| `c-blosc` | 1.21.7 | Blosc: a blocking, shuffling compressor for binary data — OpenVDB's grid codec | `41_system` |
| `cabextract` | 1.12 | Extract Microsoft cabinet (.cab) files | `41_system` |
| `cpio` | 2.15 | Copies files into and out of cpio and tar archives | `41_system` |
| `lhasa` | 0.6.0 | Free LHA/LZH archive library and lha extractor — MilkyTracker's .lha module archives | `41_system` |
| `libaec` | 1.1.8 | Adaptive Entropy Coding library and its libsz drop-in replacement for SZIP | `41_system` |
| `libarchive` | 3.8.10 | Multi-format archive and compression library, with bsdtar, bsdcpio, bsdcat and bsdunzip | `30_foundation` |
| `libdeflate` | 1.26 | DEFLATE/zlib/gzip compression library | `41_system` |
| `libmspack` | 0.12alpha | Library for Microsoft compression formats — CAB, CHM, HLP, LIT, KWAJ, SZDD | `41_system` |
| `libzip` | 1.12.1 | C library for reading and writing zip archives | `41_system` |
| `lz4` | 1.11.1 | LZ4 compression library and command-line tool | `30_foundation` |
| `lzip` | 1.26 | Lossless data compressor for the .lz format | `41_system` |
| `lzo` | 2.10 | LZO real-time data compression library | `30_foundation` |
| `minizip` | 1.4 | Read and write ZIP archives: the minizip library from zlib's contrib | `41_system` |
| `minizip-ng` | 4.2.2 | Zip archive manipulation library, the zlib-ng fork of minizip | `41_system` |
| `ouch` | 0.8.3 | Compresses and decompresses many archive formats with one command | `41_system` |
| `par2cmdline-turbo` | 1.5.0 | PAR2 recovery files with SIMD-accelerated Reed-Solomon coding | `41_system` |
| `snappy` | 1.3.1 | Google's fast compressor and decompressor, trading ratio for speed | `41_system` |
| `unshield` | 1.6.2 | Extract InstallShield cabinet (.cab) archives | `41_system` |
| `unzip` | 6.0 | ZIP extraction utilities | `41_system` |
| `wimlib` | 1.14.5 | Library and wimlib-imagex tool for Windows Imaging (WIM) archives | `41_system` |
| `xz` | 5.8.5 | XZ compression utilities | `30_foundation` |
| `zip` | 3.0 | Info-ZIP archive creation utilities | `41_system` |
| `zlib` | 1.4 | Compression library implementing the deflate compression method | `20_selfhost`, named again by `30_foundation` |
| `zlib-ng` | 2.3.3 | zlib data compression with SIMD, under its own zng_ names beside the system zlib | `41_system` |
| `zopfli` | 1.0.3 | Deflate compressor that trades time for size, with zopflipng for PNG files | `41_system` |
| `zstd` | 1.6.0 | Zstandard compression library and tools | `30_foundation` |
| `zziplib` | 0.13.80 | Read files inside ZIP archives through a stdio-like API — MilkyTracker's zipped modules and TeX Live's LuaTeX | `41_system` |

### shells

Interactive shells and their add-ons, terminal multiplexers, and terminal emulators. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `atuin` | 18.25.1 | Shell history in a searchable SQLite database, local only | `41_system` |
| `bash-completion` | 2.18.0 | Programmable completion for the bash shell | `41_system` |
| `byobu` | 7.24 | Text-based window manager and terminal multiplexer | `41_system` |
| `direnv` | 2.38.2 | Loads and unloads environment variables per directory | `41_system` |
| `fish` | 4.9.3 | The friendly interactive shell: autosuggestions, highlighting and completions with no setup | `41_system` |
| `konsole` | 26.12.0 | KDE terminal emulator — tabs, split views, profiles, SSH manager | `43_toolkits` |
| `qmlkonsole` | 26.12.0 | Touch terminal emulator — a Kirigami terminal with a toolbar of special keys | `44_apps` |
| `starship` | 1.27.0 | Configurable shell prompt | `41_system` |
| `tmux` | 3.8a | Terminal multiplexer | `41_system` |
| `yakuake` | 26.12.0 | Drop-down terminal — a Konsole that slides down from the top of the screen on a global shortcut | `44_apps` |
| `zoxide` | 0.10.0 | A cd command that ranks directories by use | `41_system` |
| `zsh` | 5.9.2 | Z shell, with an extensive completion system | `41_system` |

### cli

Command-line productivity utilities: search, view, navigation and text wrangling in the terminal. 20
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aha` | 0.5.1 | ANSI colour escapes to HTML converter | `41_system` |
| `bat` | 0.26.1 | Cat clone with syntax highlighting and Git integration | `41_system` |
| `bitwise` | 0.70 | Bit-level manipulation and base conversion, watched live in the terminal | `41_system` |
| `chezmoi` | 2.74.2 | Manage dotfiles across machines from one source of truth | `41_system` |
| `entr` | 5.9 | Run an arbitrary command when files change | `41_system` |
| `eza` | 0.23.5 | Replacement for ls, with colours and Git status | `41_system` |
| `fd` | 10.5.2 | File finder, an alternative to find | `41_system` |
| `fzf` | 0.75.0 | General-purpose command-line fuzzy finder | `41_system` |
| `glow` | 3.0.0 | Render markdown on the command line | `41_system` |
| `hexyl` | 0.17.0 | Hex viewer that colours bytes by class | `41_system` |
| `lesspipe` | 2.30 | An input filter for less that shows what is inside a file | `41_system` |
| `lnav` | 0.14.1 | Log navigator with SQL over log lines | `41_system` |
| `parallel` | 20261122 | Run shell command lines in parallel across cores and hosts | `41_system` |
| `pv` | 1.12.7 | Pipe viewer — progress, throughput and ETA for any stream | `41_system` |
| `ripgrep` | 16.0.0 | Recursively search directories for a regex pattern | `41_system` |
| `ripgrep-all` | 0.10.10 | ripgrep that also searches inside PDFs, archives and spreadsheets | `44_apps` |
| `sd` | 1.1.0 | Find-and-replace, a sed alternative for the common case | `41_system` |
| `tealdeer` | 1.9.1 | Example-first help — the tldr pages, pre-seeded and never fetched | `41_system` |
| `tree` | 2.3.2 | Display directory contents as a tree in a terminal | `41_system` |
| `ttyper` | 1.6.0 | Terminal touch-typing practice with per-key statistics | `41_system` |

### files

File managers, disk-usage analysers, duplicate finders and file locators. 17 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `dolphin` | 26.12.0 | File manager — tabs, split views, places, previews, a terminal panel and devices | `43_toolkits` |
| `dolphin-plugins` | 26.12.0 | Dolphin plugins — Git status overlays and actions, Makefile targets and ISO image mounting | `44_apps` |
| `duf` | 0.9.1 | Disk usage and free space, in the manner of df | `41_system` |
| `dust` | 1.2.8 | Disk usage as a tree, a du alternative (Rust) | `41_system` |
| `filelight` | 26.12.0 | Disk usage — folders drawn as concentric rings, sized by what they hold | `44_apps` |
| `kdf` | 26.12.0 | Disk free — mounted filesystems, their usage and mount points, with a tray mounter | `44_apps` |
| `kfind` | 26.12.0 | File finder — search by name, type, date, size and contents, with a results view | `44_apps` |
| `krename` | 5.0.2.git20261231 | Batch file renamer — counters, find and replace, photo dates, audio tags and PDF details in the new names | `44_apps` |
| `krokiet` | 12.0.2 | Krokiet — find duplicate files, similar pictures, videos and music, empty folders and broken files | `44_apps` |
| `krusader` | 2.9.0 | Twin-panel file manager — archives, remote folders, folder compare and synchronise, batch rename | `44_apps` |
| `lf` | 42 | Terminal file manager (Go, single binary) | `41_system` |
| `mc` | 4.8.33 | Norton-style two-panel terminal file manager (GNU Midnight Commander) | `41_system` |
| `ncdu` | 2.11.1 | Disk usage analyser with an ncurses interface | `41_system` |
| `plocate` | 1.1.25 | Finds a file by name in a prebuilt index, per user and without a setgid bit | `41_system` |
| `qdirstat` | 2.0.1 | Disk usage as a tree and a treemap, with cleanup actions | `44_apps` |
| `rdfind` | 1.8.0 | Find duplicate files and replace them with hardlinks or symlinks | `41_system` |
| `yazi` | 26.9.1 | Asynchronous terminal file manager with image previews | `44_apps` |

### sysmon

Process, resource and system-information monitors. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bottom` | 0.15.0 | Graphical process and system monitor for the terminal, as btm | `41_system` |
| `btop` | 1.4.8 | A monitor for system resources | `41_system` |
| `fastfetch` | 2.72.0 | System information tool, with the KDOS banner config | `44_apps` |
| `htop` | 3.5.3 | Interactive process viewer | `41_system` |
| `iotop` | 1.33 | A top-like utility for I/O (C rewrite) | `41_system` |
| `kinfocenter` | 6.8.4 | Info Center — the hardware, graphics, firmware security, network, energy and distribution pages of System Settings | `50_desktop` |
| `ksystemlog` | 26.12.0 | System log viewer — syslog, kernel, authentication, cron, CUPS and Samba logs in tabs, with filters | `44_apps` |
| `ksystemstats` | 6.8.4 | Plasma's sensor daemon — CPU, memory, disks, network, GPUs, power and hardware sensors over D-Bus | `50_desktop` |
| `nvtop` | 3.4.0 | GPU utilisation from DRM fdinfo — top for every vendor's GPU | `42_graphics` |
| `plasma-systemmonitor` | 6.8.4 | Plasma System Monitor — sensor pages, history charts and the process table, over ksystemstats | `50_desktop` |
| `procs` | 0.14.12 | A ps replacement | `41_system` |
| `resources` | 1.10.2 | System monitor for CPU, memory, GPU, NPU, disks, network, battery and processes (GTK 4) | `44_apps` |

### hardware

Device access, bus and sensor tools, power management, and Bluetooth. 34 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `antimicrox` | 3.6.2 | AntiMicroX — use a gamepad as the keyboard and mouse, with a profile of button mappings per game or program | `44_apps` |
| `bluez` | 5.88 | Bluetooth protocol stack for Linux | `41_system` |
| `bolt` | 0.9.11 | Thunderbolt device manager, so a dock behind firmware security is authorised | `41_system` |
| `ddcutil` | 3.0.2 | Brightness, contrast and input source of an external monitor over DDC/CI | `42_graphics` |
| `dmidecode` | 3.7 | Prints the SMBIOS table in readable form | `41_system` |
| `freeipmi` | 1.6.20 | IPMI tools and libraries — sensors, event log, power control and serial-over-LAN for server BMCs and IPMI power supplies | `41_system` |
| `hidapi` | 0.16.0 | HID device access — CMSIS-DAP debuggers and instruments speak it | `41_system` |
| `hwdata` | 0.414 | Hardware identification and configuration data | `41_system` |
| `hwloc` | 2.16.0 | Portable hardware locality — the CPU, cache, NUMA and device topology, with lstopo | `42_graphics` |
| `i2c-tools` | 4.4 | i2cdetect, i2cget, i2cset and the SMBus library, over /dev/i2c-* | `41_system` |
| `iio-sensor-proxy` | 3.9 | IIO sensors to D-Bus — accelerometer, ambient light, compass and proximity for screen rotation and auto-brightness | `41_system` |
| `libcec` | 8.1.7 | HDMI-CEC control library for Pulse-Eight adapters and the kernel CEC framework, with cec-client | `41_system` |
| `libftdi` | 1.5 | Library for FTDI USB serial and JTAG bridge chips | `41_system` |
| `libgpiod` | 2.3.2 | The chardev GPIO ABI — gpioset, gpioget and gpiomon | `41_system` |
| `libgusb` | 0.4.9 | GLib wrapper around libusb, with a GObject device and context API | `41_system` |
| `libpciaccess` | 0.19 | Generic PCI device access library | `41_system` |
| `libserialport` | 0.1.2 | Enumerate and open a serial port, portably | `41_system` |
| `libusb` | 1.0.30 | User-space USB device access library | `41_system` |
| `libusb-compat` | 0.1.9 | The libusb-0.1 API over libusb-1.0, for programs still written against usb.h | `41_system` |
| `lirc` | 0.10.2 | Infrared remote control daemon, client library and tools — lircd, irexec, irw, liblirc_client and the Python bindings | `42_graphics` |
| `lm-sensors` | 3.6.2 | Hardware sensor readings — temperatures, fans and voltages from hwmon | `41_system` |
| `numactl` | 2.0.19 | NUMA policy library (libnuma) and the numactl, numastat and migratepages tools | `41_system` |
| `nut` | 2.8.5 | UPS and inverter monitoring that shuts the machine down before the battery runs out | `41_system` |
| `pciutils` | 3.15.0 | Set of programs for listing PCI devices | `41_system` |
| `plasma-thunderbolt` | 6.8.4 | Thunderbolt page of System Settings and the new-device notifier, over boltd | `50_desktop` |
| `powerman` | 2.4.4 | Controls remote power distribution units and BMCs over telnet, serial, HTTP, Redfish and SNMP | `41_system` |
| `powertop` | 2.16.1 | Power consumption diagnosis and tuning tool | `41_system` |
| `solaar` | 1.1.20 | Pairs Logitech wireless keyboards and mice, shows their battery and sets their buttons, scrolling and DPI | `44_apps` |
| `switcheroo-control` | 3.0 | D-Bus service that tells launchers which GPU is discrete, so an application can be started on it | `42_graphics` |
| `thermald` | 2.5.13 | Intel thermal daemon — keeps a laptop off its throttle point under load | `41_system` |
| `tlp` | 1.11.0 | Laptop power saving — pure shell over /sys, no daemon | `41_system` |
| `tlp-pd` | 1.11.0 | TLP's power-profiles daemon — serves org.freedesktop.UPower.PowerProfiles over TLP's profiles | `42_graphics` |
| `upower` | 1.91.5 | D-Bus daemon for power-related stats and policy (battery, AC, suspend hints) | `41_system` |
| `usbutils` | 020 | Utilities used to display information about USB devices | `41_system` |

### input

Input-device libraries, keyboard data, input methods and on-screen keyboards. 31 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `anthy-unicode` | 1.0.0.20260213 | Japanese kana-kanji conversion engine, the maintained Anthy fork | `50_desktop` |
| `fcitx5` | 5.1.24 | Input method framework, Wayland only on KDOS | `50_desktop` |
| `fcitx5-anthy` | 5.1.12 | Japanese input for fcitx5, via anthy-unicode | `50_desktop` |
| `fcitx5-chewing` | 5.1.13 | Chewing input for fcitx5: Zhuyin (Bopomofo) phonetic input for Traditional Chinese, through libchewing | `50_desktop` |
| `fcitx5-chinese-addons` | 5.1.16 | Pinyin, shuangpin and table input for fcitx5 | `50_desktop` |
| `fcitx5-configtool` | 5.1.17 | Fcitx 5 settings — the System Settings input-method page and fcitx5-config-qt | `50_desktop` |
| `fcitx5-gtk` | 5.1.8 | Fcitx 5 input-method modules for GTK 3 and GTK 4 | `50_desktop` |
| `fcitx5-hangul` | 5.1.11 | Korean input for fcitx5, via libhangul | `50_desktop` |
| `fcitx5-m17n` | 5.1.9 | m17n input for fcitx5: Indic, Southeast Asian and 60 other languages' input methods | `50_desktop` |
| `fcitx5-qt` | 5.1.17 | Fcitx 5 input-method module and helper libraries for Qt 6 | `50_desktop` |
| `fcitx5-rime` | 5.1.17 | Rime input for fcitx5: Chinese through Rime's schemas, Luna Pinyin, Bopomofo and Cangjie among them | `50_desktop` |
| `fcitx5-sayura` | 5.1.7 | Sinhala input for fcitx5, the Sayura phonetic method | `50_desktop` |
| `fcitx5-table-extra` | 5.1.13 | Chinese table input methods for fcitx5: Cangjie, Quick, Array 30, Boshiamy, Zhengma, Wubi 98 and Cantonese | `50_desktop` |
| `fcitx5-table-other` | 5.1.8 | Table input methods for fcitx5: Indic, Amharic, Arabic, Cyrillic, IPA, LaTeX and emoji | `50_desktop` |
| `fcitx5-unikey` | 5.1.13 | Vietnamese input for fcitx5 through Unikey: Telex, VNI and VIQR, with a Qt 6 macro editor | `50_desktop` |
| `libchewing` | 0.13.1 | Chewing, the intelligent Zhuyin (Bopomofo) phonetic input method library for Traditional Chinese, with its dictionaries | `41_system` |
| `libei` | 1.6.0 | Emulated input: libei for clients, libeis for compositors, liboeffis for the RemoteDesktop portal | `42_graphics` |
| `libevdev` | 1.14.0 | Wrapper library for kernel evdev input devices | `41_system` |
| `libhangul` | 0.2.0 | Hangul input processing library | `50_desktop` |
| `libime` | 1.1.18 | Pinyin and table input method engine library for fcitx5 | `50_desktop` |
| `libinput` | 1.32.0 | Input device handling for Wayland compositors: pointer acceleration, gestures, touchpads and tablets | `41_system` |
| `librime` | 1.18.0 | The Rime input method engine: schema-driven Chinese input (pinyin, zhuyin, Cangjie, stroke) for fcitx5-rime | `41_system` |
| `libwacom` | 2.20.1 | The tablet database libinput reads to pair a stylus with its pad and tell a pen display from a tablet | `41_system` |
| `libxkbcommon` | 1.13.2 | Keymap compiler and support library, with its Wayland tools and xkbcommon-x11 | `42_graphics` |
| `m17n-db` | 1.8.20 | The m17n database: input methods, character properties and font tables for m17n-lib | `41_system` |
| `m17n-lib` | 1.8.7 | Multilingual text library: the m17n input method engine and text layout over m17n-db | `41_system` |
| `mtdev` | 1.1.7 | Translates every kernel multitouch event variant to the slotted type B protocol | `41_system` |
| `plasma-keyboard` | 6.8.4 | Plasma's on-screen keyboard — a Wayland input method over Qt Virtual Keyboard, for the session and the login screen | `50_desktop` |
| `rime-data` | 2026.12.06 | Rime's preset schemas and dictionaries: Luna Pinyin, Terra Pinyin, Bopomofo, Cangjie 5 and Stroke | `41_system` |
| `spacenavd` | 1.4 | The 6-DoF 3D mouse daemon — serves 3Dconnexion devices to libspnav clients over /run/spnav.sock | `41_system` |
| `xkeyboard-config` | 2.48 | Keyboard configuration database (keymap data, used by libxkbcommon) | `41_system` |

### mobile

Phones, media players and cameras over USB or the network. 15 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `android-file-transfer` | 4.6 | An Android phone's storage in a window, as a FUSE directory (aft-mtp-mount) and in the aft-mtp-cli shell | `44_apps` |
| `android-tools` | 37.0.1 | Android platform tools — adb, fastboot, and the sparse-image and boot-image utilities | `41_system` |
| `gphoto2` | 2.5.32 | Tethered capture and card download from a prompt | `44_apps` |
| `ifuse` | 1.2.1 | FUSE filesystem that mounts an iPhone's or iPad's media and app documents | `41_system` |
| `kamera` | 26.12.0 | camera:/ KIO worker and settings module for gPhoto2 digital cameras | `44_apps` |
| `kdeconnect` | 26.12.0 | Files, clipboard, notifications and media control between this machine and a phone, over the LAN or Bluetooth | `44_apps` |
| `libgphoto2` | 2.5.34 | Drive a camera over PTP — the udev rules already grant the class | `42_graphics` |
| `libgpod` | 0.8.3 | Library to read and write the music database of an iPod classic, nano and shuffle | `41_system` |
| `libimobiledevice` | 1.4.0 | Library and idevice* tools that speak the iPhone and iPad protocols: pairing, backup, files, syslog | `41_system` |
| `libimobiledevice-glue` | 1.3.3 | Common socket, thread and utility code shared by the libimobiledevice libraries | `41_system` |
| `libmtp` | 1.1.23 | Talk MTP to a phone or a player — the class gphoto2 cannot reach | `41_system` |
| `libplist` | 2.8.1 | Apple property list library and plistutil — binary, XML, JSON and OpenStep plists | `41_system` |
| `libtatsu` | 1.1.1 | Client for Apple's Tatsu Signing Server, as used to restore and personalise iOS devices | `41_system` |
| `libusbmuxd` | 2.1.1 | Client library for usbmuxd, with iproxy and inetcat to tunnel TCP to an iOS device | `41_system` |
| `usbmuxd` | 1.1.1.20251206 | USB multiplexing daemon that carries every connection to an iPhone or iPad over its cable | `41_system` |

### disk

Block devices: partitioning, RAID, LVM, block encryption, SMART, NVMe, recovery, image writing and
async I/O. 34 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `caligula` | 0.5.0 | Writes an image to a removable disk, with a progress display and a verify pass | `41_system` |
| `cryptsetup` | 2.8.9 | Used to set up transparent encryption of block devices using the kernel crypto API | `41_system` |
| `ddrescue` | 1.30 | Image a failing disk with a resumable mapfile | `41_system` |
| `f3` | 10.0 | Tests a flash drive's real capacity, detecting counterfeit drives | `41_system` |
| `gnome-disk-utility` | 46.1 | Partition, format, encrypt, image and benchmark drives over udisks2 (GTK 3) | `44_apps` |
| `gparted` | 1.8.1 | Create, resize, move, copy and check partitions and filesystems | `44_apps` |
| `gptfdisk` | 1.0.10 | A text-mode partitioning tool that works on GUID Partition Table (GPT) disks | `41_system` |
| `hdparm` | 9.65 | Set and read ATA power management, spindown and secure erase | `41_system` |
| `impression` | 3.8.0 | Write a disk image to a USB drive or memory card | `44_apps` |
| `isoimagewriter` | 26.12.0 | ISO Image Writer — writes a disk image to a USB stick, checking a known distribution's signature | `44_apps` |
| `kpmcore` | 26.12.0 | KDE Partition Manager core: partition and filesystem backend with a polkit root helper | `43_toolkits` |
| `libaio` | 0.3.113 | The Linux-native asynchronous I/O facility (aio) library | `41_system` |
| `libatasmart` | 0.19 | ATA S.M.A.R.T. reading and parsing library | `41_system` |
| `libblockdev` | 3.6.0 | Library for manipulating block devices: partitions, filesystems, LVM, MD RAID, crypto, NVMe | `43_toolkits` |
| `libbytesize` | 2.12 | Library for working with arbitrarily large sizes in bytes | `41_system` |
| `libiscsi` | 1.20.3 | Userspace iSCSI initiator library and client tools (iscsi-ls, iscsi-inq, iscsi-swp) | `41_system` |
| `libnvme` | 1.16.2 | C library for NVM Express on Linux | `41_system` |
| `libstoragemgmt` | 1.12.0 | Storage array and local disk management library, the lsmd plugin daemon and lsmcli | `41_system` |
| `liburing` | 2.15 | Linux kernel io_uring access library | `41_system` |
| `lvm2` | 2.03.44 | Logical volume management tools | `41_system` |
| `mdadm` | 4.6 | Linux software RAID management | `41_system` |
| `ndctl` | 85 | Userspace tools and libraries for NVDIMM, DAX and CXL devices (ndctl, daxctl, cxl) | `41_system` |
| `nvme-cli` | 3.3 | NVMe management — the drive's log pages, SMART data and self-tests | `41_system` |
| `partclone` | 0.3.56 | Filesystem-aware imaging — copies the used blocks and skips the rest | `41_system` |
| `parted` | 3.8 | Disk partitioning and partition resizing tool | `41_system` |
| `partitionmanager` | 26.12.0 | Partition editor — create, resize, move, copy, check and format partitions and file systems | `44_apps` |
| `plasma-disks` | 6.8.4 | Drive health monitor — reads SMART through smartctl and warns before a disk fails | `50_desktop` |
| `smartmontools` | 7.5 | SMART attribute reporting and disk self-tests | `41_system` |
| `testdisk` | 7.3pre20260819 | Recover lost partitions and, as photorec and the QPhotoRec window, deleted files | `44_apps` |
| `thin-provisioning-tools` | 1.3.4 | thin_check and its family, without which LVM refuses to activate a thin pool | `41_system` |
| `ubdsrv` | 1.9 | ublk userspace block devices — libublksrv, and the ublk tool with its loop, null, NBD and NFS targets | `41_system` |
| `udisks2` | 2.12.0 | Disk management daemon and D-Bus API for toolkit applications | `43_toolkits` |
| `veracrypt` | 1.26.31 | Create and mount encrypted volumes and containers, TrueCrypt-compatible | `44_apps` |
| `volume_key` | 0.3.12 | Library for manipulating storage volume encryption keys and storing them separately from volumes to handle forgotten passphrases | `43_toolkits` |

### filesystem

Filesystem utilities, FUSE, and network or encrypted filesystems. 21 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `btrfs-progs` | 7.3 | Btrfs filesystem utilities | `41_system` |
| `cifs-utils` | 7.9 | mount.cifs and the SMB/CIFS userspace helpers | `41_system` |
| `dosfstools` | 4.2 | Various utilities for use with the FAT family of file systems | `41_system` |
| `e2fsprogs` | 1.47.4 | Utilities for the ext2, ext3 and ext4 filesystems | `41_system` |
| `erofs-utils` | 1.9.4 | Tools for the EROFS read-only filesystem KDOS packs are built as | `41_system` |
| `exfatprogs` | 1.4.5 | exFAT filesystem utilities (mkfs, fsck, label) | `41_system` |
| `f2fs-tools` | 1.16.0 | Tools to create, check and resize an F2FS filesystem | `41_system` |
| `fuse` | 3.18.3 | The Filesystem in Userspace library (libfuse 3) and the setuid fusermount3 mount helper | `41_system` |
| `gocryptfs` | 2.7.0 | An encrypted directory that syncs as ordinary files | `41_system` |
| `hfsprogs` | 540.1.3 | Apple HFS+ filesystem tools — mkfs.hfsplus and fsck.hfsplus, from Apple's diskdev_cmds | `41_system` |
| `jfsutils` | 1.1.15 | JFS filesystem utilities — mkfs.jfs, fsck.jfs, jfs_tune and the debugger | `41_system` |
| `libnfs` | 8.1.0 | Userspace NFS v3/v4 client library — Kodi's nfs:// sources, and the nfs-ls, nfs-cp and nfs-cat tools | `41_system` |
| `mtools` | 4.0.50 | Collection of utilities for DOS disks in Unix | `41_system` |
| `nfs-utils` | 3.2.1 | NFS client and server utilities | `41_system` |
| `nilfs-utils` | 2.3.1 | NILFS2 filesystem utilities — mkfs.nilfs2, the cleaner daemon, nilfs-resize and snapshot tools | `41_system` |
| `ntfs-3g` | 2026.11.30 | NTFS driver and the ntfsprogs filesystem utilities | `41_system` |
| `plasma-vault` | 6.8.4 | Plasma Vaults — encrypted gocryptfs folders opened and closed from the tray, with offline-only vaults | `50_desktop` |
| `squashfs-tools` | 4.7.5 | Tools to create and extract squashfs filesystems | `41_system` |
| `sshfs` | 3.7.7 | Mount a remote directory over SSH with FUSE | `41_system` |
| `udftools` | 2.3 | UDF filesystem tools — mkudffs, udffsck, udflabel, wrudf and the packet-writing helpers | `41_system` |
| `xfsprogs` | 7.3.0 | XFS filesystem utilities | `41_system` |

### optical

CD, DVD and Blu-ray burning, mastering and CD reading or ripping. 16 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `audex` | 26.12.0 | CD ripper — audio CDs to FLAC, Ogg, Opus or MP3, with CDDB lookup and naming schemes | `44_apps` |
| `audiocd-kio` | 26.12.0 | audiocd:/ KIO worker — browse audio CDs and rip them to WAV, FLAC, Ogg Vorbis, Opus or MP3 | `44_apps` |
| `brasero` | 3.12.4 | GNOME disc burner and copier — data, audio and video CDs and DVDs | `43_toolkits` |
| `cdparanoia` | 10.2 | Paranoia III audio CD ripper and its libcdda_interface and libcdda_paranoia libraries | `41_system` |
| `cdrdao` | 1.2.6 | Disc-at-once CD writer — audio CDs, CD-TEXT and exact copies | `41_system` |
| `dvd+rw-tools` | 7.1 | growisofs and friends — DVD and Blu-ray writing, formatting and media inspection | `41_system` |
| `k3b` | 26.12.0 | KDE disc burner — data, audio and video CDs, DVDs and Blu-ray, copies and rips | `44_apps` |
| `libburn` | 1.5.8 | Library for writing data to optical media | `41_system` |
| `libcdio` | 2.4.0 | CD-ROM and ISO 9660 access — audio CDs for mpv, mpd and GStreamer | `41_system` |
| `libcdio-paranoia` | 10.2+2.0.2 | Audio CD reading that verifies and repairs — cd-paranoia, and CD audio in mpv and mpd | `41_system` |
| `libcue` | 2.4.4 | CUE sheet parser library | `41_system` |
| `libdiscid` | 0.7.0 | MusicBrainz disc ID library — reads an audio CD's table of contents | `41_system` |
| `libisoburn` | 1.5.8.pl02 | Frontend for libburn and libisofs which enables creation and expansion of ISO-9660 filesystems | `41_system` |
| `libisofs` | 1.5.8.pl02 | Library for creating and manipulating ISO 9660 filesystem images | `41_system` |
| `libkcddb` | 26.12.0 | KDE CDDB client library — audio CD track names for K3b | `43_toolkits` |
| `xfburn` | 0.8.0 | GTK 3 disc burner over libburn — data and audio CDs, DVDs and ISO images | `44_apps` |

### crypto

Cryptographic libraries, PKCS#11, smartcards and TPM. 32 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `argon2` | 20190702 | Argon2 password hashing library and command-line tool | `41_system` |
| `botan` | 3.14.1 | C++ cryptography and TLS library, version 3 | `41_system` |
| `ccid` | 1.8.4 | USB CCID and ICCD smart card reader driver for pcsc-lite | `41_system` |
| `gnutls` | 3.8.14 | Libraries and userspace tools which provide a secure layer over a reliable transport layer | `41_system` |
| `gpgme` | 2.3.1 | C library that allows cryptography support to be added to a program | `43_toolkits` |
| `gpgmepp` | 2.2.0 | The C++ binding to GnuPG Made Easy | `43_toolkits` |
| `libassuan` | 3.0.2 | Inter process communication library used by some of the other GnuPG related packages | `41_system` |
| `libcbor` | 0.15.0 | CBOR parser — libfido2's wire format for talking to a security key | `41_system` |
| `libfido2` | 1.17.0 | FIDO2/U2F over USB and NFC — what an ed25519-sk SSH key talks to | `41_system` |
| `libgcrypt` | 1.12.4 | A general purpose crypto library based on the code used in GnuPG | `41_system` |
| `libgpg-error` | 1.61 | Library that defines common error values for all GnuPG components | `41_system` |
| `libksba` | 1.9.1 | Library for X.509 certificates and CMS (Cryptographic Message Syntax) | `41_system` |
| `libp11` | 0.4.21 | PKCS#11 wrapper library, with the OpenSSL pkcs11 engine and provider for hardware tokens | `41_system` |
| `libsodium` | 1.0.22 | Cryptography library with NaCl's API, portable | `41_system` |
| `libtasn1` | 4.21.0 | Portable C library that encodes and decodes DER/BER data following an ASN.1 schema | `41_system` |
| `libtpms` | 0.10.3 | A software TPM 1.2 and 2.0 as a library — the TPM inside swtpm | `41_system` |
| `mbedtls` | 3.6.8 | Mbed TLS: a small TLS and cryptography library, the 3.6 long-term line | `41_system` |
| `nettle` | 4.0 | Low-level cryptographic library | `41_system` |
| `npth` | 1.8 | Portable POSIX/ANSI-C based library for Unix platforms which provides non-preemptive priority-based scheduling for multiple threads of execution (multithreading) inside event-driven applications | `41_system` |
| `nspr` | 4.41 | Netscape Portable Runtime — the platform layer under NSS | `41_system` |
| `nss` | 3.134 | Mozilla Network Security Services — TLS, PKCS #11 and certificate libraries | `41_system` |
| `opensc` | 0.27.1 | The PKCS#11 module for PIV, CAC, OpenPGP and national eID smart cards, and the tools to manage them | `41_system` |
| `openssl` | 4.1.1 | Management tools and libraries relating to cryptography | `30_foundation` |
| `openssl3` | 3.5.10 | OpenSSL 3 runtime libraries for programs built against libssl.so.3 | `30_foundation` |
| `p11-kit` | 0.26.6 | Provides a way to load and enumerate PKCS #11 (a Cryptographic Token Interface Standard) modules | `41_system` |
| `pcsc-lite` | 2.5.5 | PC/SC smart card middleware — the pcscd daemon and libpcsclite | `41_system` |
| `qca` | 2.3.12 | Qt Cryptographic Architecture for Qt 6, with the OpenSSL, GnuPG and SASL providers | `43_toolkits` |
| `qca-qt5` | 2.3.12 | Qt Cryptographic Architecture for Qt 5, with the OpenSSL, GnuPG and SASL providers | `43_toolkits` |
| `qgpgme` | 2.2.0 | The Qt 6 binding to GnuPG Made Easy | `43_toolkits` |
| `swtpm` | 0.10.2 | A software TPM for virtual machines — qemu's -tpmdev emulator backend | `41_system` |
| `tpm2-tools` | 5.8 | The tpm2_* commands — seal a LUKS key to the chip and unseal it at boot | `41_system` |
| `tpm2-tss` | 4.2.3 | The TPM2 software stack — what talks to the chip that can hold a disk key | `41_system` |

### security

Security applications: GnuPG and front-ends, password and secret managers, certificates, scanners,
forensics and audit. 32 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `afflib` | 3.7.23 | Advanced Forensic Format (AFF) image library, the aff tools and affuse | `41_system` |
| `age` | 1.3.2 | File encryption tool | `41_system` |
| `aircrack-ng` | 1.7 | 802.11 Wi-Fi auditing and diagnosis tools | `42_graphics` |
| `clamav` | 1.5.5 | Anti-virus toolkit — clamscan, the clamd daemon, sigtool and the libclamav scanning engine | `41_system` |
| `gnupg` | 2.5.25 | GNU Privacy Guard — OpenPGP encryption and signing | `43_toolkits` |
| `john` | 1.9.0.jumbo1 | John the Ripper password hash cracker | `41_system` |
| `keepassxc` | 2.8.0 | Password manager — KeePass databases, TOTP, SSH agent, browser integration and the Secret Service | `44_apps` |
| `keepsecret` | 26.12.0 | Secret Service browser — the collections and passwords any provider keeps for the session | `44_apps` |
| `keysmith` | 26.12.0 | One-time password generator — TOTP and HOTP codes for two-factor sign-in, kept encrypted | `44_apps` |
| `kgpg` | 26.12.0 | GnuPG key manager — keys, signing, trust, key servers, and an editor that encrypts text | `44_apps` |
| `kleopatra` | 26.12.0 | Certificate manager and graphical front end to GnuPG — OpenPGP and S/MIME keys, signing and encryption | `44_apps` |
| `ksshaskpass` | 6.8.4 | SSH passphrase prompt for ssh-add and git, keeping passphrases in the session's secret store | `50_desktop` |
| `kwalletmanager` | 26.12.0 | KWallet manager — browse, create and edit wallets and their passwords, with the wallet settings page | `44_apps` |
| `libbfio` | 20260623 | libyal basic file input/output abstraction library — the I/O layer of the libyal image and volume readers | `41_system` |
| `libewf` | 20260924 | Expert Witness Format (E01, Ex01) forensic image library, the ewf tools and ewfmount | `41_system` |
| `libkleo` | 26.12.0 | KDE PIM library for key management and cryptography widgets over GnuPG | `43_toolkits` |
| `libsecret` | 0.21.8.2 | Secret Service client library — stores and looks up passwords over D-Bus | `41_system` |
| `libvhdi` | 20260901 | Virtual Hard Disk (VHD, VHDX) image library, vhdiinfo and vhdimount | `41_system` |
| `libvmdk` | 20260714 | VMware Virtual Disk (VMDK) image library, vmdkinfo and vmdkmount | `41_system` |
| `libvslvm` | 20260901 | Linux LVM2 volume-system library, vslvminfo and vslvmmount — reads logical volumes inside an image | `41_system` |
| `lynis` | 3.1.7 | Host security auditing tool | `41_system` |
| `nmap` | 7.993 | Network exploration tool and security scanner | `41_system` |
| `pass` | 1.7.4 | The git-versioned, gpg-encrypted password store | `43_toolkits` |
| `pass-otp` | 1.2.0 | A one-time password in the password store — pass otp | `44_apps` |
| `pinentry` | 1.3.3 | Collection of simple PIN or pass-phrase entry dialogs which utilize the Assuan protocol | `43_toolkits` |
| `qtkeychain` | 0.18.0 | Qt 6 API for storing passwords in the Secret Service, KWallet or a plain file | `43_toolkits` |
| `sleuthkit` | 4.15.0 | Filesystem forensics tools that read disk images directly | `41_system` |
| `step-ca` | 0.30.2 | Private certificate authority with ACME | `41_system` |
| `step-cli` | 0.31.0 | The step-cli command — creates a CA for step-ca, and requests, renews and inspects certificates | `41_system` |
| `sweeper` | 26.12.0 | Privacy cleaner — clear recent documents, activity history, web history, cookies, caches and thumbnails | `44_apps` |
| `yara` | 4.6.0 | Rule-based pattern matching for classifying files | `41_system` |
| `zenmap` | 7.993 | The GTK front end to nmap: scan profiles, saved results, topology map and scan comparison | `44_apps` |

### containers

Container runtimes, image tools, container networking and sandbox primitives. 21 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aardvark-dns` | 2.1.0 | Authoritative DNS server for container networks (Rust) | `41_system` |
| `bubblewrap` | 0.13.1 | Unprivileged sandboxing tool (bwrap), the sandbox xdg-desktop-portal decodes untrusted icons and sounds in | `41_system` |
| `buildah` | 1.46.1 | Build OCI / Docker container images | `44_apps` |
| `catatonit` | 0.2.1 | Static container init, for podman pods and --init | `41_system` |
| `conmon` | 2.2.1 | OCI container runtime monitor (used by Podman) | `41_system` |
| `containers-common` | 1 | /etc/containers — the engine, storage, registry and image-trust configuration podman, buildah and skopeo share | `41_system` |
| `crun` | 1.31 | OCI container runtime written in C, with a small memory footprint | `41_system` |
| `distrobox` | 1.8.2.6 | Wrapper around podman or docker that creates mutable development containers | `43_toolkits` |
| `flatpak` | 1.18.6 | Sandboxed applications from Flathub and other remotes, installed for one person | `43_toolkits` |
| `fuse-overlayfs` | 1.18 | Implementation of overlay+shiftfs in FUSE for rootless containers | `41_system` |
| `lazydocker` | 0.25.2 | Terminal UI for containers, images and logs | `44_apps` |
| `libseccomp` | 2.6.2 | High-level userspace seccomp interface | `30_foundation` |
| `netavark` | 2.1.0 | Container network stack (network backend for Podman, Rust) | `41_system` |
| `ostree` | 2026.8 | Content-addressed store and transport for file trees, the repository format Flatpak keeps applications in | `43_toolkits` |
| `passt` | 2026_07_28.f8df3f1 | User-mode networking for VMs and containers, unprivileged and without a tap device | `41_system` |
| `podman` | 6.2.1 | Daemonless container engine for OCI containers | `43_toolkits` |
| `podman-compose` | 1.6.0 | Run compose files with podman — the provider behind podman compose | `44_apps` |
| `podman-tui` | 2.0.0 | Terminal UI for podman | `44_apps` |
| `skopeo` | 1.25.2 | Inspect, copy, and sign container images and image registries | `44_apps` |
| `slirp4netns` | 1.3.8 | User-mode networking for unprivileged network namespaces | `41_system` |
| `xdg-dbus-proxy` | 0.1.9 | Filtering D-Bus proxy — the bus a sandboxed WebKitGTK web process is given | `41_system` |

### virt

Virtual machines, their tooling, and remote-desktop and VNC protocols. 30 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aml` | 1.0.0 | Event loop library for main-loop driven Wayland services | `41_system` |
| `freerdp` | 3.34.0 | Remote Desktop Protocol libraries, client and server, and the SDL3 client sdl-freerdp; the RDP engine of Remmina and krdp | `42_graphics` |
| `gtk-vnc` | 1.6.1 | VNC client library and GTK 3 viewer widget, with its PulseAudio bridge — virt-manager's VNC console | `43_toolkits` |
| `krdc` | 26.12.0 | Remote desktop client — VNC, RDP and SPICE viewer with bookmarks, network discovery and SSH tunnels | `44_apps` |
| `krdp` | 6.8.4 | RDP server library and krdpserver, which shares a Plasma desktop over the Remote Desktop Protocol | `43_toolkits` |
| `krfb` | 26.12.0 | Desktop sharing — serve this screen over VNC, through the PipeWire screencast portal on Wayland | `44_apps` |
| `libcacard` | 2.8.2 | Virtual CAC smartcard emulation — the card a SPICE or QEMU guest sees, backed by NSS or a real reader | `41_system` |
| `libnbd` | 1.24.4 | NBD client library and the nbdsh, nbdcopy, nbdinfo, nbddump and nbdfuse tools | `41_system` |
| `libosinfo` | 1.12.0 | Library of operating-system facts for virtualisation — installer media, devices, requirements | `41_system` |
| `libslirp` | 4.9.8 | User-mode networking library (TCP/IP emulator) used by slirp4netns and QEMU | `41_system` |
| `libvirt` | 12.9.0 | Virtualisation API and the libvirtd daemon, driving QEMU/KVM guests, networks and storage; virsh | `43_toolkits` |
| `libvirt-glib` | 5.0.0 | GLib, GObject and GConfig wrappers of the libvirt API, with introspection data and Vala bindings | `43_toolkits` |
| `libvncserver` | 0.9.15 | VNC server and client libraries | `41_system` |
| `moonlight-qt` | 6.2.0 | Moonlight — plays the games of another PC over the network, streamed by Sunshine or NVIDIA GameStream | `44_apps` |
| `nbdkit` | 1.48.1 | NBD server toolkit with pluggable plugins and filters; serves disks to libvirt and QEMU | `41_system` |
| `open-vm-tools` | 13.1.0 | Open VMware Tools — time sync, guest information, shared folders and display resizing for a VMware guest | `42_graphics` |
| `osinfo-db` | 20260812 | The osinfo database: every operating system, installer and virtual device libosinfo knows | `41_system` |
| `osinfo-db-tools` | 1.12.0 | Tools that import, export, validate and locate the osinfo operating-system database | `41_system` |
| `phodav` | 3.2 | WebDAV server library on libsoup, with chezdav — the folder sharing behind spice-gtk's shared directory | `41_system` |
| `qemu` | 11.1.4 | Machine emulator and virtualiser | `43_toolkits` |
| `remmina` | 1.4.44 | Remote desktop client (GTK 3) for RDP, VNC, SPICE and SSH | `44_apps` |
| `spice` | 0.16.0 | SPICE server library — what QEMU links to offer a guest's display, sound and USB to a SPICE client | `42_graphics` |
| `spice-gtk` | 0.43 | SPICE client library and GTK 3 widget — the VM console of virt-manager — with spicy and the USB redirection | `43_toolkits` |
| `spice-protocol` | 0.14.5 | SPICE protocol headers — the message definitions spice-gtk and QEMU's SPICE display share | `41_system` |
| `spice-vdagent` | 0.23.0 | SPICE guest agent — shares the clipboard with the host and follows the viewer's window size in a QEMU guest | `43_toolkits` |
| `usbredir` | 0.15.0 | USB-over-network redirection protocol libraries and usbredirect, for SPICE and QEMU | `41_system` |
| `virt-manager` | 5.1.0 | Creates, runs and connects to libvirt/QEMU virtual machines, with virt-install, virt-clone and virt-xml | `44_apps` |
| `virtiofsd` | 1.15.0 | The virtio-fs daemon — shares a host directory with a qemu guest | `41_system` |
| `virtualbox-guest-additions` | 7.2.22 | VirtualBox Guest Additions' programs — clock sync, guest information, shared folders, the shared clipboard and the screen following the window in a VirtualBox guest | `42_graphics` |
| `wlvncc` | 0.1.0.20260429 | Wayland-native VNC client drawing through EGL/GLES2, with H.264 decoding by FFmpeg | `42_graphics` |

### net-libs

Networking and protocol libraries. 40 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `asio` | 1.39.0 | Standalone, header-only C++ networking and asynchronous I/O library, without Boost | `41_system` |
| `avahi` | 0.9rc5 | mDNS/DNS-SD stack — what makes network printers discoverable | `41_system` |
| `c-ares` | 1.34.9 | C library for asynchronous DNS requests | `30_foundation` |
| `cppzmq` | 4.11.0 | Header-only C++ binding for ZeroMQ — Horizon EDA's pool updater and GNU Radio's gr-zeromq blocks | `41_system` |
| `curl` | 8.24.0 | Utility and a library used for transferring files | `30_foundation` |
| `glib-networking` | 2.90.1 | GIO modules for TLS and proxy resolution (the TLS backend every GIO and libsoup https connection needs) | `41_system` |
| `libev` | 4.33 | Event loop library over epoll, with timers, signals and child watchers | `41_system` |
| `libevent` | 2.1.13 | Asynchronous event notification software library | `41_system` |
| `libidn` | 1.44 | Implementation of the Stringprep, Punycode and IDNA specifications | `41_system` |
| `libidn2` | 2.3.8 | Free software implementation of IDNA2008, Punycode and TR46 | `30_foundation` |
| `libmaxminddb` | 1.14.1 | MaxMind DB (GeoIP2, GeoLite2) reader library and mmdblookup | `41_system` |
| `libmicrohttpd` | 1.0.11 | Embeddable HTTP server — what kiwix-serve listens with | `41_system` |
| `libmnl` | 1.0.5 | Minimal user-space library for Netlink | `41_system` |
| `libndp` | 1.9 | IPv6 Neighbor Discovery Protocol library (NetworkManager dep) | `41_system` |
| `libnice` | 0.1.24 | ICE — how two WebRTC peers find a path to each other through NAT | `42_graphics` |
| `libnl` | 3.12.0 | Netlink protocol library (kernel <-> userspace networking) | `41_system` |
| `libpcap` | 1.11.1 | A system-independent interface for user-level packet capture | `41_system` |
| `libproxy` | 0.5.12 | Proxy configuration library: which proxy a URL goes through, from the environment, the desktop's settings or a PAC script | `41_system` |
| `libpsl` | 0.23.3 | Library for accessing and resolving information from the Public Suffix List | `30_foundation` |
| `librist` | 0.2.20 | Reliable Internet Stream Transport — the RIST protocol library, with ristsender and ristreceiver | `41_system` |
| `libsmi` | 0.5.0 | SNMP MIB and SMI module library — smilint, smidump, smiquery and the IETF and IANA MIBs | `41_system` |
| `libsoup3` | 3.8.1 | GNOME HTTP client/server library, the 3.x API (GStreamer's souphttpsrc and adaptivedemux2, GeoClue) | `41_system` |
| `libsrt` | 1.5.7 | Secure Reliable Transport — low-latency encrypted live video over lossy networks, with srt-live-transmit | `41_system` |
| `libsrtp` | 2.8.2 | Secure RTP library — the encrypted media transport of WebRTC calls | `41_system` |
| `libssh` | 0.12.2 | SSH protocol library (client and server) | `41_system` |
| `libssh2` | 1.11.1 | Client-side C library implementing the SSH2 protocol | `30_foundation` |
| `libtirpc` | 1.3.8 | Libraries that support programs that use the Remote Procedure Call (RPC) API | `41_system` |
| `libuv` | 1.53.0 | Multi-platform support library with a focus on asynchronous I/O | `30_foundation` |
| `libwebsockets` | 5.1.0 | C library for WebSocket and HTTP/1 and HTTP/2 clients and servers | `41_system` |
| `miniupnpc` | 2.3.5 | A UPnP IGD client, for opening a port on the home router | `41_system` |
| `neon` | 0.37.1 | HTTP and WebDAV client library with TLS, used by NUT's netxml-ups driver and Audacious | `41_system` |
| `nghttp2` | 1.71.0 | Hypertext Transfer Protocol version 2 implementation | `30_foundation` |
| `nghttp3` | 1.19.0 | HTTP/3 and QPACK library | `30_foundation` |
| `ngtcp2` | 1.26.0 | QUIC protocol library, with its OpenSSL crypto helper | `30_foundation` |
| `nng` | 1.12.5 | Nanomsg-next-gen messaging library — brokerless pub/sub, request/reply and pipeline | `41_system` |
| `poco` | 1.15.4 | POCO C++ libraries — foundation, XML, JSON, Zip, networking and TLS classes | `41_system` |
| `rpcsvc-proto` | 1.4.4 | rpcsvc protocol .x files and headers | `41_system` |
| `uriparser` | 1.0.3 | Strict RFC 3986 URI parsing and normalising library, with the uriparse tool | `41_system` |
| `xmlrpc-c` | 1.64.04 | XML-RPC for C and C++ — client over libcurl, the Abyss server, and the xmlrpc command-line client | `41_system` |
| `zeromq` | 4.3.5 | Messaging sockets library — the transport Jupyter kernels talk over | `41_system` |

### network

Host network configuration and connection management: links, Wi-Fi, DHCP, DNS forwarding, time,
modems, firewall and VPN. 37 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `babeld` | 1.14 | Babel routing daemon — routes across a mesh of wired and wireless links | `41_system` |
| `batctl` | 2026.4 | Control tool for B.A.T.M.A.N. advanced — the kernel's layer-2 mesh | `41_system` |
| `can-utils` | 2025.01 | candump, cansend, cangen and the rest of the SocketCAN command set | `41_system` |
| `chrony` | 4.9 | NTP client and server (the clock TLS depends on) | `41_system` |
| `deskflow` | 1.27.0 | Deskflow: share one keyboard, mouse and clipboard between several computers on a network | `44_apps` |
| `dhcpcd` | 10.5.3 | An implementation of the DHCP client specified in RFC2131 | `41_system` |
| `dnscrypt-proxy` | 2.1.22 | Local DNS proxy that asks its servers over HTTPS or DNSCrypt | `41_system` |
| `dnsmasq` | 2.93 | DNS forwarder, DHCP server and TFTP server (NetworkManager hotspot mode) | `41_system` |
| `ethtool` | 7.2 | Network interface settings — link state, ring sizes, offloads | `41_system` |
| `hostapd` | 2.12.2 | Wireless access point daemon | `41_system` |
| `iproute2` | 7.4.0 | Programs for basic and advanced IPV4-based networking | `41_system` |
| `iptables` | 1.8.13 | iptables, ip6tables, ebtables and arptables over the nftables kernel API | `41_system` |
| `iw` | 6.17 | Wireless device configuration over nl80211, including monitor mode | `41_system` |
| `ldns` | 1.9.2 | DNS library, the drill query tool and the ldns DNSSEC tools | `41_system` |
| `libmbim` | 1.34.0 | MBIM mobile broadband modem protocol library, mbimcli and mbim-proxy | `41_system` |
| `libnftnl` | 1.3.2 | Userspace library for low-level interaction with nf_tables (nftables dep) | `41_system` |
| `libqmi` | 1.38.0 | QMI mobile broadband modem protocol library, qmicli, qmi-proxy and qmi-firmware-update | `41_system` |
| `libqrtr-glib` | 1.4.0 | Qualcomm IPC Router (QRTR) protocol library on GLib (used by libqmi and ModemManager) | `41_system` |
| `mobile-broadband-provider-info` | 20261111 | Carrier APN database for mobile broadband (NetworkManager's WWAN connection wizard) | `41_system` |
| `modemmanager` | 1.24.2 | Mobile broadband modem daemon (3G/4G/5G over QMI, MBIM, QRTR and AT), mmcli and libmm-glib | `41_system` |
| `networkmanager` | 1.58.1 | Network connection manager (Wi-Fi, Ethernet, mobile broadband, VPN; libnm for the panel's network surface) | `41_system` |
| `networkmanager-openconnect` | 1.2.10 | NetworkManager VPN plugin for OpenConnect: AnyConnect, GlobalProtect, Fortinet, Pulse, F5 and Array | `41_system` |
| `networkmanager-openvpn` | 1.12.5 | NetworkManager VPN plugin for OpenVPN | `41_system` |
| `networkmanager-vpnc` | 1.4.0 | NetworkManager VPN plugin for vpnc, Cisco IPsec (EasyVPN) concentrators | `41_system` |
| `nftables` | 1.1.7 | Netfilter packet filtering and classification framework, and the nft tool the firewall is written in | `41_system` |
| `openconnect` | 9.21 | Client for AnyConnect, GlobalProtect, Fortinet and Pulse VPNs | `41_system` |
| `openresolv` | 3.17.4 | resolvconf: one writer of /etc/resolv.conf for NetworkManager, dhcpcd and wg-quick | `41_system` |
| `openvpn` | 2.7.10 | SSL/TLS VPN daemon | `41_system` |
| `ppp` | 2.5.4 | Point-to-Point Protocol daemon (PPPoE and serial modems for NetworkManager) | `41_system` |
| `smb4k` | 4.0.9 | Finds and mounts Windows and Samba shares, with bookmarks, profiles and a panel widget | `44_apps` |
| `tor` | 0.4.9.18 | The Tor onion router: an anonymising SOCKS proxy, off until it is given a torrc | `41_system` |
| `usb-modeswitch-data` | 20261111 | The switching messages of each known USB modem, and the udev rule that starts usb_modeswitch | `41_system` |
| `usb_modeswitch` | 2.6.3 | Switches a USB modem that first appears as a storage device into a modem | `41_system` |
| `vpnc` | 0.5.3.git20261102 | Client for Cisco IPsec (EasyVPN) concentrators | `41_system` |
| `vpnc-script` | 20240208 | Routing and DNS script openconnect runs when a tunnel connects | `41_system` |
| `wireguard-tools` | 1.0.20260223 | WireGuard VPN userspace tools — wg and wg-quick | `41_system` |
| `wpa_supplicant` | 2.12.2 | IEEE 802.1X / WPA/WPA2/WPA3 supplicant (Wi-Fi authentication backend for NetworkManager) | `41_system` |

### net-diag

Network diagnostics, capture, measurement and low-level socket tools. 16 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bandwhich` | 0.23.1 | Shows bandwidth use by process and connection | `41_system` |
| `doggo` | 1.4.2 | Command-line DNS client | `41_system` |
| `iftop` | 1.0pre4 | Displays bandwidth usage on a network interface | `41_system` |
| `iperf3` | 3.22.1 | Network bandwidth measurement tool | `41_system` |
| `iputils` | 20250605 | ping, arping, tracepath and clockdiff — ping runs unprivileged through ICMP sockets | `41_system` |
| `mqttui` | 0.24.0 | Subscribe to an MQTT broker and watch the topic tree, in the terminal | `41_system` |
| `mtr` | 0.96 | Combined ping and traceroute | `41_system` |
| `net-snmp` | 5.9.5.2 | SNMP library, tools and agent — read network UPS cards, switches and printers (snmpget, snmpwalk, snmpd) | `41_system` |
| `netcat` | 1.239 | OpenBSD's netcat, reading and writing data over TCP and UDP connections | `41_system` |
| `sniffnet` | 1.6.0 | Watch network traffic by host, service, program and country, in a GPU-drawn window | `42_graphics` |
| `socat` | 1.8.1.3 | Multipurpose relay between two data channels: TCP, UDP, UNIX sockets, TLS, files and programs | `41_system` |
| `tcpdump` | 4.99.7 | Command-line packet analyser | `41_system` |
| `termshark` | 2.4.0 | Terminal UI for tshark | `44_apps` |
| `trippy` | 0.13.0 | Network diagnostic combining traceroute and ping, with per-hop loss and jitter | `41_system` |
| `whois` | 5.6.6 | WHOIS client for domains, IP blocks and AS numbers, and the mkpasswd password hasher | `41_system` |
| `wireshark` | 4.7.3 | Network protocol analyser — the Qt window, tshark and dumpcap | `43_toolkits` |

### servers

Daemons that serve other machines: remote shell, web, mail, XMPP, IRC, CalDAV/CardDAV, SMB and DLNA.
10 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `caddy` | 2.11.9 | Web server with built-in TLS certificate management | `41_system` |
| `maddy` | 0.9.8 | A mail server in one program — SMTP, submission and IMAP for a LAN | `41_system` |
| `minidlna` | 1.3.3 | ReadyMedia — a DLNA media server for the televisions and players on a LAN | `42_graphics` |
| `mosh` | 1.4.0 | Mobile shell, a replacement for SSH over unreliable networks | `41_system` |
| `mosquitto` | 2.1.4 | MQTT broker and the mosquitto_pub and mosquitto_sub clients | `41_system` |
| `ngircd` | 29 | An IRC server small enough for one room — chat on a LAN with no internet | `41_system` |
| `openssh` | 10.6p2 | OpenSSH client and server | `41_system` |
| `prosody` | 13.0.8 | XMPP chat server, written in Lua | `41_system` |
| `radicale` | 3.9.2 | A CalDAV and CardDAV server — shared calendars and contacts on a LAN with no internet | `41_system` |
| `samba` | 4.25.3 | SMB/CIFS file and print server and client tools | `41_system` |

### transfer

File transfer, synchronisation, backup and BitTorrent. 21 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aria2` | 1.37.0 | Download utility for HTTP(S), FTP, SFTP, BitTorrent and Metalink, with a JSON-RPC interface | `41_system` |
| `croc` | 11.6.7 | One-off file transfer by code phrase, kept on this network | `41_system` |
| `deja-dup` | 50.2 | Scheduled, encrypted backups to a disk or folder over restic | `44_apps` |
| `deluge` | 2.2.0 | BitTorrent client with a daemon, a GTK 3 interface, a web UI and a console UI | `44_apps` |
| `filezilla` | 3.71.0 | FTP, FTPS and SFTP client (wxWidgets, GTK 3) with a two-pane site manager | `44_apps` |
| `fzssh` | 1.4.0 | FileZilla's SSH and SFTP client library | `41_system` |
| `kbackup` | 26.12.0 | Backup program — profiles of folders archived to a local or remote tar, full or incremental | `44_apps` |
| `kget` | 26.12.0 | Download manager — queued, resumable, segmented HTTP and FTP downloads, Metalink and BitTorrent | `44_apps` |
| `ktorrent` | 26.12.0 | BitTorrent client — downloads with search, RSS feeds, IP filtering, bandwidth scheduling, UPnP and a media player | `44_apps` |
| `kup` | 6.8.4 | Backup scheduler for Plasma — rsync, bup and encrypted restic plans run by hand, on a timer or after active use | `50_desktop` |
| `libfilezilla` | 0.57.0 | FileZilla's C++ platform library: events, sockets, TLS over GnuTLS, hashing and time | `41_system` |
| `libktorrent` | 26.12.0 | BitTorrent protocol library behind KTorrent: DHT, uTP, encryption, magnet links and UPnP | `43_toolkits` |
| `libtorrent-rasterbar` | 2.0.16 | Arvid Norberg's BitTorrent library, with its Python binding — the engine of qBittorrent and Deluge | `41_system` |
| `nextcloud-desktop` | 35.0.5 | Nextcloud sync client — keeps folders in step with a Nextcloud server, with Dolphin overlay icons | `44_apps` |
| `qbittorrent` | 5.3.1 | BitTorrent client (Qt 6) with a web UI, plus qbittorrent-nox for a machine with no display | `44_apps` |
| `rclone` | 1.76.0 | Syncs files between local disks and remote storage, and verifies copies with rclone check | `41_system` |
| `restic` | 0.20.0 | Deduplicating backup program, a single static binary | `41_system` |
| `rsync` | 3.5.2 | Utilities for synchronizing large file archives over a network | `41_system` |
| `syncthing` | 2.1.7 | Continuous peer-to-peer file synchronisation | `41_system` |
| `syncthingtray` | 2.1.10 | Status, folders, devices and control of a local Syncthing from the panel tray (Qt 6) | `44_apps` |
| `transmission` | 4.1.5 | BitTorrent daemon with a web UI, command-line tools and a Qt 6 client | `44_apps` |

### mail

Email clients, fetch and send tools, mail libraries, and feed readers. 32 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aerc` | 0.22.0 | A terminal mail client that speaks IMAP, Maildir and notmuch | `44_apps` |
| `akonadi-mime` | 26.12.0 | KDE PIM library that stores mail in Akonadi: message models, the mail serializer and the standard mail actions | `43_toolkits` |
| `akregator` | 26.12.0 | KDE feed reader — RSS and Atom feeds with a built-in article viewer | `44_apps` |
| `alligator` | 26.12.0 | KDE feed reader — RSS and Atom subscriptions in a Kirigami window for desktop and phone | `44_apps` |
| `gmime` | 3.2.15 | MIME parsing and generation — notmuch reads every message through it | `43_toolkits` |
| `grantlee-editor` | 26.12.0 | Theme editors for KMail message headers and KAddressBook contact views and printouts | `44_apps` |
| `isync` | 1.5.1 | mbsync — synchronises IMAP mailboxes with a local Maildir, XOAUTH2 included | `41_system` |
| `kidentitymanagement` | 26.12.0 | KDE PIM identity library: sender name, address, signature and crypto keys, with widget and QML front ends | `43_toolkits` |
| `kimap` | 26.12.0 | KDE PIM IMAP client library used by the Akonadi IMAP resource and KMail | `43_toolkits` |
| `kmail` | 26.12.0 | KDE email client — IMAP, POP3 and local mail on Akonadi, with OpenPGP and S/MIME | `44_apps` |
| `kmail-account-wizard` | 26.12.0 | Account setup wizard for KMail — looks up the IMAP and SMTP settings for an address | `43_toolkits` |
| `kmailtransport` | 26.12.0 | KDE PIM library that configures mail transports and sends mail over SMTP | `43_toolkits` |
| `kmbox` | 26.12.0 | KDE PIM library for reading and writing mbox mail folders | `43_toolkits` |
| `kpimtextedit` | 26.12.0 | KDE PIM library of rich-text editor widgets for the mail composer | `43_toolkits` |
| `ksmtp` | 26.12.0 | KDE PIM SMTP client library with SASL authentication, for KMail and Akonadi | `43_toolkits` |
| `ktnef` | 26.12.0 | KDE PIM library that reads and writes Outlook TNEF (winmail.dat) attachments | `43_toolkits` |
| `libetpan` | 2.0.1 | Mail protocol library — IMAP, SMTP, POP3, NNTP, MIME and mailbox formats | `41_system` |
| `libgravatar` | 26.12.0 | KDE PIM library that looks up Gravatar and Libravatar pictures for mail addresses | `43_toolkits` |
| `libksieve` | 26.12.0 | KDE PIM Sieve libraries: ManageSieve client, script parser and the sieve script editor | `43_toolkits` |
| `libpst` | 0.6.76 | Outlook PST and OST reader — readpst, lspst and the libpst library | `41_system` |
| `mailcommon` | 26.12.0 | KDE PIM mail library: folder tree, mail filters and filter manager, and shared Akonadi mail utilities | `43_toolkits` |
| `mailimporter` | 26.12.0 | KDE PIM library that imports mail from Thunderbird, Evolution, Claws, mbox and others into Akonadi | `43_toolkits` |
| `mbox-importer` | 26.12.0 | Imports an mbox mail file into an Akonadi mail folder | `44_apps` |
| `messagelib` | 26.12.0 | KDE PIM message libraries: viewer, composer, message list, templates and the MIME tree parser | `43_toolkits` |
| `mimetreeparser` | 26.12.0 | KDE PIM library that parses and renders signed and encrypted MIME messages | `43_toolkits` |
| `msmtp` | 1.8.34 | SMTP client — sends a message from standard input to an SMTP server | `41_system` |
| `newsboat` | 2.45.1 | RSS and Atom feed reader for the terminal | `41_system` |
| `notmuch` | 0.40 | Mail indexer with tag-based search | `43_toolkits` |
| `pim-sieve-editor` | 26.12.0 | Editor for Sieve mail-filter scripts on ManageSieve servers | `44_apps` |
| `pizauth` | 1.1.1 | Obtains and refreshes OAuth2 tokens for mail clients | `41_system` |
| `sfeed` | 2.4 | RSS and Atom feeds as a tab-separated file, and the programs that read it | `44_apps` |
| `thunderbird` | 153.9.0 | Mail, calendar, contacts and feeds, offline-first, on GTK 3 for Wayland and X11 | `44_apps` |

### chat

Instant messaging, IRC, XMPP, Matrix, fediverse and voice clients, with their protocol and E2E
libraries. 15 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `baresip` | 4.13.0 | SIP softphone for voice calls | `44_apps` |
| `dino` | 0.5.1 | XMPP chat (GTK 4, libadwaita) with OMEMO and OpenPGP encryption, file transfer, and voice and video calls | `44_apps` |
| `fractal` | 14.4 | Matrix chat client with end-to-end encryption (GTK 4, libadwaita) | `44_apps` |
| `iamb` | 0.13.1 | Terminal Matrix client with vim key bindings | `41_system` |
| `ii` | 2.0 | An IRC client that is a directory of FIFOs and text files | `41_system` |
| `konversation` | 26.12.0 | IRC client (Qt 6, KDE Frameworks) with TLS, DCC transfers and Blowfish-encrypted channels | `44_apps` |
| `libomemo-c` | 0.5.1 | The Signal double ratchet with OMEMO's wire format — end-to-end encryption for XMPP clients | `41_system` |
| `libre` | 4.13.0 | The SIP, RTP and STUN protocol stack baresip is built on | `41_system` |
| `libstrophe` | 0.14.0 | The XMPP client library profanity speaks the protocol with | `41_system` |
| `mumble` | 1.5.939 | Low-latency voice chat — the Mumble client and mumble-server, for group voice on a LAN | `44_apps` |
| `profanity` | 0.20.0 | Console XMPP client | `44_apps` |
| `quassel` | 0.14.0 | IRC client (Qt 5) — the monolithic client, the core that stays connected, and the client for it | `44_apps` |
| `tokodon` | 26.12.0 | Mastodon and fediverse client — timelines, posting with media and polls, notifications and push | `44_apps` |
| `toot` | 0.52.1 | The Fediverse from a terminal, as a TUI and as a command | `41_system` |
| `weechat` | 4.10.5 | Extensible IRC client for the terminal, with a relay and scripting | `41_system` |

### browsers

Web, Gemini and text-mode browsers. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `angelfish` | 26.12.0 | KDE web browser for phone and desktop — QtWebEngine tabs, a built-in ad blocker and web-app launchers | `44_apps` |
| `chromium` | 159.0.8154.58 | Chromium web browser, on GTK 3 with Wayland and X11 | `44_apps` |
| `falkon` | 26.12.0 | Qt WebEngine web browser from KDE, with KWallet and KIO integration | `44_apps` |
| `firefox-esr` | 153.9.0 | Firefox Extended Support Release web browser, on GTK 3 with Wayland and X11 | `44_apps` |
| `inlyne` | 0.5.3 | GPU-drawn Markdown and HTML viewer with live reload and no browser engine | `44_apps` |
| `konqueror` | 26.12.0 | Web browser and file manager — QtWebEngine pages and KIO folders in one window, with tabs, split views and a sidebar | `44_apps` |
| `lagrange` | 2.0.5 | Gemini, Gopher, Spartan and Finger browser, with a terminal build (clagrange) beside the SDL one | `44_apps` |
| `librewolf` | 162.0.1 | LibreWolf, the privacy-hardened Firefox fork, on GTK 3 with Wayland and X11 | `44_apps` |
| `lynx` | 2.9.3 | Text-based web browser | `41_system` |
| `netsurf` | 3.11 | Web browser with its own layout engine, on GTK 3 | `44_apps` |
| `qutebrowser` | 3.7.0 | Keyboard-driven web browser with vim-like bindings, on Qt WebEngine | `44_apps` |
| `w3m` | 0.5.6 | Text-mode web browser and pager that renders tables | `42_graphics` |

### web-engines

Browser engines and the libraries that make them up. 14 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `libcss` | 0.9.2 | NetSurf CSS parser and selection engine | `41_system` |
| `libdom` | 0.4.2 | NetSurf W3C DOM implementation, with HTML (hubbub) and XML (expat) parser bindings | `41_system` |
| `libhubbub` | 0.3.8 | NetSurf HTML5 parser, conforming to the WHATWG tokenisation and tree-building rules | `41_system` |
| `libnsbmp` | 0.1.7 | NetSurf BMP and ICO decoding library (imv decodes BMP with it) | `41_system` |
| `libnsgif` | 1.0.0 | NetSurf GIF decoding library (imv, NetSurf and GEGL decode GIF with it) | `41_system` |
| `libnslog` | 0.1.3 | NetSurf logging library — categorised logging with a filter language | `41_system` |
| `libnspsl` | 0.1.7 | NetSurf Public Suffix List library — a compiled-in copy of the list for cookie and domain checks | `41_system` |
| `libnsutils` | 0.1.1 | NetSurf utility library — base64, time and unistd helpers shared by the browser and its libraries | `41_system` |
| `libparserutils` | 0.2.5 | NetSurf parser building blocks — input streams, character-set conversion and buffers | `41_system` |
| `libsvgtiny` | 0.1.8 | NetSurf SVG Tiny renderer — parses SVG into a list of path and text shapes | `41_system` |
| `libwapcaplet` | 0.4.3 | NetSurf string internment library — interned, reference-counted strings | `41_system` |
| `nsgenbind` | 0.9 | NetSurf's JavaScript binding generator — turns WebIDL and binding files into Duktape glue C | `41_system` |
| `webkitgtk` | 2.54.3 | WebKitGTK web engine for GTK 3: the webkit2gtk-4.1 and javascriptcoregtk-4.1 APIs over libsoup 3 | `43_toolkits` |
| `webkitgtk6` | 2.54.3 | WebKitGTK web engine for GTK 4: the webkitgtk-6.0 and javascriptcoregtk-6.0 APIs | `43_toolkits` |

### x11

X11 protocol, client libraries and data, plus Xwayland, the one X server. 45 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `libICE` | 1.1.2 | X11 Inter-Client Exchange library | `41_system` |
| `libSM` | 1.2.6 | X11 Session Management library | `41_system` |
| `libX11` | 1.8.14 | Core X11 client-side library | `42_graphics` |
| `libXScrnSaver` | 1.2.5 | X11 MIT-SCREEN-SAVER extension client library | `42_graphics` |
| `libXau` | 1.0.12 | X11 authorisation protocol library | `41_system` |
| `libXcomposite` | 0.4.7 | X11 Composite extension client library | `42_graphics` |
| `libXcursor` | 1.2.3 | X11 cursor management library | `42_graphics` |
| `libXdamage` | 1.1.7 | X11 DAMAGE extension client library | `42_graphics` |
| `libXdmcp` | 1.1.5 | X Display Manager Control Protocol library | `41_system` |
| `libXext` | 1.3.7 | X11 miscellaneous extensions library (SHAPE, MIT-SHM, XSync and others) | `42_graphics` |
| `libXfixes` | 6.0.2 | X11 XFIXES extension client library | `42_graphics` |
| `libXfont2` | 2.0.10 | X font rasterisation library | `41_system` |
| `libXft` | 2.3.9 | X11 FreeType font rendering library over RENDER | `42_graphics` |
| `libXi` | 1.8.4 | X11 Input extension (XInput2) client library | `42_graphics` |
| `libXinerama` | 1.1.6 | X11 Xinerama extension client library | `42_graphics` |
| `libXmu` | 1.3.1 | X11 miscellaneous utility library (libXmu and libXmuu) | `42_graphics` |
| `libXpm` | 3.5.20 | X11 pixmap (XPM) image library | `42_graphics` |
| `libXpresent` | 1.0.2 | X11 Present extension client library | `42_graphics` |
| `libXrandr` | 1.5.5 | X11 RandR extension client library | `42_graphics` |
| `libXrender` | 0.9.13 | X11 RENDER extension client library | `42_graphics` |
| `libXres` | 1.2.3 | X11 X-Resource extension client library — per-client resource and pid queries | `42_graphics` |
| `libXt` | 1.3.1 | X11 Toolkit Intrinsics library | `42_graphics` |
| `libXtst` | 1.2.6 | X11 XTEST and RECORD extension client library | `42_graphics` |
| `libXv` | 1.0.13 | X11 Xvideo extension client library | `42_graphics` |
| `libXxf86vm` | 1.1.7 | X11 XFree86-VidModeExtension client library | `42_graphics` |
| `libfontenc` | 1.1.10 | Font encoding library | `41_system` |
| `libxcb` | 1.17.0 | X protocol C-language binding | `41_system` |
| `libxcvt` | 0.1.3 | Library providing a standalone version of the X server implementation of the VESA CVT standard timing modelines generator | `41_system` |
| `libxkbfile` | 1.2.0 | XKB file handling library | `42_graphics` |
| `libxshmfence` | 1.3.3 | Shared memory fences library | `41_system` |
| `xauth` | 1.1.5 | X authority file utility — the cookie handling ssh X11 forwarding runs | `42_graphics` |
| `xbitmaps` | 1.1.4 | X.Org bitmap files — the X11/bitmaps headers Motif compiles in | `41_system` |
| `xcb-proto` | 1.17.0 | X protocol XML descriptions (build-time) | `41_system` |
| `xcb-util` | 0.4.1 | XCB utility convenience functions | `41_system` |
| `xcb-util-cursor` | 0.1.6 | XCB cursor library (libxcb-cursor) | `41_system` |
| `xcb-util-image` | 0.4.1 | XCB port of Xlib XImage | `41_system` |
| `xcb-util-keysyms` | 0.4.1 | XCB keysym and keycode conversion library (libxcb-keysyms) | `41_system` |
| `xcb-util-renderutil` | 0.3.10 | XCB convenience functions for the Render extension | `41_system` |
| `xcb-util-wm` | 0.4.2 | ICCCM and EWMH helpers for XCB — KWin's Xwayland window manager needs both | `41_system` |
| `xhost` | 1.0.10 | X server access control tool — admits a local account such as root to Xwayland | `42_graphics` |
| `xkbcomp` | 1.5.0 | XKB keymap compiler, invoked by Xwayland at runtime | `42_graphics` |
| `xorgproto` | 2026.1 | X.Org protocol headers | `41_system` |
| `xsettingsd` | 1.0.4 | XSETTINGS daemon — serves the GTK theme, fonts and cursor to X11 programs under Xwayland | `42_graphics` |
| `xtrans` | 1.6.0 | X transport library (headers only, build-time) | `41_system` |
| `xwayland` | 24.1.15 | Rootless X server that runs X11 clients on a Wayland compositor | `42_graphics` |

### wl

Wayland libraries and protocols, and Wayland-only desktop utilities. 10 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `libdecor` | 0.2.5 | Client-side window decorations for Wayland clients | `42_graphics` |
| `libdisplay-info` | 0.4.0 | EDID and DisplayID parser used by Wayland compositors | `41_system` |
| `wayland` | 1.26.0 | Core Wayland protocol library (libwayland-server / libwayland-client) | `42_graphics` |
| `wayland-protocols` | 1.50 | Wayland protocol XML definitions (xdg-shell, layer-shell, etc.) | `42_graphics` |
| `wayland-utils` | 1.3.0 | Lists the globals, outputs, seats and formats a compositor offers (wayland-info) | `42_graphics` |
| `waylandpp` | 1.0.1 | Wayland C++ bindings and the wayland-scanner++ protocol generator | `42_graphics` |
| `waypipe` | 0.11.3 | Network proxy for Wayland clients — run a program on another machine and show it here, over SSH | `42_graphics` |
| `weston` | 16.0.2 | Reference Wayland compositor, built for headless and nested sessions | `42_graphics` |
| `wev` | 1.1.0 | Wayland event viewer — print every input event a window receives | `42_graphics` |
| `wl-clipboard` | 2.3.0 | Wayland clipboard utilities (wl-copy, wl-paste) | `42_graphics` |

### gpu

The GPU stack: Mesa, DRM, GL and Vulkan loaders and headers, shader compilers, VA-API, OpenCL. 31
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `clinfo` | 3.1.26.09.26 | Prints every property of every OpenCL platform and device | `41_system` |
| `freeglut` | 3.8.0 | The OpenGL Utility Toolkit (libglut), X11 and GLX, for GLUT programs run under Xwayland | `42_graphics` |
| `glew` | 2.3.1 | The OpenGL Extension Wrangler — libGLEW, GLX mode, with glewinfo and visualinfo | `42_graphics` |
| `glfw` | 3.5.1 | A window, a GL or Vulkan context and input — Wayland first, X11 under Xwayland as the fallback | `42_graphics` |
| `glmark2` | 2023.01 | Benchmark, in wayland, drm and gbm flavours of GL and GLESv2, all on EGL | `42_graphics` |
| `glslang` | 16.6.0 | OpenGL and OpenGL ES shader front end and validator | `41_system` |
| `glu` | 9.0.3 | The OpenGL Utility library — GL/glu.h and libGLU | `42_graphics` |
| `intel-gmmlib` | 22.10.2 | Intel Graphics Memory Management Library for the media driver | `41_system` |
| `intel-media-driver` | 26.4.3 | Intel iHD VA-API driver for Broadwell and newer graphics | `42_graphics` |
| `libdrm` | 2.4.134 | Provides a user space library for accessing the DRM, direct rendering manager, on operating systems that support the ioctl interface | `42_graphics` |
| `libepoxy` | 1.5.10 | Library for handling OpenGL function pointer management | `42_graphics` |
| `libglvnd` | 1.7.0 | GL Vendor-Neutral Dispatch: libGL, libGLX, libOpenGL, libEGL and libGLES | `42_graphics` |
| `libplacebo` | 7.387.0 | The GPU video rendering pipeline mpv is built on — colour, scaling, tone mapping | `42_graphics` |
| `libva` | 2.24.1 | VA-API — hardware video decode and encode | `42_graphics` |
| `libva-intel-driver` | 2.4.1 | Intel i965 VA-API driver for GMA 4500 through Coffee Lake — the one Sandy Bridge, Ivy Bridge and Haswell decode with | `42_graphics` |
| `libva-utils` | 2.24.0 | VA-API utilities — vainfo and the conformance test programs | `42_graphics` |
| `libvpl` | 2.17.0 | Intel Video Processing Library dispatcher — the libvpl API that loads a oneVPL GPU runtime | `41_system` |
| `mesa` | 26.3.1 | OpenGL compatible 3D graphics library: EGL and Vulkan for Wayland, GLX for X11 clients under Xwayland | `42_graphics` |
| `mesa-demos` | 9.0.0 | Mesa EGL, GLES2 and Vulkan demos for Wayland — es2gears_wayland, eglinfo, vkgears | `42_graphics` |
| `mesa-opencl` | 26.3.1 | Mesa's OpenCL implementation, rusticl: the OpenCL ICD for the GPUs Mesa drives and for llvmpipe on the processor | `42_graphics` |
| `ocl-icd` | 2.3.5 | OpenCL ICD loader — libOpenCL.so dispatching to the drivers listed in /etc/OpenCL/vendors | `41_system` |
| `opencl-clhpp` | 2026.05.29 | Khronos OpenCL C++ bindings, the opencl.hpp header | `41_system` |
| `opencl-headers` | 2026.05.29 | Khronos OpenCL C API headers | `41_system` |
| `shaderc` | 2026.4 | glslc and libshaderc — GLSL and HLSL to SPIR-V, on the system glslang and SPIRV-Tools | `41_system` |
| `spirv-headers` | 1.202609.0 | SPIR-V headers and the machine-readable grammar the shader tools are built from | `41_system` |
| `spirv-tools` | 2026.4 | API and commands for processing SPIR-V modules | `41_system` |
| `virglrenderer` | 1.3.0 | virglrenderer — renders a virtual machine's OpenGL and Vulkan on the host GPU, for QEMU's virtio-gpu | `42_graphics` |
| `vpl-gpu-rt` | 26.4.3 | Intel oneVPL GPU runtime — Quick Sync decode, encode and video processing on Tiger Lake and newer | `42_graphics` |
| `vulkan-headers` | 1.4.369 | Vulkan API headers, with the registry XML and its generator scripts | `41_system` |
| `vulkan-loader` | 1.4.369 | Khronos Vulkan ICD loader (libvulkan.so.1) — dispatches to Mesa venus/lavapipe ICDs | `42_graphics` |
| `vulkan-tools` | 1.4.369 | Khronos Vulkan tools — vkcube, vkcubepp and vulkaninfo, Wayland and KMS display WSI | `42_graphics` |

### graphics-libs

2D rendering, vector and SVG, text layout, colour management and graph drawing libraries. 27 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `babl` | 0.1.128 | Dynamic any-to-any pixel format conversion library, used by GEGL and GIMP | `41_system` |
| `blend2d` | 0.21.2 | 2D vector graphics engine with a JIT-compiled pipeline | `41_system` |
| `cairo` | 1.18.6 | 2D graphics library, with its Xlib and XCB surfaces | `42_graphics` |
| `cairomm` | 1.18.1 | C++ bindings for cairo, the 1.16 API (cairomm-1.16) that gtkmm 4 builds on | `42_graphics` |
| `cairomm1.14` | 1.14.6 | C++ bindings for cairo, the 1.0 API (cairomm-1.0) that gtkmm 3 builds on | `42_graphics` |
| `gdk-pixbuf` | 2.44.8 | Image-loading library used by GTK and many notification daemons | `41_system` |
| `gegl` | 0.4.72 | Graph-based image processing framework, the engine under GIMP | `43_toolkits` |
| `goocanvas` | 3.0.0 | Cairo canvas widget for GTK 3, with introspection data | `44_apps` |
| `graphene` | 1.10.8 | Thin layer of vector and matrix types for 2D and 3D graphics, used by GTK 4 | `41_system` |
| `graphite2` | 1.3.15 | Graphite smart-font engine — the shaper harfbuzz calls for SIL's Graphite fonts, with gr2fonttest | `41_system` |
| `graphviz` | 16.1.2 | Graph layout and rendering — dot, neato, sfdp and the cgraph/gvc libraries | `43_toolkits` |
| `gts` | 0.7.6.121130 | GNU Triangulated Surface library — 3D surface meshes, Delaunay triangulation, simplification and boolean operations | `41_system` |
| `harfbuzz` | 15.2.0 | OpenType text shaping engine | `42_graphics` |
| `kseexpr` | 6.0.0.0 | Krita fork of the SeExpr expression language, the Qt 6 build | `43_toolkits` |
| `lasem` | 0.5.1 | MathML and SVG rendering library on cairo and pango, with itex-to-MathML conversion | `42_graphics` |
| `lcms2` | 2.20 | Little CMS colour management engine — applies ICC profiles | `41_system` |
| `lib2geom` | 1.4 | 2D geometry library for C++, the path and curve engine of Inkscape | `42_graphics` |
| `libraqm` | 0.11.0 | Complex text layout — bidi, shaping and script itemisation over harfbuzz | `42_graphics` |
| `librsvg` | 2.63.4 | SVG rendering library (Rust-based; used by imv for SVG support) | `42_graphics` |
| `pango` | 1.58.2 | Text layout and rendering library, with pangoxft | `42_graphics` |
| `pangomm` | 2.58.0 | C++ bindings for Pango, the 2.48 API (pangomm-2.48) that gtkmm 4 builds on | `42_graphics` |
| `pangomm2.46` | 2.46.5 | C++ bindings for Pango, the 1.4 API (pangomm-1.4) that gtkmm 3 builds on | `42_graphics` |
| `pixman` | 0.46.4 | Library that provides low-level pixel manipulation features such as image compositing and trapezoid rasterization | `41_system` |
| `plutosvg` | 0.0.8 | Tiny SVG rendering library in C, with the FreeType hooks that draw OT-SVG colour glyphs | `41_system` |
| `plutovg` | 1.3.3 | Tiny 2D vector graphics library in C | `41_system` |
| `potrace` | 1.16 | Bitmap to vector tracer | `41_system` |
| `resvg` | 0.50.0 | SVG rendering library and SVG-to-PNG converter | `41_system` |

### image-libs

Raster image formats, codecs, metadata, processing, barcodes, and terminal image output. 52 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aalib` | 1.4rc5 | ASCII art graphics library — renders true-color images to text | `41_system` |
| `chafa` | 1.18.3 | Images as terminal graphics: sixel, kitty, iTerm2 or Unicode | `42_graphics` |
| `exempi` | 2.6.6 | XMP metadata library and the exempi tool, from Adobe's XMP SDK | `41_system` |
| `exiftool` | 13.67 | Reads and writes metadata in image, audio and video files | `41_system` |
| `exiv2` | 0.28.9 | Read and write image metadata — EXIF, IPTC and XMP | `41_system` |
| `farbfeld` | 4 | Lossless image format designed for piping, and its converters | `41_system` |
| `gexiv2` | 0.14.7 | GObject wrapper around exiv2 image metadata, the 0.14 API GIMP links | `42_graphics` |
| `giflib` | 6.1.3 | Libraries for reading and writing GIFs as well as programs for converting and working with GIF files | `41_system` |
| `glycin` | 2.2.6 | Image loading library that decodes each picture in a sandboxed process | `43_toolkits` |
| `gmic` | 4.1.1 | G'MIC image processing — the gmic command with over a thousand filters, and its library | `42_graphics` |
| `graphicsmagick` | 1.3.49 | Image processing and Magick++, behind Octave's imread and imwrite | `41_system` |
| `imagemagick` | 7.1.2.36 | Converts, edits and composes raster images (provides `convert`) | `43_toolkits` |
| `imath` | 3.2.3 | C++ and python library of 2D and 3D vector, matrix, and math operations for computer graphics | `41_system` |
| `jasper` | 4.2.9 | JasPer JPEG-2000 codec library, with the jasper, imginfo and imgcmp tools | `41_system` |
| `jbigkit` | 2.2 | JBIG1 (ITU-T T.82 and T.85) bi-level image compression library and tools | `41_system` |
| `lensfun` | 0.3.4 | Lens correction library and its camera and lens database | `41_system` |
| `leptonica` | 1.87.0 | The image processing tesseract does its page analysis with | `41_system` |
| `libavif` | 1.4.2 | AVIF reader and writer — the AV1 still-image format, with avifenc and avifdec | `41_system` |
| `libdmtx` | 0.7.8 | Data Matrix two-dimensional barcode reading and writing library | `41_system` |
| `libexif` | 0.6.26 | Library for parsing, editing, and saving EXIF data | `41_system` |
| `libgd` | 2.3.3 | GD graphics library — draws lines, shapes, text and images into PNG, JPEG, GIF, WebP, TIFF, HEIF, AVIF and BMP | `42_graphics` |
| `libheif` | 1.23.7 | HEIF and AVIF image reader and writer | `41_system` |
| `libimagequant` | 4.4.1 | Palette quantisation that turns a 32-bit image into a small 8-bit PNG or GIF | `41_system` |
| `libiptcdata` | 1.0.5 | IPTC photo metadata library and the iptc tool | `41_system` |
| `libjpeg-turbo` | 3.2.1 | A fork of the original IJG libjpeg which uses SIMD to accelerate baseline JPEG compression and decompression | `41_system` |
| `libjxl` | 0.13.0 | JPEG XL reference implementation — libjxl, cjxl, djxl and the gdk-pixbuf loader | `41_system` |
| `libkdcraw` | 26.12.0 | Qt 6 wrapper around LibRaw for decoding camera raw files | `43_toolkits` |
| `libkexiv2` | 26.12.0 | Qt 6 wrapper around exiv2 for reading and writing picture metadata | `43_toolkits` |
| `libmypaint` | 1.6.1 | MyPaint brush engine library, used by GIMP and Krita | `41_system` |
| `libpano13` | 2.9.23 | Panorama Tools library: lens correction, remapping and control-point optimisation | `41_system` |
| `libpng` | 1.6.59 | A collection of routines used to create PNG format graphics files | `41_system` |
| `libraw` | 0.22.3 | Camera raw file decoding library | `41_system` |
| `libsixel` | 1.10.5 | Sixel encoder and decoder library, for pictures in a terminal | `42_graphics` |
| `libspng` | 0.7.4 | Simple, fast PNG decoding and encoding library | `41_system` |
| `libtiff` | 4.7.2 | TIFF libraries and associated utilities | `41_system` |
| `libvips` | 8.19.0 | Streaming image-processing library with low memory use | `43_toolkits` |
| `libwebp` | 1.6.0 | Library and support programs to encode and decode images in WebP format | `41_system` |
| `libyuv` | 0.0.1971 | YUV conversion, scaling and rotation — libavif converts colour through it | `41_system` |
| `mypaint-brushes` | 2.0.2 | MyPaint brush collection, version 2 data set | `41_system` |
| `netpbm` | 11.16.1 | Several hundred converters and filters for the PBM, PGM, PPM and PAM image formats, and libnetpbm | `41_system` |
| `opencolorio` | 2.6.0 | OpenColorIO colour management for visual effects and animation | `42_graphics` |
| `openexr` | 3.5.5 | High dynamic range image format library | `41_system` |
| `openimageio` | 3.2.3.0 | Image reading, writing and processing for film pipelines — Blender's image I/O, with oiiotool | `42_graphics` |
| `openjpeg` | 2.5.4 | JPEG 2000 codec — what scanners, archives and PDFs put images in | `41_system` |
| `qrca` | 26.12.0 | QR and barcode scanner — read codes through the camera, join Wi-Fi networks or import contacts from them, and make codes | `44_apps` |
| `qrencode` | 4.1.1 | Write a QR code, including as terminal characters | `41_system` |
| `vigra` | 1.12.4 | Image processing and analysis library of C++ templates | `41_system` |
| `webp-pixbuf-loader` | 0.2.7 | WebP loader for gdk-pixbuf, so GTK programs open and thumbnail WebP images | `41_system` |
| `zbar` | 0.23.95 | Read a QR or barcode from an image or a camera | `43_toolkits` |
| `zimg` | 3.0.6 | Image scaling, colour space and depth conversion library | `41_system` |
| `zint` | 2.16.0 | Barcode encoder for over 50 symbologies, with a CLI and the Zint Barcode Studio GUI | `44_apps` |
| `zxing-cpp` | 2.3.0 | Barcode and QR code reading and writing — what `mutool barcode` is built on | `41_system` |

### graphics

Graphics applications: painting, vector, photo development and management, image viewers, screenshot
and image optimisers. 33 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aa3d` | 1.0 | ASCII art stereogram generator — renders a depth map as a magic eye | `41_system` |
| `aview` | 1.3.0rc1 | ASCII art image browser and FLI/FLC player for the terminal | `44_apps` |
| `converseen` | 0.15.2.9 | Batch image converter and resizer over ImageMagick, for Qt 6 | `44_apps` |
| `darktable` | 5.6.2 | RAW photo developer and virtual lighttable | `44_apps` |
| `digikam` | 9.2.0 | digiKam and showFoto: photo library, tagging, face recognition, RAW import and editing, for Qt 6 | `44_apps` |
| `enblend-enfuse` | 4.2 | Seamless panorama blending (enblend) and exposure or focus fusion (enfuse) | `41_system` |
| `flameshot` | 15.0.0 | Screenshot tool with an annotation editor, capturing through the Screenshot portal | `44_apps` |
| `gimp` | 3.2.8 | GNU Image Manipulation Program — raster image editor and photo retoucher | `43_toolkits` |
| `gimp-help` | 3.2.0 | The GIMP user manual in English, as local HTML that F1 opens with no network | `41_system` |
| `glaxnimate` | 0.6.0 | Glaxnimate: vector animation and motion design, Lottie, SVG and video export, for Qt 6 | `44_apps` |
| `gmic-qt` | 4.1.1 | Hundreds of G'MIC filters with a live preview, as a program and as a GIMP plug-in | `44_apps` |
| `grafx2` | 2.9 | Pixel-art paint program in the Deluxe Paint tradition, on SDL2 with no toolkit | `44_apps` |
| `gthumb` | 4.0 | gThumb: browse, view, tag and edit photos and videos, for GTK 4 and libadwaita | `44_apps` |
| `gwenview` | 26.12.0 | Image viewer and browser — RAW, annotation, slideshow and a camera importer | `44_apps` |
| `hugin` | 2026.0.0 | Panorama stitcher: aligns, corrects and blends overlapping photographs | `44_apps` |
| `imv` | 5.0.1 | Image viewer for Wayland (Wayland-only build, meson) | `44_apps` |
| `inkscape` | 1.4.4 | Vector graphics editor — SVG drawing, PDF import, CorelDRAW and Visio files | `44_apps` |
| `kcolorchooser` | 26.12.0 | Colour chooser — a colour dialog with a screen picker that can print the chosen colour | `44_apps` |
| `kgraphviewer` | 26.12.0 | Graphviz viewer — DOT graphs laid out and drawn, with zoom, a bird's-eye view and printing | `43_toolkits` |
| `koko` | 26.12.0 | Photo and video gallery — browse by folder, place and date, with slideshows and basic image editing | `44_apps` |
| `kolourpaint` | 26.12.0 | Paint program — draw, crop, recolour and scan | `44_apps` |
| `kontrast` | 26.12.0 | Colour contrast checker — WCAG contrast ratios for text and background pairs, with saved favourites | `44_apps` |
| `kphotoalbum` | 6.2.0 | Photo and video organiser — tag people, places and events, then find any picture by them | `44_apps` |
| `krita` | 6.0.5.1 | Krita: digital painting, illustration and frame-by-frame animation, for Qt 6 | `44_apps` |
| `kruler` | 26.12.0 | Screen ruler — measure distances on screen in pixels, from the tray | `44_apps` |
| `optipng` | 7.9.1 | Lossless PNG optimiser | `41_system` |
| `oxipng` | 10.2.1 | Lossless PNG optimiser | `41_system` |
| `pencil2d` | 0.7.2 | Pencil2D: hand-drawn 2D animation with bitmap and vector layers, for Qt 6 | `44_apps` |
| `pngquant` | 2.18.0 | Lossy PNG compressor — reduces a truecolour PNG to a palette | `41_system` |
| `rawtherapee` | 5.13 | RAW photo developer with non-destructive, per-image processing profiles | `44_apps` |
| `spectacle` | 6.8.4 | Screenshot and screen recording tool — regions, windows, annotations, OCR and video | `50_desktop` |
| `swayimg` | 5.7 | Image viewer for Wayland and the console — no toolkit, Lua-configured | `44_apps` |
| `timg` | 1.6.3 | Terminal image and video viewer | `44_apps` |

### 3d

3D modelling, animation, voxel and mesh tools and libraries, and scientific visualisation. 18 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `admesh` | 0.98.5 | STL mesh checking and repair tool | `41_system` |
| `alembic` | 1.8.12 | Alembic: baked geometry and animation interchange (Ogawa .abc) — Blender's import and export | `41_system` |
| `assimp` | 6.0.6 | Reads and writes some 40 3D model formats (glTF, OBJ, FBX, Collada, STL) into one scene graph | `41_system` |
| `blender` | 5.3.0 | Blender: 3D modelling, sculpting, animation, rendering (Cycles, EEVEE), compositing and video editing | `44_apps` |
| `draco` | 1.5.9 | Google's compressed geometry and point-cloud format, library and codec tools | `41_system` |
| `embree` | 4.5.0 | Intel's CPU ray-tracing kernels for renderers, from SSE2 to AVX-512, chosen at run time | `42_graphics` |
| `f3d` | 4.0.1 | F3D — fast 3D viewer for STEP, glTF, FBX, STL, OBJ and more, with thumbnails for the file manager | `44_apps` |
| `gl2ps` | 1.4.3 | OpenGL scenes to PostScript, PDF and SVG, for Octave's figure printing | `42_graphics` |
| `goxel` | 0.15.1 | 3D voxel editor, drawn with OpenGL through GLFW and no toolkit | `44_apps` |
| `lib3mf` | 2.5.0 | Reference implementation of the 3D Manufacturing Format (3MF) for reading and writing 3D print files | `41_system` |
| `libspnav` | 1.2 | Client library for 6-DoF 3D mice (3Dconnexion SpaceNavigator and friends) through spacenavd | `42_graphics` |
| `manifold` | 3.5.5 | Guaranteed-manifold mesh boolean library, the geometry kernel OpenSCAD renders with | `42_graphics` |
| `meshoptimizer` | 1.3 | Mesh optimisation library — vertex cache, overdraw, simplification and compression — and gltfpack | `41_system` |
| `oidn` | 2.5.1 | Intel's AI denoising of path-traced images on the CPU, with oidnDenoise | `42_graphics` |
| `opencsg` | 1.8.2 | Image-based constructive solid geometry rendering with OpenGL | `42_graphics` |
| `opensubdiv` | 3.8.0 | Pixar's OpenSubdiv: subdivision surface evaluation on the CPU and in GLSL — Blender's Subdivision modifier | `42_graphics` |
| `openvdb` | 13.0.0 | OpenVDB and NanoVDB: sparse volumes — Blender's smoke, fire and volume objects | `42_graphics` |
| `vtk` | 9.7.2 | The Visualization Toolkit: meshes, filters and OpenGL rendering, with Python bindings | `42_graphics` |

### cad

Mechanical, architectural and 2D CAD, geometry kernels, meshing and FEM. 17 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `calculix` | 2.24 | Three-dimensional structural and thermal finite element solver (ccx) with an Abaqus-style input deck | `41_system` |
| `cgal` | 6.2.1 | Computational Geometry Algorithms Library (header-only C++) | `41_system` |
| `clipper2` | 2.0.1 | Polygon clipping and offsetting library | `41_system` |
| `coin` | 4.0.10 | Open Inventor 3D scene graph library, the viewer under FreeCAD | `42_graphics` |
| `freecad` | 1.1.4 | Parametric 3D CAD modeller: Part Design, Sketcher, TechDraw, FEM, CAM, BIM and Assembly | `44_apps` |
| `gmsh` | 4.15.2 | 3D finite element mesh generator with CAD, meshing and post-processing (FLTK) | `44_apps` |
| `ifcopenshell` | 0.9.0post1 | IFC (BIM) toolkit: the C++ parser and OpenCASCADE geometry, IfcConvert and the ifcopenshell Python module FreeCAD's BIM workbench imports | `42_graphics` |
| `librecad` | 2.2.1.6 | 2D CAD drafting with DXF and DWG import (Qt 5) | `44_apps` |
| `netgen` | 6.2.2604 | Automatic 3D tetrahedral mesh generator (nglib, OpenCASCADE geometry and the Python module FreeCAD's FEM drives) | `42_graphics` |
| `opencascade` | 7.9.3 | Open CASCADE Technology, the B-rep CAD kernel with STEP, IGES and glTF exchange | `42_graphics` |
| `openscad` | 2026.09.27 | The programmer's solid 3D CAD modeller: models written as scripts, rendered with Manifold and CGAL | `44_apps` |
| `pivy` | 0.6.11 | Python bindings for Coin and SoQt, the scene-graph API FreeCAD's workbenches script | `43_toolkits` |
| `polyclipping` | 6.4.2 | Clipper 1 — polygon clipping and offsetting library, the API libnest2d and CuraEngine link | `41_system` |
| `qcad` | 27.0.6.0 | 2D CAD with DXF, script add-ons and a large part library (community edition, Qt 6) | `44_apps` |
| `qhull` | 8.0.2 | Convex hulls, Delaunay triangulation and Voronoi diagrams | `41_system` |
| `solvespace` | 3.3 | Parametric 2D and 3D CAD with a constraint solver (Qt 6 interface) | `44_apps` |
| `soqt` | 1.6.4 | Qt 6 bindings for the Coin 3D scene graph (viewers and render areas) | `43_toolkits` |

### fabrication

3D-printing slicers and hosts, and CNC control. 13 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bcnc` | 1.0.0 | GRBL CNC controller and G-code sender with an editor, probing, auto-levelling and CAM tools (Tk) | `44_apps` |
| `candle2` | 2.4 | GRBL CNC and laser controller with a G-code visualiser, height maps and jogging (Qt 5) | `44_apps` |
| `cncjs` | 1.14.2 | Web-based controller for Grbl, Marlin, Smoothieware and TinyG CNC machines, served to the browser | `41_system` |
| `cura` | 5.13.0 | UltiMaker's slicer: prepares 3D models for FDM printing, with printer definitions and material profiles | `44_apps` |
| `curaengine` | 5.13.0 | The slicer behind Cura, also usable on its own from the command line | `42_graphics` |
| `libarcus` | 5.11.1 | The protobuf message socket between Cura and CuraEngine | `41_system` |
| `libnest2d` | 5.11.0.alpha0 | Header-only 2D bin packing, which arranges parts on Cura's build plate | `41_system` |
| `libsavitar` | 5.12.0 | The 3MF scene reader and writer under Cura | `41_system` |
| `linuxcnc` | 2.9.10 | CNC machine controller for mills, lathes, routers and plasma: HAL, G-code interpreter and the AXIS GUI | `44_apps` |
| `orcaslicer` | 2.4.2 | G-code slicer for FDM printers with calibration tools and a wide printer-profile library | `44_apps` |
| `printrun` | 2.2.0 | pronsole and printcore — send a sliced job to a printer over USB serial | `41_system` |
| `prusaslicer` | 2.9.7 | Turns 3D models into G-code for FDM and resin printers, with the bundled vendor profiles | `44_apps` |
| `uranium` | 5.13.0 | The Python and Qt Quick application framework Cura is built on | `43_toolkits` |

### fonts

Font packages, and font libraries and tooling. 30 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bdftopcf` | 1.1 | Convert X font from Bitmap Distribution Format to Portable Compiled Format | `41_system` |
| `encodings` | 1.1.0 | X.org font encoding files | `41_system` |
| `font-adobe-75dpi` | 1.0.4 | X.org core bitmap fonts, served by Xwayland to its X11 clients | `41_system` |
| `font-caladea` | 20130214 | Caladea — a serif face metric-compatible with Cambria | `41_system` |
| `font-carlito` | 20130920 | Carlito — a sans face metric-compatible with Calibri | `41_system` |
| `font-cursor-misc` | 1.0.4 | X.org core bitmap fonts, served by Xwayland to its X11 clients | `41_system` |
| `font-droid-fallback` | 6.0.1r16 | Droid Sans Fallback — one small face for Chinese, Japanese and Korean text | `41_system` |
| `font-liberation` | 2.1.5 | Liberation Sans, Serif, Mono and Sans Narrow — metric-compatible with Arial, Times New Roman, Courier New and Arial Narrow | `43_toolkits` |
| `font-manager` | 0.9.6 | Font Manager and Font Viewer: browse, compare, preview and enable fonts, for GTK 4 | `44_apps` |
| `font-misc-misc` | 1.1.3 | X.org core bitmap fonts, served by Xwayland to its X11 clients | `41_system` |
| `font-util` | 1.4.2 | X.Org font utilities | `41_system` |
| `fontconfig` | 2.18.4 | A library and support programs used for configuring and customizing font access | `41_system` |
| `fontforge` | 20251009 | Outline and bitmap font editor: the GTK editor window, scripts and the Python module | `43_toolkits` |
| `fonttools` | 4.69.1 | Inspect, subset and convert font files from a prompt | `41_system` |
| `freetype2` | 2.15.0 | Font rasterization library | `41_system` |
| `libspiro` | 20240903 | Spiro curve library — turns clothoid spline control points into Bézier outlines | `41_system` |
| `mkfontscale` | 1.2.4 | Create an index of scalable font files for X | `41_system` |
| `nerd-fonts-symbols` | 3.5.1 | Symbols Nerd Font — the icon codepoints a patched font carries, as a fallback face | `41_system` |
| `noto-cjk` | 2.004 | Noto Sans CJK — Chinese, Japanese and Korean coverage in one collection | `41_system` |
| `noto-cjk-prefer-ja` | 1 | Noto Sans CJK JP first for sans-serif, serif and monospace — Japanese Han glyph forms | `41_system` |
| `noto-cjk-prefer-ko` | 1 | Noto Sans CJK KR first for sans-serif, serif and monospace — Korean Han glyph forms | `41_system` |
| `noto-cjk-prefer-zh` | 1 | Noto Sans CJK SC first for sans-serif, serif and monospace — Simplified Chinese Han glyph forms | `41_system` |
| `noto-emoji` | 2.051 | Noto Color Emoji — the desktop's colour emoji face | `43_toolkits` |
| `noto-fonts` | 2.015 | Noto Sans and Noto Sans Mono — the desktop's proportional and fixed faces | `41_system` |
| `noto-fonts-extra` | 1 | Noto Sans coverage for Arabic, Hebrew, Indic, Sinhala, Thai, Lao, Khmer, Myanmar, Ethiopic, Georgian and Armenian | `41_system` |
| `terminus-font` | 4.49.1 | Monospace bitmap console font | `41_system` |
| `terminus-ttf` | 4.49.3 | Scalable TTF build of Terminus, for the consumers that cannot draw a bitmap font | `44_apps` |
| `ttf-dejavu` | 2.37 | Font family based on the Bitstream Vera Fonts with a wider range of characters | `43_toolkits` |
| `ttf-jetbrains-mono` | 2.304 | JetBrains Mono — the desktop's monospace face, with its no-ligature NL family | `41_system` |
| `woff2` | 1.0.2 | Web Open Font Format 2 reference implementation: the WOFF2 codec libraries and tools | `41_system` |

### themes

Icon, cursor, sound and widget themes, and theme-configuration tools. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `adwaita-icon-theme` | 51.0 | GNOME's Adwaita icon and cursor theme — the symbolic-icon fallback GTK applications expect | `44_apps` |
| `adwaita-icon-theme-legacy` | 46.2 | AdwaitaLegacy, the full-colour icons Adwaita inherits for applications that look up the old icon names | `43_toolkits` |
| `breeze` | 6.8.4 | Breeze widget style, window decoration, colour schemes, cursors and the Next wallpaper | `43_toolkits` |
| `breeze-gtk` | 6.8.4 | Breeze GTK 2, 3 and 4 themes, light and dark, rendered from the Breeze colour schemes | `43_toolkits` |
| `hicolor-icon-theme` | 0.18 | Freedesktop.org Hicolor icon theme | `41_system` |
| `icon-naming-utils` | 0.8.90 | Perl script used for maintaining backwards compatibility with current desktop icon themes | `41_system` |
| `ocean-sound-theme` | 6.8.4 | Ocean sound theme — Plasma's login, notification, alert and alarm sounds | `43_toolkits` |
| `oxygen` | 6.8.4 | Oxygen widget style, window decoration, cursors, colour schemes, Plasma theme and global themes | `43_toolkits` |
| `oxygen-sounds` | 6.8.4 | Oxygen sound theme — the classic KDE event sounds | `43_toolkits` |
| `plasma-workspace-wallpapers` | 6.8.4 | Plasma wallpapers — the artwork of every Plasma release, at every screen size | `43_toolkits` |
| `qt5ct` | 1.9 | Qt 5 appearance settings — the palette, style, fonts and icon theme of every Qt 5 program, as a platform theme plugin | `43_toolkits` |
| `sound-theme-freedesktop` | 0.8 | The freedesktop default sound theme — event sounds libcanberra plays | `41_system` |

### xdg

freedesktop desktop integration: portals, MIME, desktop entries, AppStream, tray and indicators,
notifications, event sounds, script dialogs. 20 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `appstream` | 1.2.3 | AppStream metadata library and appstreamcli — reads and validates software component data | `43_toolkits` |
| `ayatana-ido` | 0.10.4 | Ayatana Indicator Display Objects — the GTK 3 menu widgets indicator menus are built from | `43_toolkits` |
| `chemical-mime-data` | 0.1.94 | MIME types for chemistry file formats — CML, PDB, MDL Molfile, XYZ, Gaussian and about 70 more | `41_system` |
| `debian-dep11` | 20261028 | Debian trixie's AppStream catalogue, for Discover's Debian lane offline | `41_system` |
| `desktop-file-utils` | 0.29 | Command line utilities for working with Desktop entries | `41_system` |
| `kdialog` | 26.12.0 | Script dialogs — message boxes, prompts, file pickers and progress bars from the shell | `44_apps` |
| `kunifiedpush` | 26.12.0 | UnifiedPush client library, push distributor daemon and its System Settings page | `43_toolkits` |
| `libayatana-appindicator` | 0.6.1 | Ayatana application indicators — a GTK 3 program's tray icon and menu as a StatusNotifierItem | `43_toolkits` |
| `libayatana-indicator` | 0.9.5 | Ayatana indicator library — the shared object behind application and system indicators | `43_toolkits` |
| `libcanberra` | 0.30 | XDG sound theme event sounds over ALSA, PulseAudio and GStreamer, with the GTK 3 module | `43_toolkits` |
| `libdbusmenu` | 16.04.0 | Menus passed over D-Bus — libdbusmenu-glib and the GTK 3 renderer libdbusmenu-gtk3 | `43_toolkits` |
| `libnotify` | 0.8.9 | Desktop notification client library and notify-send | `41_system` |
| `libportal` | 0.11.0 | Client library for the XDG desktop portals, with GTK 3 and GTK 4 parent windows | `43_toolkits` |
| `shared-mime-info` | 2.5.1 | The freedesktop.org shared MIME database and update-mime-database | `41_system` |
| `xdg-desktop-portal` | 1.22.2 | Desktop portal D-Bus framework (Wayland screencast / file-picker integration) | `42_graphics` |
| `xdg-desktop-portal-gtk` | 1.15.3 | GTK backend for xdg-desktop-portal — the GNOME and GTK settings, Print and Email portals | `43_toolkits` |
| `xdg-desktop-portal-kde` | 6.8.4 | KDE backend for xdg-desktop-portal — file chooser, screen cast, screenshots, settings and the rest under Plasma | `50_desktop` |
| `xdg-user-dirs` | 0.20 | Well-known user directories (Desktop, Documents, Music…) and their names in user-dirs.dirs | `41_system` |
| `xdg-utils` | 1.2.1 | Command line tools that assist applications with a variety of desktop integration tasks | `41_system` |
| `zenity` | 4.2.2 | GTK dialog boxes from the command line, and the file chooser other programs call | `43_toolkits` |

### accessibility

Screen readers, speech, braille and alternative input. 10 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `at-spi2-core` | 2.62.0.1 | Assistive Technology Service Provider Interface — the accessibility bus, ATK and the ATK bridge | `42_graphics` |
| `brltty` | 6.9.1 | Braille display and console speech — the screen reader | `41_system` |
| `dasher` | 5.0.0.beta.20200420 | Text entry by steering a pointer, eye tracker or switch through a predictive language model | `44_apps` |
| `espeak-ng` | 1.52.0 | Speech synthesis for over 100 languages, in about 15 MB | `41_system` |
| `kmouth` | 26.12.0 | Speech synthesiser front end — type sentences or pick them from phrase books and have them spoken | `44_apps` |
| `liblouis` | 3.39.0 | Braille translation — contracted and uncontracted tables for well over a hundred languages | `41_system` |
| `orca` | 51.2 | The screen reader: speech and braille over the AT-SPI accessibility tree | `44_apps` |
| `pcaudiolib` | 1.3 | The audio output layer espeak-ng speaks through | `41_system` |
| `piper` | 1.8.0 | Piper: neural text to speech on the CPU, with the voice model on the disk and nothing sent anywhere | `42_graphics` |
| `speech-dispatcher` | 0.12.1 | Speech synthesis server for screen readers, with espeak-ng as its voice | `41_system` |

### i18n

Unicode, locale, text shaping and segmentation, conversion, and translation. 21 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `crow-translate` | 4.1.0 | Translates typed text, a selection or a screen region, and speaks the result (Qt 6) | `44_apps` |
| `fribidi` | 1.0.18 | Implementation of the Unicode Bidirectional Algorithm (BIDI) | `41_system` |
| `gettext` | 1.0 | Utilities for internationalization and localization | `30_foundation` |
| `icu` | 78.3 | International Components for Unicode library | `30_foundation` |
| `iso-codes` | 4.20.1 | List of country, language and currency names | `41_system` |
| `kcharselect` | 26.12.0 | Character selector — every Unicode block, searchable, with each character's details | `44_apps` |
| `libdatrie` | 0.2.14 | Double-array trie — the dictionary structure libthai looks words up in | `41_system` |
| `libgrapheme` | 3.0.0 | Unicode string segmentation — grapheme clusters, words, sentences and line breaks | `41_system` |
| `liblangtag` | 0.6.8 | Library for parsing, matching and canonicalising BCP 47 language tags | `41_system` |
| `libphonenumber` | 9.0.44 | Google's library for parsing, formatting and validating international phone numbers (C++) | `41_system` |
| `libthai` | 0.1.30 | Thai word segmentation — where pango may wrap a line of Thai | `41_system` |
| `libunibreak` | 8.0.1 | Unicode line, word and grapheme breaking — where libass may wrap a subtitle | `41_system` |
| `libunistring` | 1.5 | Library for manipulating Unicode strings and C strings | `30_foundation` |
| `lokalize` | 26.12.0 | Translation editor — Gettext PO and XLIFF files with translation memory, glossary and quality checks | `44_apps` |
| `oniguruma` | 6.9.10 | Regular expression library with Ruby, Perl and POSIX syntaxes over many character encodings | `41_system` |
| `opencc` | 1.4.2 | Conversion between Traditional and Simplified Chinese | `41_system` |
| `poxml` | 26.12.0 | Translates DocBook XML through gettext PO files — xml2pot, po2xml, split2po and swappo | `44_apps` |
| `snowball` | 3.2.0 | Snowball stemming compiler and libstemmer, the stemmers for 30 languages | `41_system` |
| `uchardet` | 0.0.8 | Guesses the character encoding of a text file — how mpv reads a subtitle that is not UTF-8 | `41_system` |
| `utf8proc` | 2.12.0 | Unicode normalization, case folding and grapheme segmentation library | `41_system` |
| `utfcpp` | 5.0.0 | Header-only C++ library for checking and converting UTF-8, UTF-16 and UTF-32 text | `41_system` |

### spelling

Spell checking, hyphenation, thesaurus and their dictionaries. 10 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aspell` | 0.60.8.3 | GNU Aspell spell checker, library and command | `41_system` |
| `aspell-en` | 2026.02.25.0 | English dictionaries for Aspell (en_US, en_GB, en_CA, en_AU) | `41_system` |
| `enchant` | 2.8.21 | Spell-checking library over several engines, built with its Hunspell and Aspell providers | `41_system` |
| `gspell` | 1.14.6 | Spell checking for GTK 3 text views and entries, over enchant | `43_toolkits` |
| `hunspell` | 1.7.6 | Spell checker and morphological analyser — the library LibreOffice, Firefox and enchant check through | `41_system` |
| `hunspell-en` | 26.8.3.1 | English spelling dictionaries, hyphenation patterns and thesaurus from the LibreOffice dictionaries release | `41_system` |
| `hyphen` | 2.8.10 | Hyphenation library for TeX-style pattern files | `41_system` |
| `libspelling` | 0.4.11 | Spell checking for GTK 4 text views and GtkSourceView 5, over enchant | `44_apps` |
| `mythes` | 1.2.7 | Thesaurus library and the index generator for its data files | `41_system` |
| `qtspell` | 1.0.2 | Spell checking for Qt text widgets, through Enchant | `43_toolkits` |

### gtk

The GLib and GTK platform and GNOME/Xfce desktop-platform libraries: widgets, settings, bindings,
GIO plug-ins. 29 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `atkmm2.28` | 2.28.5 | C++ bindings for ATK, the 1.6 API (atkmm-1.6) that gtkmm 3 builds on | `42_graphics` |
| `blueprint-compiler` | 0.22.2 | Markup language and compiler for GTK 4 user interfaces | `43_toolkits` |
| `dconf` | 51.0 | Low-level configuration store — the GSettings backend, its D-Bus service and the dconf tool | `41_system` |
| `exo` | 4.20.0 | Xfce extension library for GTK 3 applications | `43_toolkits` |
| `glib` | 2.90.2 | Low-level libraries useful for providing data structure handling for C, portability wrappers and interfaces | `41_system` |
| `glib-introspection` | 2.90.2 | GLib's introspection data: the GLib, GObject, GModule, Gio and GIRepository GIR and typelib files | `41_system` |
| `glibmm` | 2.90.0 | C++ bindings for GLib and GIO, the 2.68 API (glibmm-2.68, giomm-2.68) that gtkmm 4 builds on | `41_system` |
| `glibmm2.66` | 2.66.10 | C++ bindings for GLib and GIO, the 2.4 API (glibmm-2.4, giomm-2.4) that gtkmm 3 builds on | `41_system` |
| `gobject-introspection` | 1.86.0 | GObject introspection: g-ir-scanner, g-ir-compiler, libgirepository-1.0 and the base GIR/typelib data (cairo, freetype2, fontconfig, libxml2, GL, DBus) | `41_system` |
| `gsettings-desktop-schemas` | 51.0 | GSettings schemas shared by GTK and GNOME applications: interface, fonts, proxy, privacy | `41_system` |
| `gtk3` | 3.24.52 | GTK 3 widget toolkit, with the Wayland and X11 backends | `43_toolkits` |
| `gtk4` | 4.24.2 | GTK 4 widget toolkit, with the Wayland and X11 backends, Vulkan and GStreamer media | `43_toolkits` |
| `gtkmm3` | 3.24.11 | C++ bindings for GTK 3 (gtkmm-3.0), with the atkmm and X11 APIs | `43_toolkits` |
| `gtkmm4` | 4.24.0 | C++ bindings for GTK 4 (gtkmm-4.0) | `43_toolkits` |
| `gtksourceview4` | 4.8.4 | Source code editing widget for GTK 3 — highlighting, completion, search | `43_toolkits` |
| `gtksourceview5` | 5.22.0 | Source code editing widget for GTK 4 — highlighting, completion, search | `43_toolkits` |
| `gvfs` | 1.62.0 | GIO virtual filesystem — sftp, smb, dav, trash, recent, MTP, camera and device volumes for GTK applications | `43_toolkits` |
| `libadwaita` | 1.10.0 | GNOME's building blocks for GTK 4 applications — adaptive widgets and styles | `43_toolkits` |
| `libgee` | 0.20.8 | GObject collection library — lists, maps, sets and queues for Vala and C | `41_system` |
| `libgudev` | 238 | GObject bindings for libudev (used by upower and NetworkManager) | `41_system` |
| `libhandy` | 1.8.3 | Adaptive widgets for GTK 3 applications | `43_toolkits` |
| `libpeas` | 1.38.1 | GObject plugin engine, 1.x API — Rhythmbox's plugin loader | `43_toolkits` |
| `libshumate` | 1.7.1 | Map widget for GTK 4, drawing raster and vector tiles | `43_toolkits` |
| `libsigc++2` | 2.12.1 | Typesafe callback framework for C++, the 2.x API (sigc++-2.0) that gtkmm 3 builds on | `41_system` |
| `libsigc++3` | 3.6.0 | Typesafe callback framework for C++, the 3.x API (sigc++-3.0) that gtkmm 4 builds on | `41_system` |
| `libxfce4ui` | 4.20.2 | Xfce widget library, with its X11 and Wayland paths | `43_toolkits` |
| `libxfce4util` | 4.20.1 | Xfce utility library | `41_system` |
| `vte3` | 0.84.1 | Terminal emulator widget for GTK 3 and GTK 4 | `43_toolkits` |
| `xfconf` | 4.20.0 | Xfce configuration store — libxfconf and the xfconfd daemon | `41_system` |

### qt6

The Qt 6 modules, and everything in `group = qt6`. 32 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-pyside6` | 6.12.1 | PySide6 and Shiboken6, the official Qt 6 bindings for Python (FreeCAD's scripting GUI) | `43_toolkits` |
| `qt6-qt3d` | 6.12.1 | Qt 6 3D — scene graph, render, input, logic, animation and extras aspects, C++ and QML | `43_toolkits` |
| `qt6-qt5compat` | 6.12.1 | Qt 6 Core5Compat — QTextCodec, QRegExp and the Qt 5 graphical effects for code ported from Qt 5 | `43_toolkits` |
| `qt6-qtbase` | 6.12.1 | Qt 6 core, GUI, widgets, network, SQL, D-Bus and printing, with the Wayland and X11 platform plugins | `43_toolkits` |
| `qt6-qtcharts` | 6.12.1 | Qt 6 Charts — chart widgets and QML chart types | `43_toolkits` |
| `qt6-qtconnectivity` | 6.12.1 | Qt 6 Bluetooth and NFC — QtBluetooth over BlueZ and QtNfc over PC/SC | `43_toolkits` |
| `qt6-qtdeclarative` | 6.12.1 | Qt 6 QML and Qt Quick — the language, the engine, Qt Quick Controls and the qml tools | `43_toolkits` |
| `qt6-qtgraphs` | 6.12.1 | Qt 6 Graphs — 2D and 3D data visualisation for QML and widgets | `43_toolkits` |
| `qt6-qthttpserver` | 6.12.1 | Qt 6 HTTP Server — an embeddable HTTP server with request routing and WebSocket upgrades | `43_toolkits` |
| `qt6-qtimageformats` | 6.12.1 | Qt 6 image format plugins — TIFF, WebP, ICNS, TGA and WBMP | `43_toolkits` |
| `qt6-qtlanguageserver` | 6.12.1 | Qt 6 Language Server Protocol and JSON-RPC library, used by qmlls | `43_toolkits` |
| `qt6-qtlocation` | 6.12.1 | Qt 6 Location — maps, places and routing for QML | `43_toolkits` |
| `qt6-qtmqtt` | 6.12.1 | Qt 6 MQTT — MQTT 3.1, 3.1.1 and 5 client, for LabPlot's live data sources | `43_toolkits` |
| `qt6-qtmultimedia` | 6.12.1 | Qt 6 Multimedia — audio, video playback and capture through FFmpeg and PipeWire, with a GStreamer backend | `43_toolkits` |
| `qt6-qtnetworkauth` | 6.12.1 | Qt 6 Network Authorization — OAuth 1 and OAuth 2 clients | `43_toolkits` |
| `qt6-qtpositioning` | 6.12.1 | Qt 6 Positioning — position sources from GeoClue and NMEA | `43_toolkits` |
| `qt6-qtquick3d` | 6.12.1 | Qt 6 Quick 3D — 3D scenes in QML | `43_toolkits` |
| `qt6-qtremoteobjects` | 6.12.1 | Qt 6 Remote Objects — QObjects shared between processes | `43_toolkits` |
| `qt6-qtscxml` | 6.12.1 | Qt 6 SCXML and StateMachine — state charts compiled or interpreted | `43_toolkits` |
| `qt6-qtsensors` | 6.12.1 | Qt 6 Sensors — accelerometer, gyroscope and light sensors through iio-sensor-proxy (no sensor daemon is ported) | `43_toolkits` |
| `qt6-qtserialport` | 6.12.1 | Qt 6 SerialPort — serial and USB-serial device access | `43_toolkits` |
| `qt6-qtshadertools` | 6.12.1 | Qt 6 shader tools — qsb, the GLSL/HLSL/MSL/SPIR-V baker Qt Quick and Qt RHI shaders are compiled with | `43_toolkits` |
| `qt6-qtspeech` | 6.12.1 | Qt 6 TextToSpeech — speech synthesis through speech-dispatcher | `43_toolkits` |
| `qt6-qtsvg` | 6.12.1 | Qt 6 SVG rendering — QSvgRenderer, QSvgWidget and the SVG image and icon engine plugins | `43_toolkits` |
| `qt6-qttools` | 6.12.1 | Qt 6 tools — Designer, Linguist, Assistant, Qt Help, UiTools, lrelease, qdbus and qtdiag | `43_toolkits` |
| `qt6-qttranslations` | 6.12.1 | Qt 6 English catalogues: the plural forms of the Qt libraries and tools | `43_toolkits` |
| `qt6-qtvirtualkeyboard` | 6.12.1 | Qt 6 Virtual Keyboard — an on-screen keyboard input method with word prediction for Qt applications | `43_toolkits` |
| `qt6-qtwayland` | 6.12.1 | Qt 6 Wayland compositor library and the client decoration and shell plugins | `43_toolkits` |
| `qt6-qtwebchannel` | 6.12.1 | Qt 6 WebChannel — QObjects shared with HTML and JavaScript clients | `43_toolkits` |
| `qt6-qtwebengine` | 6.140.0 | Qt 6 WebEngine and Qt PDF — the Chromium web engine as Qt widgets and Qt Quick types | `43_toolkits` |
| `qt6-qtwebsockets` | 6.12.1 | Qt 6 WebSockets — RFC 6455 client and server | `43_toolkits` |
| `qt6-qtwebview` | 6.12.1 | Qt 6 WebView — web content in a Qt Quick item, rendered through Qt WebEngine | `43_toolkits` |

### qt5

The Qt 5 modules, `group = qt5`. 11 ports.

Qt 5 has no public security fixes for 2026, so a program builds against Qt 6 whenever its release does.
These have no release that builds with Qt 6:

| Port | Why it stays on Qt 5 |
|---|---|
| `candle2` | 2.4 draws through `QGLWidget`, which Qt 6 removed, and there is no later release |
| `gnuradio` | gr-qtgui on the 3.10 line is Qt 5, PyQt5 and Qwt; the Qt 6 port is on an unreleased branch |
| `librecad` | 2.2.1.5 accepts Qt 6 in its project files, but its code still uses `QRegExp`, `QTextCodec`, `QPrinter::PageSize` and `QDesktopWidget` |
| `lmms` | 1.2.2 is the last stable release; 1.3 is an alpha |
| `mumble` | The 1.5 series is Qt 5; Qt 6 arrives with 1.6, whose only release is a release candidate |
| `qsstv` | 9.5.8 builds against Qt 5 only |
| `quassel` | 0.14.0 is the last release, and its main branch is Qt 5 too; the Qt 6 port is an unmerged pull request |
| `smplayer` | Its Qt 6 build does not compile: `QTextStream::setCodec`, `QRegExp` and `QDesktopWidget` throughout |
| `sqlitebrowser` | 3.13.1 finds Qt 5 only |
| `vlc` | VLC 3's interface is Qt 5; the Qt 6 interface is VLC 4's, which is unreleased |
| `wsjtx` | 3.0.1 finds Qt 5 only |

`python3-pyqt5`, `python3-pyqtgraph`, `qwt-qt5`, `qca-qt5`, `sonnet-qt5`, `libdbusmenu-qt5` and
`qt5ct` are there for those programs and their plugins. A Qt 5 port that links OpenSSL links the
`openssl3` port, [a second version beside the
first](../05-developer/writing-ports.md#a-second-version-beside-the-first).

| Port | Version | Description | Phase |
|---|---|---|---|
| `qt5-qtbase` | 5.15.19 | Qt 5 core, GUI, widgets, network, SQL, D-Bus and printing, with the X11 platform plugin, for programs that build against Qt 5 only | `43_toolkits` |
| `qt5-qtdeclarative` | 5.15.19 | Qt 5 QML and Qt Quick — the declarative UI language, its JavaScript engine and the Quick scene graph | `43_toolkits` |
| `qt5-qtgraphicaleffects` | 5.15.19 | Qt 5 Quick graphical effects — the blur, shadow, glow and colour QML types | `43_toolkits` |
| `qt5-qtmultimedia` | 5.15.19 | Qt 5 multimedia — audio, video and camera through GStreamer, PulseAudio and ALSA | `43_toolkits` |
| `qt5-qtquickcontrols2` | 5.15.19 | Qt 5 Quick Controls 2 — the QML control set with its Fusion, Material, Universal and Imagine styles | `43_toolkits` |
| `qt5-qtserialport` | 5.15.19 | Qt 5 serial port access, with port enumeration through udev | `43_toolkits` |
| `qt5-qtsvg` | 5.15.19 | Qt 5 SVG rendering — QSvgRenderer, QSvgWidget and the SVG image and icon engine plugins | `43_toolkits` |
| `qt5-qttools` | 5.15.19 | Qt 5 tools — Designer, Linguist with lrelease and lupdate, Assistant, qdbus and the Qt help and UI tools libraries | `43_toolkits` |
| `qt5-qtwayland` | 5.15.19 | Qt 5 Wayland platform plugin, so Qt 5 programs run as native Wayland clients, and the QtWaylandCompositor module | `43_toolkits` |
| `qt5-qtwebsockets` | 5.15.19 | Qt 5 WebSocket client and server, from C++ and QML | `43_toolkits` |
| `qt5-qtx11extras` | 5.15.19 | Qt 5 X11 extras — QX11Info, which Qt 5 programs use to reach the X11 display under Xwayland | `43_toolkits` |

### qt-extra

Third-party and KDE-hosted Qt add-on libraries that are not in KF6. 31 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `cpp-utilities` | 5.37.0 | Martchus's C++ utility library: argument parsing, conversions, I/O and the CMake modules his programs build with | `41_system` |
| `dragon-media-backend` | 0.90.1 | KDE audio playback library for music players — FFmpeg decoding, PipeWire, PulseAudio and SDL output, spectrum data, audio CDs | `43_toolkits` |
| `futuresql` | 0.1.1 | Asynchronous, non-blocking SQLite access for Qt, with results returned as futures | `43_toolkits` |
| `kcolorpicker` | 0.3.1 | Qt colour picker button with a palette popup, used by kImageAnnotator | `43_toolkits` |
| `kddockwidgets` | 2.5.1 | KDAB dock widget framework for Qt 6, with the Widgets and Qt Quick front ends | `43_toolkits` |
| `kdiagram` | 3.0.1 | KDE charting widgets: KChart for business charts and KGantt for Gantt diagrams | `43_toolkits` |
| `kdsingleapplication` | 1.2.1 | KDAB helper class for single-instance Qt 6 applications | `43_toolkits` |
| `kdsoap` | 2.3.0 | KDAB's Qt SOAP library, client and server, with the kdwsdl2cpp code generator | `43_toolkits` |
| `kdsoap-ws-discovery-client` | 0.4.0 | WS-Discovery client over KDSoap, which finds SMB hosts on the local network for KIO's smb worker | `43_toolkits` |
| `kimageannotator` | 0.7.2 | Qt image annotation widgets — arrows, text, blur and stickers — used by Gwenview | `43_toolkits` |
| `kirigami-addons` | 1.16.1 | Additional Kirigami components: form cards, dialogs and pickers | `43_toolkits` |
| `kirigami-app-components` | 1.1.1 | Kirigami application components: an action collection with a shortcut editor and a command bar | `43_toolkits` |
| `kqtquickcharts` | 26.12.0 | KDE QtQuick chart components — the line and bar charts in KTouch's statistics | `43_toolkits` |
| `kquickimageeditor` | 0.7.0.1 | QML image editing components: crop, rotate, resize and annotate, with Highway-vectorised filters | `43_toolkits` |
| `ktextaddons` | 2.3.0 | KDE text add-ons: translation, grammar check, autocorrection, emoji and text-to-speech for text editors | `43_toolkits` |
| `libdbusmenu-lxqt` | 0.4.0 | DBusMenu for Qt 6 — exports and imports the menus of tray icons over D-Bus | `43_toolkits` |
| `libdbusmenu-qt5` | 0.9.3.20160218 | DBusMenu for Qt 5 — exports and imports the menus of tray icons over D-Bus | `43_toolkits` |
| `libqaccessibilityclient` | 0.6.0 | Qt client library for the AT-SPI accessibility bus, which KWin's zoom uses to follow focus | `43_toolkits` |
| `mpvqt` | 1.2.1 | Qt Quick item that renders libmpv, used by Haruna | `43_toolkits` |
| `phonon` | 4.12.0 | KDE multimedia API for Qt 6; playback goes through a backend port | `43_toolkits` |
| `phonon-backend-vlc` | 0.12.0 | Phonon backend that plays through libvlc | `43_toolkits` |
| `polkit-qt6` | 0.201.1 | Qt 6 wrapper around the polkit client and agent libraries | `43_toolkits` |
| `python3-qscintilla` | 2.14.1 | QScintilla for Python as PyQt6.Qsci, for QGIS's console and script editor | `43_toolkits` |
| `qcoro` | 0.13.0 | C++20 coroutines for Qt — co_await on network replies, D-Bus calls, processes, timers and QML | `43_toolkits` |
| `qscintilla` | 2.14.1 | The Scintilla editor widget for Qt 6, in Octave and QGIS | `43_toolkits` |
| `qtforkawesome` | 0.3.4 | The Fork Awesome icon font as a Qt 6 library, icon engine plugin and Qt Quick image provider | `43_toolkits` |
| `qtutilities` | 6.24.0 | Martchus's Qt 6 utility library: settings dialogs, about dialog, notifications and resources | `43_toolkits` |
| `quazip` | 1.7.2 | Qt 6 C++ wrapper for zip archives | `43_toolkits` |
| `qwt` | 6.3.0 | Qt widgets for plots, dials and scales, for QGIS | `43_toolkits` |
| `qwt-qt5` | 6.3.0 | Qwt for Qt 5 — plot, dial and scale widgets for GNU Radio's gr-qtgui and Qt 5 SDR tools | `43_toolkits` |
| `sonnet-qt5` | 5.116.0 | KDE Frameworks 5 Sonnet — spell checking for Qt 5 widgets, through Hunspell and Aspell | `43_toolkits` |

### kf6

KDE Frameworks 6: every port whose homepage is under invent.kde.org/frameworks, whatever it does. 71
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `attica` | 6.32.0 | KDE Frameworks: Open Collaboration Services client library | `43_toolkits` |
| `baloo` | 6.32.0 | KDE Frameworks: file search and tagging, with the per-user file indexer baloo_file | `43_toolkits` |
| `bluez-qt` | 6.32.0 | KDE Frameworks: Qt wrapper for the BlueZ 5 D-Bus API | `43_toolkits` |
| `breeze-icons` | 6.32.0 | Breeze icon theme, light and dark, and its Qt resource library | `43_toolkits` |
| `extra-cmake-modules` | 6.32.0 | Extra modules and scripts for CMake (KDE) | `41_system` |
| `frameworkintegration` | 6.32.0 | KDE Frameworks: KStyle and the platform integration plugin | `43_toolkits` |
| `karchive` | 6.32.0 | KDE Frameworks: reading and writing compressed archives | `43_toolkits` |
| `kauth` | 6.32.0 | KDE Frameworks: execute actions as a privileged user through polkit | `43_toolkits` |
| `kbookmarks` | 6.32.0 | KDE Frameworks: bookmark storage and menus | `43_toolkits` |
| `kcalendarcore` | 6.32.0 | KDE Frameworks: iCalendar data model and parser | `43_toolkits` |
| `kcmutils` | 6.32.0 | KDE Frameworks: configuration modules for widget and QML settings pages | `43_toolkits` |
| `kcodecs` | 6.32.0 | KDE Frameworks: string encodings and charset detection | `43_toolkits` |
| `kcolorscheme` | 6.32.0 | KDE Frameworks: colour-scheme loading and roles | `43_toolkits` |
| `kcompletion` | 6.32.0 | KDE Frameworks: text completion helpers and widgets | `43_toolkits` |
| `kconfig` | 6.32.0 | KDE Frameworks: persistent application configuration | `43_toolkits` |
| `kconfigwidgets` | 6.32.0 | KDE Frameworks: widgets for configuration dialogs | `43_toolkits` |
| `kcontacts` | 6.32.0 | KDE Frameworks: vCard address book data model | `43_toolkits` |
| `kcoreaddons` | 6.32.0 | KDE Frameworks: core non-GUI utilities, plugins and jobs | `43_toolkits` |
| `kcrash` | 6.32.0 | KDE Frameworks: crash handler that restarts or reports a crashed application | `43_toolkits` |
| `kdav` | 6.32.0 | KDE Frameworks: WebDAV, CalDAV and CardDAV client jobs | `43_toolkits` |
| `kdbusaddons` | 6.32.0 | KDE Frameworks: convenience classes for Qt D-Bus | `43_toolkits` |
| `kdeclarative` | 6.32.0 | KDE Frameworks: QML integration and controls | `43_toolkits` |
| `kded` | 6.32.0 | KDE Frameworks: kded6, the daemon that hosts session modules | `43_toolkits` |
| `kdesu` | 6.32.0 | KDE Frameworks: running programs as another user through sudo | `43_toolkits` |
| `kdnssd` | 6.32.0 | KDE Frameworks: DNS-SD service discovery through Avahi | `43_toolkits` |
| `kdoctools` | 6.32.0 | KDE Frameworks: DocBook to HTML and manual page tools (meinproc6) | `43_toolkits` |
| `kfilemetadata` | 6.32.0 | KDE Frameworks: file metadata and text extraction | `43_toolkits` |
| `kglobalaccel` | 6.32.0 | KDE Frameworks: global keyboard shortcuts through kglobalacceld | `43_toolkits` |
| `kguiaddons` | 6.32.0 | KDE Frameworks: colours, fonts, clipboard and key helpers for Qt GUIs | `43_toolkits` |
| `kholidays` | 6.32.0 | KDE Frameworks: public holiday, season and astronomical calendars | `43_toolkits` |
| `ki18n` | 6.32.0 | KDE Frameworks: gettext-based translation for Qt programs | `43_toolkits` |
| `kiconthemes` | 6.32.0 | KDE Frameworks: icon theme lookup and icon dialogs | `43_toolkits` |
| `kidletime` | 6.32.0 | KDE Frameworks: user idle-time reporting | `43_toolkits` |
| `kimageformats` | 6.32.0 | KDE Frameworks: QImage plugins for AVIF, HEIF, JPEG XL, JPEG 2000, EXR, RAW, PSD, XCF, Krita and more | `43_toolkits` |
| `kio` | 6.32.0 | KDE Frameworks: network-transparent file access, workers and file dialogs | `43_toolkits` |
| `kirigami` | 6.32.0 | KDE Frameworks: QtQuick components for convergent applications | `43_toolkits` |
| `kitemmodels` | 6.32.0 | KDE Frameworks: proxy and helper item models for Qt | `43_toolkits` |
| `kitemviews` | 6.32.0 | KDE Frameworks: widget add-ons for Qt item views | `43_toolkits` |
| `kjobwidgets` | 6.32.0 | KDE Frameworks: widgets that track the progress of KJob tasks | `43_toolkits` |
| `kmime` | 6.32.0 | KDE Frameworks: MIME message parsing and assembly | `43_toolkits` |
| `knewstuff` | 6.32.0 | KDE Frameworks: downloading and installing add-on content | `43_toolkits` |
| `knotifications` | 6.32.0 | KDE Frameworks: desktop notifications through the freedesktop D-Bus interface | `43_toolkits` |
| `knotifyconfig` | 6.32.0 | KDE Frameworks: configuration dialog for desktop notifications | `43_toolkits` |
| `kpackage` | 6.32.0 | KDE Frameworks: loading and installing non-binary content packages | `43_toolkits` |
| `kparts` | 6.32.0 | KDE Frameworks: document-centric embeddable components | `43_toolkits` |
| `kpeople` | 6.32.0 | KDE Frameworks: a unified address book of contacts | `43_toolkits` |
| `kplotting` | 6.32.0 | KDE Frameworks: a plotting widget | `43_toolkits` |
| `kpty` | 6.32.0 | KDE Frameworks: pseudo-terminal devices for terminal emulators | `43_toolkits` |
| `kquickcharts` | 6.32.0 | KDE Frameworks: GPU-drawn charts for QtQuick | `43_toolkits` |
| `krunner` | 6.32.0 | KDE Frameworks: the runner plugin framework behind KRunner, Plasma search and the application launcher | `43_toolkits` |
| `kservice` | 6.32.0 | KDE Frameworks: desktop entry and plugin lookup (kbuildsycoca6) | `43_toolkits` |
| `kstatusnotifieritem` | 6.32.0 | KDE Frameworks: StatusNotifierItem tray icons over D-Bus | `43_toolkits` |
| `ksvg` | 6.32.0 | KDE Frameworks: themed SVG images and nine-part frames, cached, for Plasma and its widgets | `43_toolkits` |
| `ktexteditor` | 6.32.0 | KDE Frameworks: the KatePart text editor component | `43_toolkits` |
| `ktexttemplate` | 6.32.0 | KDE Frameworks: text template engine, for KDevelop's templates | `43_toolkits` |
| `ktextwidgets` | 6.32.0 | KDE Frameworks: rich text editing widgets with spell checking and speech | `43_toolkits` |
| `kunitconversion` | 6.32.0 | KDE Frameworks: unit conversion | `43_toolkits` |
| `kwallet` | 6.32.0 | KDE Frameworks: the KWallet client API, kwalletd6 and ksecretd, the session Secret Service that keeps the wallets | `43_toolkits` |
| `kwidgetsaddons` | 6.32.0 | KDE Frameworks: add-on widgets and classes for Qt Widgets | `43_toolkits` |
| `kwindowsystem` | 6.32.0 | KDE Frameworks: access to the windowing system, Wayland and X11 | `43_toolkits` |
| `kxmlgui` | 6.32.0 | KDE Frameworks: XML-described menus, toolbars and shortcut editors | `43_toolkits` |
| `modemmanager-qt` | 6.32.0 | KDE Frameworks: Qt wrapper for the ModemManager D-Bus API | `43_toolkits` |
| `networkmanager-qt` | 6.32.0 | KDE Frameworks: Qt wrapper for the NetworkManager D-Bus API | `43_toolkits` |
| `prison` | 6.32.0 | KDE Frameworks: barcode generation and scanning | `43_toolkits` |
| `purpose` | 6.32.0 | KDE Frameworks: the share menu and its local share targets | `43_toolkits` |
| `qqc2-desktop-style` | 6.32.0 | KDE Frameworks: QtQuick Controls style that follows the desktop palette and icons | `43_toolkits` |
| `solid` | 6.32.0 | KDE Frameworks: hardware discovery through udev, UDisks2 and UPower | `43_toolkits` |
| `sonnet` | 6.32.0 | KDE Frameworks: spell checking through Hunspell and Aspell | `43_toolkits` |
| `syndication` | 6.32.0 | KDE Frameworks: RSS and Atom feed parser | `43_toolkits` |
| `syntax-highlighting` | 6.32.0 | KDE Frameworks: syntax highlighting engine for structured text | `43_toolkits` |
| `threadweaver` | 6.32.0 | KDE Frameworks: high-level job-based multithreading | `43_toolkits` |

### kde

KDE Plasma and Gear platform pieces outside Frameworks that have no other domain: KIO workers,
thumbnailers, Plasma integration, KDE Wayland glue. 72 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aurorae` | 6.8.4 | Themeable SVG window decoration engine for KWin, with the Plastik theme | `50_desktop` |
| `baloo-widgets` | 26.12.0 | File metadata panel, tag and rating editors used by Dolphin | `43_toolkits` |
| `bluedevil` | 6.8.4 | Plasma Bluetooth — the tray applet, the settings page, pairing wizard, file sending and OBEX browsing | `50_desktop` |
| `cxx-rust-cssparser` | 1.1.0 | C++ library over Mozilla's Rust cssparser crate, for Union's style sheets | `41_system` |
| `discover` | 6.8.4 | Software centre — system updates over the A/B slots, Flatpaks, and firmware updates through fwupd | `50_desktop` |
| `ffmpegthumbs` | 26.12.0 | KIO thumbnailer for video files, through FFmpeg | `43_toolkits` |
| `flatpak-kcm` | 6.8.4 | Application Permissions page of System Settings — Flatpak permissions and stored portal answers | `50_desktop` |
| `kactivitymanagerd` | 6.8.4 | KDE activity manager — the daemon behind activities, recent documents and resource scoring | `50_desktop` |
| `kcron` | 26.12.0 | Task Scheduler — a System Settings page for user and system crontabs | `44_apps` |
| `kde-all` | 1 | All of KDE: the Plasma session and every KDE Gear application, as the two metas kde-plasma and kde-gear | `50_desktop` |
| `kde-cli-tools` | 6.8.4 | KDE command-line tools — kde-open, kioclient, kstart, kdesu, keditfiletype, kinfo and plasma-open-settings | `50_desktop` |
| `kde-gear` | 1 | Every KDE Gear application, as the eight kde-gear-* metas | `50_desktop` |
| `kde-gear-core` | 1 | The KDE Gear applications every desktop starts with: Dolphin, Konsole, Kate, Okular, Gwenview, Ark, Spectacle, KDE Connect, their KIO workers, plugins and thumbnailers | `50_desktop` |
| `kde-gear-devtools` | 1 | KDE Gear developer tools: KDevelop and its language plugins, profiler front ends, diff and UML tools, and the Plasma SDK | `50_desktop` |
| `kde-gear-education` | 1 | Every KDE Gear education application and the data they share | `50_desktop` |
| `kde-gear-games` | 1 | Every KDE Gear game | `50_desktop` |
| `kde-gear-graphics` | 1 | KDE Gear graphics: painting, scanning, image browsing, colour tools and camera access | `50_desktop` |
| `kde-gear-multimedia` | 1 | KDE Gear audio and video: players, recorders, editors, CD ripping and burning | `50_desktop` |
| `kde-gear-pim` | 1 | KDE Gear personal information management: KMail, Kontact, KOrganizer, KAddressBook, Akregator, Merkuro, the Akonadi resources and tools, KGpg and Itinerary | `50_desktop` |
| `kde-gear-utilities` | 1 | The remaining KDE Gear applications: desktop utilities, network and chat clients, the convergent mobile applications, Calligra and Lokalize | `50_desktop` |
| `kde-gtk-config` | 6.8.4 | Plasma's settings bridge to GTK — theme, fonts, icons, cursor and window buttons for GTK 3 and 4 applications | `50_desktop` |
| `kde-inotify-survey` | 26.12.0 | Warns when the inotify watch and instance limits run out, and raises them on request | `44_apps` |
| `kde-plasma` | 1 | The KDE Plasma session: KWin, the shell and its daemons, SDDM, the portal, the input method, and KDOS's own Plasma code, artwork and daemons | `50_desktop` |
| `kdecoration` | 6.8.4 | KDecoration3 — the plugin library KWin's window decorations are written against | `43_toolkits` |
| `kdegraphics-mobipocket` | 26.12.0 | Mobipocket (.mobi, .prc, .azw) reader library Okular and the thumbnailers open e-books through | `43_toolkits` |
| `kdegraphics-thumbnailers` | 26.12.0 | KIO thumbnailers for PostScript, PDF, Blender and camera raw files | `43_toolkits` |
| `kdenetwork-filesharing` | 26.12.0 | Dolphin properties pages that share a folder over Samba and edit its access control list | `44_apps` |
| `kdeplasma-addons` | 6.8.4 | Extra Plasma widgets, runners, wallpapers, window switchers, the desktop cube and accent-coloured keyboard lights | `50_desktop` |
| `kdesdk-kio` | 26.12.0 | perldoc:/ KIO worker that renders Perl POD documentation as HTML | `44_apps` |
| `kdesdk-thumbnailers` | 26.12.0 | Thumbnailer for gettext PO files — Dolphin shows each catalogue's translation progress | `44_apps` |
| `keditbookmarks` | 26.12.0 | Bookmark editor — the bookmarks every KDE application's Bookmarks menu shares | `44_apps` |
| `kglobalacceld` | 6.8.4 | Global shortcut registry library that KWin loads to serve org.kde.kglobalaccel | `50_desktop` |
| `khelpcenter` | 26.12.0 | Help centre — application handbooks, manual and info pages, with full-text search | `44_apps` |
| `kio-admin` | 26.12.0 | admin:/ KIO worker — read and write root-owned files from Dolphin through a polkit-authorised helper | `44_apps` |
| `kio-extras` | 26.12.0 | Extra KIO workers, thumbnailers and settings modules: SMB, SFTP, archives, man pages, MTP and iOS devices, recent files, file previews | `43_toolkits` |
| `kio-fuse` | 5.1.1 | FUSE bridge that mounts KIO locations so programs without KIO can open remote files by path | `43_toolkits` |
| `kio-gdrive` | 26.12.0 | gdrive:/ KIO worker for Google Drive, with a share plugin and file properties page | `44_apps` |
| `kio-zeroconf` | 26.12.0 | zeroconf:/ KIO worker — browse the DNS-SD services advertised on the local network | `44_apps` |
| `kmenuedit` | 6.8.4 | KDE menu editor — edits the application launcher's menu entries, categories and shortcuts | `50_desktop` |
| `knighttime` | 6.8.4 | Day and night schedule library and session daemon, for Night Light and automatic light and dark themes | `50_desktop` |
| `kpipewire` | 6.8.4 | Qt and QML components for PipeWire screen-cast streams: display, DMA-BUF import and recording | `43_toolkits` |
| `krohnkite` | 0.9.11.1 | Dynamic tiling for KWin, a KWin script with twelve layouts, shipped disabled | `50_desktop` |
| `kscreen` | 6.8.4 | Plasma display settings: the Display Configuration page, the output-switching OSD and applet, kscreenctl and the HDR calibrator | `50_desktop` |
| `kscreenlocker` | 6.8.4 | Plasma's screen locker: the locking library KWin links, the PAM unlock greeter and the Screen Locking settings page | `50_desktop` |
| `kwayland` | 6.8.4 | Qt-style client library for the Wayland and Plasma Wayland protocols | `43_toolkits` |
| `kwin` | 6.8.4 | KDE Plasma's Wayland compositor and window manager, with Xwayland for X11 clients | `50_desktop` |
| `kwrited` | 6.8.4 | KDE write daemon — shows messages sent with write and wall as desktop notifications | `50_desktop` |
| `layer-shell-qt` | 6.8.4 | Qt integration of the wlr layer-shell protocol, for panels, on-screen displays and lock screens | `43_toolkits` |
| `libkscreen` | 6.8.4 | Display configuration library over KWin's output protocols, and kscreen-doctor | `43_toolkits` |
| `libksysguard` | 6.8.4 | Process list, sensors and system statistics libraries behind System Monitor, ksystemstats and KDevelop's attach to process | `43_toolkits` |
| `libplasma` | 6.8.4 | Plasma's library of applets, containments and desktop themes, and its QML components | `43_toolkits` |
| `markdownpart` | 26.12.0 | KParts viewer for Markdown documents, behind Kate's Markdown preview and Konqueror | `44_apps` |
| `milou` | 6.8.4 | KRunner search results view, as a QML module and a Plasma search applet | `50_desktop` |
| `plasma-activities` | 6.8.4 | Client library and QML bindings for Plasma activities, and the plasma-activities-cli6 tool | `43_toolkits` |
| `plasma-activities-stats` | 6.8.4 | Library that queries the activity manager's record of recently and often used files and applications | `43_toolkits` |
| `plasma-browser-integration` | 6.8.4 | Native-messaging host joining Firefox and Chromium to Plasma — media controls, tab search in KRunner, downloads and sharing | `50_desktop` |
| `plasma-desktop` | 6.8.4 | KDE Plasma desktop shell — the desktop and panel containments, Kickoff, the task manager, the emoji selector and the input and session settings | `50_desktop` |
| `plasma-integration` | 6.8.4 | Qt platform theme that gives every Qt 6 and KF6 application the KDE palette, fonts, icons and file dialogs | `43_toolkits` |
| `plasma-nm` | 6.8.4 | Plasma network applet, connection editor and Wi-Fi, mobile broadband and VPN settings over NetworkManager | `50_desktop` |
| `plasma-pa` | 6.8.4 | Plasma volume applet, audio settings page and volume keys, over PulseAudio's protocol | `50_desktop` |
| `plasma-setup` | 6.8.4 | First-boot setup wizard — creates the first account and sets keyboard, time zone and network | `50_desktop` |
| `plasma-wayland-protocols` | 1.23.0 | KDE Plasma Wayland protocol definitions | `43_toolkits` |
| `plasma-welcome` | 6.8.4 | Plasma Welcome Center — the first-login tour, the post-update page and distribution pages | `50_desktop` |
| `plasma-workspace` | 6.8.4 | KDE Plasma workspace — plasmashell, session start and shutdown, KRunner, notifications, the panel applets and the workspace settings | `50_desktop` |
| `plasma5support` | 6.8.4 | Plasma 5's data engines and services, kept for the Plasma 6 widgets that read them | `43_toolkits` |
| `polkit-kde-agent-1` | 6.8.4 | KDE polkit authentication agent — the password dialog for actions an administrator must approve | `50_desktop` |
| `powerdevil` | 6.8.4 | KDE power management — idle dimming and suspend, lid and power-key policy, brightness, the battery applet and the Power settings | `50_desktop` |
| `qqc2-breeze-style` | 6.8.4 | Breeze style for Qt Quick Controls, drawn in QML for Kirigami applications | `43_toolkits` |
| `sddm-kcm` | 6.8.4 | Login Screen (SDDM) page of System Settings — greeter theme, autologin, sessions and the Plasma settings sync | `50_desktop` |
| `svgpart` | 26.12.0 | KParts viewer for SVG images, embedded by Konqueror, Ark's preview and other part hosts | `44_apps` |
| `systemsettings` | 6.8.4 | KDE System Settings — the window that hosts every settings module, with its search and KRunner entry | `50_desktop` |
| `union` | 6.8.4 | Union — KDE's CSS-driven style engine for Qt Widgets, Qt Quick and Kirigami | `43_toolkits` |

### toolkits

Other GUI and TUI toolkits for applications. 4 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `fltk` | 1.4.5 | The Fast Light Toolkit — a small C++ GUI library, Wayland first with an X11 fallback, and FLUID | `43_toolkits` |
| `motif` | 2.5.2 | The Motif widget toolkit (libXm, libMrm, uil) for X11 programs run under Xwayland | `43_toolkits` |
| `stfl` | 0.24 | Curses-based structured terminal forms library | `41_system` |
| `wxwidgets` | 3.2.12 | wxWidgets on GTK 3 — the native-widget C++ toolkit under KiCad, PrusaSlicer, FileZilla, VeraCrypt and wxPython | `43_toolkits` |

### audio-io

The sound stack: ALSA, PipeWire and WirePlumber, PulseAudio client, and portable audio I/O APIs. 18
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `alsa-lib` | 1.2.16.1 | ALSA library used by programs (including ALSA Utilities) requiring access to the ALSA sound interface | `41_system` |
| `alsa-topology-conf` | 1.2.5.1 | ALSA topology configuration files | `41_system` |
| `alsa-ucm-conf` | 1.2.16.1 | ALSA Use Case Manager configuration (and topologies) | `41_system` |
| `alsa-utils` | 1.2.16 | Various utilities for controlling sound card | `41_system` |
| `easyeffects` | 8.3.3 | Audio effects for PipeWire — equaliser, compressor, limiter, noise reduction and more on every stream and microphone | `44_apps` |
| `kmix` | 26.12.0 | Sound mixer — per-channel volume over PulseAudio and ALSA, with a tray icon and media keys | `44_apps` |
| `libao` | 1.2.2 | Audio output library over ALSA and PulseAudio | `41_system` |
| `libpulse` | 17.0 | PulseAudio client libraries and pactl/pacat — the server is pipewire-pulse | `41_system` |
| `libsoundio` | 2.0.0 | Cross-backend real-time audio input and output, through PulseAudio or ALSA | `41_system` |
| `openal-soft` | 1.25.2 | OpenAL 3D positional audio for games, played through PipeWire, Pulse or ALSA | `42_graphics` |
| `pipewire` | 1.6.12 | Audio and video stream router (replaces PulseAudio; carries Wayland screencast) | `42_graphics` |
| `portaudio` | 19.7.0 | Portable real-time audio I/O library, with its C++ binding, over ALSA and JACK | `42_graphics` |
| `pulseaudio-qt` | 1.9.0 | Qt 6 bindings for the PulseAudio client API, served here by pipewire-pulse | `43_toolkits` |
| `qpwgraph` | 1.1.0 | PipeWire graph editor: every node, port and link as boxes and wires, to connect, disconnect and save as patchbays | `44_apps` |
| `rtaudio` | 6.0.1 | C++ real-time audio I/O classes over ALSA and PulseAudio | `41_system` |
| `shairplay` | 0.9.0.git20180824 | AirPlay (RAOP) audio receiver library — Kodi's AirTunes target | `41_system` |
| `wiremix` | 0.11.0 | PipeWire mixer and routing panel for the terminal | `42_graphics` |
| `wireplumber` | 0.5.21 | PipeWire's session manager — device policy, routing and Bluetooth profiles | `42_graphics` |

### audio-codecs

Audio codecs, containers and tagging, including the Bluetooth audio codecs. 28 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `a52dec` | 0.8.0 | liba52, the ATSC A/52 (AC-3) audio decoder library, and the a52dec tool | `41_system` |
| `audiofile` | 0.3.6 | SGI's audio file library: reads and writes AIFF, WAVE, NeXT/Sun, IRCAM, AVR, CAF and FLAC through one API | `41_system` |
| `codec2` | 1.2.0 | The open low-bitrate speech codec and FreeDV modem library, with freedv_tx and freedv_rx | `41_system` |
| `faad2` | 2.11.4 | MPEG-2 and MPEG-4 AAC decoder: libfaad and the faad command | `41_system` |
| `fdk-aac` | 3.0.0 | Fraunhofer AAC codec, used for AAC over Bluetooth | `41_system` |
| `flac` | 1.5.0 | Free Lossless Audio Codec library and tools | `41_system` |
| `gsm` | 1.0.24 | GSM 06.10 lossy speech codec — libgsm and the toast, untoast and tcat tools | `41_system` |
| `id3lib` | 3.8.3 | ID3v1 and ID3v2 tag library, with the id3tag, id3info, id3convert and id3cp commands | `41_system` |
| `lame` | 4.0 | LAME MP3 encoder | `41_system` |
| `ldacbt` | 2.0.2.6 | Sony LDAC encoder, for the Bluetooth headsets that negotiate it | `41_system` |
| `libfreeaptx` | 0.2.2 | Free aptX and aptX HD codec, for Bluetooth headsets that speak them | `41_system` |
| `libid3tag` | 0.16.4 | ID3 tag reading and writing library | `41_system` |
| `liblc3` | 1.1.3 | Low Complexity Communication Codec, the mandatory codec of Bluetooth LE Audio | `41_system` |
| `libmad` | 0.16.5 | MPEG audio decoder library | `41_system` |
| `libogg` | 1.3.6 | Ogg container library | `41_system` |
| `libopusenc` | 0.3 | The high-level Opus encoder opusenc is built on | `41_system` |
| `libsndfile` | 1.2.2 | Library for reading and writing files containing sampled sound (WAV, AIFF, FLAC, etc.) | `41_system` |
| `libvorbis` | 1.3.7 | Vorbis audio codec | `41_system` |
| `mpg123` | 1.33.7 | MPEG audio decoder — libmpg123, libout123, libsyn123 and the mpg123 and out123 commands | `41_system` |
| `opus` | 1.6.1 | Opus audio codec for voice and music | `41_system` |
| `opus-tools` | 0.2 | Encode, decode and inspect Opus from a prompt | `41_system` |
| `opusfile` | 0.12 | Decode and seek .opus files — the read half opus-tools needs | `41_system` |
| `sbc` | 2.2 | Bluetooth Sub-Band Codec library (mandatory codec for A2DP audio) | `41_system` |
| `speex` | 1.2.1 | Speex speech codec library, with the speexenc and speexdec tools | `41_system` |
| `taglib` | 2.3.2 | Library for reading and editing audio file metadata | `41_system` |
| `twolame` | 0.4.0 | MPEG Audio Layer 2 (MP2) encoder library and command-line encoder | `41_system` |
| `vorbis-tools` | 1.4.3 | oggenc, oggdec, ogginfo and vorbiscomment | `41_system` |
| `wavpack` | 5.9.0 | WavPack hybrid lossless audio codec — library and the wavpack, wvunpack, wvgain and wvtag commands | `41_system` |

### audio-dsp

Audio DSP, resampling, analysis, spatial audio, and the LV2/LADSPA/Vamp plug-in APIs with their RDF
libraries. 31 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aubio` | 0.4.9 | Audio labelling library — onset, pitch, beat and tempo detection | `41_system` |
| `chromaprint` | 1.6.2 | AcoustID audio fingerprinting library and the fpcalc tool | `42_graphics` |
| `iir1` | 1.11.1 | Realtime C++ IIR filter library (Butterworth, Chebyshev, RBJ) | `41_system` |
| `ladspa` | 1.17 | LADSPA audio plugin API header, example plugins and the analyseplugin, applyplugin and listplugins tools | `41_system` |
| `libbs2b` | 3.1.0 | Bauer stereophonic-to-binaural crossfeed library, with the bs2bconvert and bs2bstream commands | `41_system` |
| `libdjinterop` | 0.27.1 | Reads and writes the music library databases of Denon and Numark Engine DJ players | `41_system` |
| `libebur128` | 1.2.6 | EBU R 128 loudness measurement library | `41_system` |
| `libkeyfinder` | 2.2.8 | Musical key detection library — finds the key a recording is in | `41_system` |
| `libmysofa` | 1.3.5 | Reader for AES SOFA files — head-related transfer functions for spatial audio | `41_system` |
| `libsamplerate` | 0.2.2 | Secret Rabbit Code — audio sample rate converter library | `41_system` |
| `libsbsms` | 2.3.0 | Subband sinusoidal modeling time stretch and pitch shift library | `41_system` |
| `libspatialaudio` | 0.4.1 | Ambisonic and object audio rendering to speakers or headphones — the spatial audio behind MLT and VLC | `41_system` |
| `lilv` | 0.28.0 | LV2 plugin host library — discovers, loads and instantiates LV2 plugins | `41_system` |
| `lrdf` | 0.6.1 | RDF metadata library for LADSPA plugins | `41_system` |
| `lsp-plugins` | 1.2.37 | Linux Studio Plugins — equalisers, compressors, limiters, gates and analysers as LV2, LADSPA and CLAP | `42_graphics` |
| `lv2` | 1.18.10 | LV2 audio plugin standard — the specification headers and bundle data | `41_system` |
| `rnnoise` | 0.2 | Recurrent neural network noise suppression for speech, with its trained model | `41_system` |
| `rubberband` | 4.0.0 | Audio time-stretching and pitch-shifting library | `41_system` |
| `serd` | 0.32.10 | Turtle and NTriples RDF reader and writer — what LV2 plugin data is parsed with | `41_system` |
| `sord` | 0.16.22 | In-memory RDF quad store over serd, used by lilv to query LV2 plugin data | `41_system` |
| `soundtouch` | 2.4.1 | Tempo, pitch and playback-rate changer for audio streams | `41_system` |
| `sox` | 14.4.2 | Audio conversion, resampling, filtering and analysis from the command line | `41_system` |
| `soxr` | 0.1.3 | SoX Resampler library — one-dimensional sample-rate conversion | `41_system` |
| `speexdsp` | 1.2.1 | Resampling, echo cancellation and jitter buffering — wireshark decodes RTP with it | `41_system` |
| `sratom` | 0.6.22 | Serialises LV2 atoms to and from RDF | `41_system` |
| `stk` | 5.0.1 | The Synthesis ToolKit — C++ physical-model and signal-processing instruments, with their rawwave samples | `41_system` |
| `suil` | 0.10.26 | Embeds LV2 plugin user interfaces in GTK 3, Qt 6 and X11 hosts | `43_toolkits` |
| `vamp-sdk` | 2.10.0 | Vamp audio analysis plugin SDK, host library and the vamp-simple-host tool | `41_system` |
| `webrtc-audio-processing` | 2.1 | WebRTC's audio processing module — echo cancellation, noise suppression, gain control | `41_system` |
| `zita-convolver` | 4.0.3 | Fast partitioned convolution engine library, for reverbs and impulse responses | `41_system` |
| `zix` | 0.8.2 | C data structures and portability layer under serd, sord and lilv | `41_system` |

### music-libs

Music-format libraries: tracker modules, chip emulation, MIDI, OSC, synthesis and soundfonts. 18
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `adplug` | 2.4 | AdLib/OPL2 sound player library for DOS-era game and tracker music, with the adplugdb database tool | `41_system` |
| `fluidr3-gm-sf3` | 4.7.8 | FluidR3 Mono General MIDI SoundFont, compressed — the default instrument set for fluidsynth and every MIDI player | `41_system` |
| `fluidsynth` | 2.6.3 | SoundFont MIDI synthesiser | `42_graphics` |
| `libbinio` | 1.5 | Binary I/O stream class library, the file layer AdPlug reads through | `41_system` |
| `libgig` | 4.6.1 | Gigasampler, DLS, SoundFont 2 and KORG sample-library file access, with the gigextract and dlsdump tools | `41_system` |
| `libgme` | 0.6.6 | Play video-game console music: NES, SNES, Game Boy, Genesis, PC Engine and more | `41_system` |
| `liblo` | 0.36 | Open Sound Control implementation — OSC messages over UDP and TCP | `41_system` |
| `libmikmod` | 3.3.17 | Tracker module player library — S3M, XM, IT, MOD | `41_system` |
| `libmodplug` | 0.8.9.2 | Play tracker modules: MOD, S3M, XM, IT and more, the ModPlug engine | `41_system` |
| `libmt32emu` | 2.8.6 | Roland MT-32, CM-32L and LAPC-I synthesiser emulation (needs the original control and PCM ROMs) | `41_system` |
| `libmusicbrainz5` | 5.1.0 | MusicBrainz client library — disc IDs to artist, album and track metadata | `41_system` |
| `libopenmpt` | 0.8.10 | Tracker module playback library (MOD, S3M, XM, IT, MPTM and more) and openmpt123 | `41_system` |
| `libresidfp` | 1.3.0 | Cycle-exact MOS 6581/8580 SID chip emulation library, the reSIDfp engine libsidplayfp plays through | `41_system` |
| `libsidplayfp` | 3.1.2 | C64 SID music player library — libsidplayfp and libstilview, playing through reSIDfp | `41_system` |
| `libxmp` | 4.7.4 | Play tracker modules: MOD, S3M, XM, IT and some ninety other formats | `41_system` |
| `portmidi` | 2.0.8 | Portable real-time MIDI input and output library over ALSA sequencer | `41_system` |
| `portsmf` | 239 | Standard MIDI File and Allegro score reader and writer library | `41_system` |
| `rtmidi` | 6.1.0 | C++ real-time MIDI input and output classes over the ALSA sequencer | `41_system` |

### studio

Music production: DAWs, audio editors, trackers, drum machines and notation. 14 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `ardour` | 9.10.0 | Digital audio workstation: multitrack recording, editing, mixing and LV2 plugins (YTK, X11) | `44_apps` |
| `audacity` | 4.0.2 | Multitrack audio editor and recorder — the Qt 6 Audacity 4, with LV2 and Nyquist effects | `44_apps` |
| `ft2-clone` | 2.30 | Fasttracker II clone — the XM tracker, pixel for pixel, on SDL2 | `44_apps` |
| `furnace` | 0.6.8.3 | Chiptune tracker for over fifty sound chips of consoles, computers and arcades | `44_apps` |
| `hydrogen` | 1.2.7 | Pattern-based drum machine and sequencer with sample drum kits | `44_apps` |
| `krecorder` | 26.12.0 | KDE audio recorder — record, list and play back voice clips | `44_apps` |
| `kwave` | 26.12.0 | KDE sound editor — record, cut, filter and convert WAV, FLAC, MP3, Ogg Vorbis and Opus | `44_apps` |
| `lmms` | 1.2.2 | Pattern-based music production: sequencer, synthesizers, samples and LADSPA effects (Qt 5) | `44_apps` |
| `milkytracker` | 1.06 | Fast Tracker II–style music tracker for XM and MOD files, on SDL2 | `44_apps` |
| `mixxx` | 2.6.1 | DJ mixing — decks with beat sync, key detection, effects, controllers, recording and live broadcast | `44_apps` |
| `musescore` | 4.7.7 | MuseScore Studio — music notation: write, play back, print and export scores, with the MS Basic soundfont | `44_apps` |
| `pt2-clone` | 1.94 | ProTracker 2 clone — the Amiga MOD tracker, pixel for pixel, on SDL2 | `44_apps` |
| `schismtracker` | 20261102 | Impulse Tracker clone — compose and play IT, S3M, XM and MOD music, on SDL3 | `44_apps` |
| `tenacity` | 1.3.5 | Multitrack audio editor on wxWidgets — the Audacity 3 lineage with the network code removed | `44_apps` |

### music-players

Music players, library managers and taggers. 15 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `audacious` | 4.6.2 | Playlist-oriented music player — Qt 6 interface, MPRIS on the session bus | `43_toolkits` |
| `audacious-plugins` | 4.6.2 | Audacious decoders, outputs, effects and the Qt interface — without them the player opens no window and plays nothing | `44_apps` |
| `audiotube` | 26.12.0 | YouTube Music client — search, stream and keep a library through ytmusicapi and yt-dlp | `44_apps` |
| `cmus` | 2.13.0 | Console music player with a library view | `44_apps` |
| `elisa` | 26.12.0 | KDE music player — a local music collection, played through Dragon Media Backend | `44_apps` |
| `juk` | 26.12.0 | Jukebox and music manager — a tagged collection, playlists, a tag editor and file renamer | `44_apps` |
| `kasts` | 26.12.0 | Podcast player — subscriptions, an episode queue, downloads and chapters, on Kirigami | `44_apps` |
| `kid3` | 3.10.2 | Audio tag editor — MP3, FLAC, Ogg, Opus, MP4 and more, with online lookup and a kid3-cli command | `44_apps` |
| `mpd` | 0.25 | Music Player Daemon — plays music for separate client programs | `42_graphics` |
| `picard` | 3.0.5 | Tag and rename music files from the MusicBrainz database | `44_apps` |
| `rhythmbox` | 3.5.1 | GNOME music player and library organiser | `44_apps` |
| `rmpc` | 0.11.0 | An MPD client drawn in ratatui, with album art in the terminal | `44_apps` |
| `shortwave` | 5.1.0 | Internet radio player with a station directory and recording (GTK 4, libadwaita) | `44_apps` |
| `strawberry` | 1.2.31 | Music player and collection organiser — tags, playlists, loudness normalisation, CD and MTP devices | `44_apps` |
| `termusic` | 0.13.2 | A terminal music player drawn in ratatui, with its own playback daemon | `41_system` |

### video-libs

Video codecs, containers, subtitles, disc playback and effects libraries. 24 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `dav1d` | 1.5.5 | AV1 cross-platform decoder | `41_system` |
| `ffms2` | 5.0 | FFmpegSource — open a video through FFmpeg and read any frame by its number, with the ffmsindex tool | `42_graphics` |
| `frei0r-plugins` | 3.7.1 | frei0r video effect plugins and their plugin API | `42_graphics` |
| `gavl` | 1.4.0 | Gmerlin audio and video library — colourspace, scaling and sample-format conversion for frei0r's plugins | `41_system` |
| `libass` | 0.17.5 | SSA/ASS subtitle renderer — what lets ffmpeg burn subtitles in | `42_graphics` |
| `libbluray` | 1.5.0 | Blu-ray playlists and titles — mpv's bd:// and ffmpeg's bluray: protocol | `41_system` |
| `libde265` | 1.1.3 | HEVC decoder — libheif's decode half | `41_system` |
| `libdovi` | 3.4.0 | C API of dovi_tool's dolby_vision crate: parse, convert and write Dolby Vision RPU metadata | `41_system` |
| `libdvbpsi` | 1.3.3 | MPEG-TS PSI/SI table decoder — VLC's transport-stream and DVB demuxing | `41_system` |
| `libdvdcss` | 1.6.0 | Reads a CSS-encrypted DVD-Video disc, for libdvdread and every DVD player above it | `41_system` |
| `libdvdnav` | 7.0.0 | DVD-Video navigation — mpv's dvd:// and GStreamer's rsndvdbin, whose menus it drives | `41_system` |
| `libdvdread` | 7.1.1 | Reads the file system and title structure of a DVD-Video disc | `41_system` |
| `libebml` | 1.4.7 | EBML container library — the layer under libmatroska | `41_system` |
| `libmatroska` | 1.7.2 | Matroska and WebM container library — VLC's and MKVToolNix's .mkv reader | `41_system` |
| `libmpeg2` | 0.5.1 | MPEG-1 and MPEG-2 video stream decoder library | `41_system` |
| `libtheora` | 1.2.0 | The Theora video codec, the one in Ogg video files | `41_system` |
| `libudfread` | 1.2.0 | Reads the UDF file system of a Blu-ray disc or image | `41_system` |
| `libvpx` | 1.17.0 | VP8 and VP9 codecs — BSD, so this one does not relicense ffmpeg | `41_system` |
| `movit` | 1.7.2 | High-quality GPU video filters on OpenGL — the GLSL effect chain MLT's movit module drives | `42_graphics` |
| `openh264` | 2.7.0 | Cisco's H.264 baseline encoder and decoder, compiled from source | `41_system` |
| `svt-av1` | 4.3.0 | Scalable AV1 encoder | `41_system` |
| `vidstab` | 1.1.2 | Video stabilisation library, used by ffmpeg and MLT | `41_system` |
| `x264` | 20250608.1624 | H.264 encoder — GPL-2+, and it relicenses the ffmpeg that links it | `41_system` |
| `x265` | 4.2 | HEVC encoder — GPL-2+ | `41_system` |

### media-frameworks

Multimedia frameworks, capture, and media inspection. 19 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `ffmpeg` | 9.1 | Record, convert and stream audio and video | `42_graphics` |
| `gst-libav` | 1.28.9 | GStreamer FFmpeg-based codec plugins | `42_graphics` |
| `gst-plugin-gtk4` | 0.15.2 | GStreamer video sink that draws into a GTK 4 widget | `43_toolkits` |
| `gst-plugins-bad` | 1.28.9 | GStreamer "bad" plugin set (less mature plugins) | `43_toolkits` |
| `gst-plugins-base` | 1.28.9 | GStreamer base plugin set (provides gstreamer-pbutils, audio/video conversion, file I/O) | `42_graphics` |
| `gst-plugins-good` | 1.28.9 | GStreamer "good" plugin set (well-maintained LGPL plugins) | `43_toolkits` |
| `gst-plugins-ugly` | 1.28.9 | GStreamer "ugly" plugin set (patent/license-encumbered codecs) | `42_graphics` |
| `gstreamer` | 1.28.9 | GStreamer streaming media framework — core library | `42_graphics` |
| `libcamera` | 0.8.0 | Camera stack that puts ISP pipelines and sensor control behind one API | `42_graphics` |
| `libmediainfo` | 26.10 | Media file inspection library — codec, profile, bit depth and every track | `41_system` |
| `libzen` | 0.4.41 | ZenLib, the portability layer libmediainfo is written on | `41_system` |
| `mediainfo` | 26.10 | The command line over libmediainfo | `41_system` |
| `mlt` | 7.42.0 | MLT multimedia framework: the video editing engine under Kdenlive and Shotcut | `43_toolkits` |
| `opentimelineio` | 0.18.1 | OpenTimelineIO: interchange format and C++ API for editorial timelines | `41_system` |
| `orc` | 0.4.44 | Oil Runtime Compiler — JIT for the SIMD inner loops of GStreamer's plugins | `41_system` |
| `qv4l2` | 1.32.0 | qv4l2 and qvidcap — Qt 6 test benches for Video4Linux devices: every control, format and stream, and a capture viewer | `44_apps` |
| `totem-pl-parser` | 3.26.7 | Playlist parser library — m3u, pls, xspf and podcast feeds | `41_system` |
| `v4l-utils` | 1.32.0 | Video4Linux userspace — libv4l2 and libv4lconvert, libdvbv5, v4l2-ctl, media-ctl, ir-keytable, cec-ctl | `41_system` |
| `v4l2loopback-utils` | 0.15.4 | v4l2loopback-ctl — add, list and remove the virtual video devices of the v4l2loopback module | `41_system` |

### video-players

Video players and media centres, and their front-end add-ons. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `celluloid` | 0.30 | GTK 4 video player over libmpv | `44_apps` |
| `dragon` | 26.12.0 | Dragon Player — a simple video player for files, discs and streams | `44_apps` |
| `haruna` | 1.9.1 | Haruna: a Qt 6 and Kirigami video player over libmpv | `44_apps` |
| `jellyfin-desktop` | 2.0.0 | Jellyfin Desktop: client for a Jellyfin home media server, playing its films, series and music through mpv | `44_apps` |
| `kodi` | 21.3 | Ten-foot media centre for local and network video, music and pictures, with add-ons | `44_apps` |
| `mpv` | 0.42.0 | Command-line media player for Wayland, with no toolkit | `42_graphics` |
| `mpv-mpris` | 1.3 | Puts mpv on the session bus, so the media keys and the panel reach it | `44_apps` |
| `plasmatube` | 26.12.0 | Video client — watch YouTube through Invidious or Piped, and PeerTube, played by mpv | `44_apps` |
| `smplayer` | 26.8.29 | Qt front end for mpv that remembers where every file stopped | `44_apps` |
| `telly-skout` | 26.12.0 | TV guide — programme listings by channel from TV Spielfilm or any XMLTV source | `44_apps` |
| `uosc` | 5.13.0 | Minimalist, proximity-based on-screen controls, menus and playlist for mpv | `44_apps` |
| `vlc` | 3.0.24 | VLC media player 3 with its Qt 5 interface — plays files, discs, devices and streams | `43_toolkits` |

### video-tools

Video editing, transcoding, muxing, recording, streaming and webcam apps. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `avidemux` | 2.8.1 | Qt 6 video cutter, filter and encoder | `44_apps` |
| `blind` | 1.1 | Video editing as a pipeline of small programs over raw frames | `44_apps` |
| `handbrake` | 1.11.2 | HandBrake video transcoder: the GTK 4 application and HandBrakeCLI | `44_apps` |
| `kamoso` | 26.12.0 | KDE webcam booth — take pictures and record videos from a camera | `44_apps` |
| `kdenlive` | 26.12.0 | Kdenlive: the KDE multi-track video editor, on MLT | `44_apps` |
| `media-downloader` | 5.6.9 | Window over yt-dlp and other downloaders, with playlists and batches (Qt 6) | `44_apps` |
| `mkvtoolnix` | 104.0 | MKVToolNix: create, split, edit and inspect Matroska files, with the Qt 6 GUI | `44_apps` |
| `obs-studio` | 33.0.3 | OBS Studio: screen recording and live streaming, with PipeWire screen capture on Wayland | `44_apps` |
| `plasma-camera` | 26.12.0 | Camera app — photos and video from libcamera devices such as laptop webcams | `44_apps` |
| `shotcut` | 26.11.15 | Shotcut: a Qt 6 video editor on MLT, with no KDE Frameworks | `44_apps` |
| `subtitlecomposer` | 0.8.2 | Subtitle editor with a video preview, a waveform to time lines against, and error checks | `44_apps` |
| `yt-dlp` | 2026.12.06 | Download video and audio from YouTube and thousands of other sites | `41_system` |

### game-libs

Game engines and game-development libraries, SDL in all versions, and shared game libraries. 21
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `enet` | 1.3.18 | Reliable UDP networking for games | `41_system` |
| `gamemode` | 1.8.2 | Feral GameMode — a per-user daemon that sets the CPU governor and I/O priority while a game runs | `41_system` |
| `glm` | 1.0.3 | OpenGL Mathematics: header-only C++ vectors and matrices in GLSL's terms | `41_system` |
| `godot` | 4.8 | Godot — makes 2D and 3D games: an engine and its editor, with the templates a finished game is exported with | `42_graphics` |
| `libkdegames` | 26.12.0 | Common code, card decks and sound for the KDE games | `43_toolkits` |
| `libkmahjongg` | 26.12.0 | Tile sets, backgrounds and the rendering code shared by the KDE Mahjongg games | `43_toolkits` |
| `love` | 11.5 | Lua 2D game framework, and the runtime that opens a .love game | `42_graphics` |
| `mangohud` | 0.8.4 | MangoHud — a Vulkan and OpenGL overlay showing frame rate, frame times and CPU and GPU load | `42_graphics` |
| `physfs` | 3.2.0 | Read game data from directories and ZIP, 7z, WAD, GRP and other archives as one tree | `41_system` |
| `sdl12-compat` | 1.2.78 | The SDL 1.2 library, headers and build files, answering every SDL 1.2 call through SDL2 | `42_graphics` |
| `sdl2-compat` | 2.32.74 | The SDL2 library, headers and build files, answering every SDL2 call through SDL3 | `42_graphics` |
| `sdl2-gfx` | 1.0.4 | Lines, circles, polygons, rotation, zoom and a frame limiter for SDL2 programs | `42_graphics` |
| `sdl2-image` | 2.8.12 | Load PNG, JPEG, WebP, AVIF, JPEG XL, TIFF, SVG and older formats into SDL2 surfaces | `42_graphics` |
| `sdl2-mixer` | 2.8.2 | Play music and sound effects from SDL2 programs: Ogg, Opus, FLAC, MP3, WavPack, MOD, MIDI and chiptunes | `42_graphics` |
| `sdl2-net` | 2.4.0 | Portable TCP and UDP sockets for SDL2 programs | `42_graphics` |
| `sdl2-pango` | 2.1.5 | Draw Pango-laid-out text into SDL2 surfaces | `42_graphics` |
| `sdl2-ttf` | 2.24.0 | Render TrueType and OpenType text into SDL2 surfaces, shaped by HarfBuzz | `42_graphics` |
| `sdl3` | 3.4.20 | Simple DirectMedia Layer 3 — windows, audio and input; SDL2 programs reach it through sdl2-compat | `42_graphics` |
| `sdl3-image` | 3.4.10 | Load PNG, JPEG, WebP, AVIF, JPEG XL, TIFF, SVG and animated formats into SDL3 surfaces | `42_graphics` |
| `sdl3-mixer` | 3.2.4 | Play music and sound effects from SDL3 programs: Ogg, Opus, FLAC, MP3, WavPack, MOD, MIDI and chiptunes | `42_graphics` |
| `sdl3-ttf` | 3.2.2 | Render TrueType and OpenType text into SDL3 surfaces and GPU text, shaped by HarfBuzz | `42_graphics` |

### games-action

Action, arcade, racing, platform and sandbox games. 13 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `bomber` | 26.12.0 | Arcade game: bomb the city flat before the plane comes down on the buildings | `44_apps` |
| `ddnet` | 20.2.1 | DDraceNetwork — the cooperative Teeworlds racing game, its client, server and map tools | `44_apps` |
| `granatier` | 26.12.0 | Bomberman-style arcade game: blast the other players out of the arena | `44_apps` |
| `ksnakeduel` | 26.12.0 | Light-cycle duel: make the other snake crash first, against the computer or a second player | `44_apps` |
| `kspaceduel` | 26.12.0 | Two satellites duel around a sun, with gravity, energy and bullets | `44_apps` |
| `luanti` | 5.18.1 | Voxel game engine, with Minetest Game for offline play | `44_apps` |
| `moon-buggy` | 1.1.0 | Drive a buggy across the moon, jumping craters and shooting meteors | `41_system` |
| `neverball` | 1.6.0 | Neverball and Neverputt — tilt the floor to roll a ball through 3D obstacle courses, and minigolf on the same engine | `44_apps` |
| `powder-toy` | 100.1.400 | The Powder Toy — a falling-sand physics sandbox of air pressure, heat, gravity and electronics, with local saves | `44_apps` |
| `srb2` | 2.2.15 | Sonic Robo Blast 2 — a 3D Sonic fan game on a heavily modified Doom Legacy engine, with its game data | `44_apps` |
| `stk-assets` | 1.5 | SuperTuxKart game data — karts, tracks, arenas, music, sounds, models and textures | `41_system` |
| `supertux` | 0.7.0.1 | Classic 2D side-scrolling platformer with Tux, with a level editor | `44_apps` |
| `supertuxkart` | 1.5 | 3D kart racing with story mode, grand prix, battles and soccer | `44_apps` |

### games-shooter

First-person shooters, Doom and Quake engines, and their data. 11 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `chocolate-doom` | 3.1.1 | Doom engine faithful to the DOS original — Doom, Heretic, Hexen and Strife | `44_apps` |
| `crispy-doom` | 7.2 | Limit-removing Doom engine — Chocolate Doom with higher resolution and quality-of-life fixes | `44_apps` |
| `deutex` | 5.2.3 | Doom WAD composer and decomposer — builds an IWAD from lumps, PNGs and sounds | `41_system` |
| `dsda-doom` | 0.30.2 | Speedrunning Doom engine from the PrBoom+ line — Boom, MBF21, UMAPINFO, OpenGL renderer | `44_apps` |
| `freedoom` | 0.13.0 | Free game data for Doom engines — Phase 1, Phase 2 and FreeDM IWADs built from their lumps | `42_graphics` |
| `ioquake3` | 1.36.20260917 | Quake III Arena engine — the maintained id Tech 3 with SDL, OpenAL, VoIP and current renderers | `44_apps` |
| `ironwail` | 0.8.2 | Quake engine from the QuakeSpasm line, with an OpenGL renderer that keeps the original look | `44_apps` |
| `sauerbraten` | 2020.12.29 | Cube 2 engine shooter with in-game co-operative map editing, and its data | `44_apps` |
| `xonotic` | 0.8.6 | Arena first-person shooter on the DarkPlaces engine: SDL client and dedicated server | `44_apps` |
| `xonotic-data` | 0.8.6 | Xonotic's game data — maps, models, textures, sounds and music, about 1.2 GB | `41_system` |
| `yamagi-quake2` | 8.70 | Quake II engine kept faithful to the original — OpenGL 1.4, 3.2, GLES3 and software renderers | `44_apps` |

### games-strategy

Strategy, simulation and space-trading games, and their data. 13 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `endless-sky` | 0.11.4 | 2D space trading, exploration and combat in the spirit of Escape Velocity | `44_apps` |
| `fheroes2` | 1.1.18 | Heroes of Might and Magic II engine, for a player's own copy of the game data | `44_apps` |
| `freeciv` | 3.2.7 | Turn-based empire-building strategy in the Civilization tradition, SDL2 client and server | `44_apps` |
| `ksirk` | 26.12.0 | World-domination strategy game in the style of Risk, with a skin editor | `44_apps` |
| `openrct2` | 0.5.7 | RollerCoaster Tycoon 2 engine, for a player's own copy of the RCT2 or RCT Classic data | `44_apps` |
| `openttd` | 15.3 | Transport Tycoon Deluxe engine — build rail, road, air and sea networks | `44_apps` |
| `openttd-opengfx` | 8.0 | OpenGFX: the free graphics base set for OpenTTD | `41_system` |
| `openttd-openmsx` | 0.4.2 | OpenMSX: the free music base set for OpenTTD | `41_system` |
| `openttd-opensfx` | 1.0.3 | OpenSFX: the free sound base set for OpenTTD | `41_system` |
| `pioneer` | 20260907 | Open-ended space trading and combat across a procedurally generated Milky Way, with Newtonian flight | `44_apps` |
| `warzone2100` | 4.7.0 | Post-apocalyptic real-time strategy with campaigns, skirmish and a research tree | `44_apps` |
| `wesnoth` | 1.18.8 | Turn-based fantasy strategy with campaigns, skirmishes and a map editor | `44_apps` |
| `widelands` | 1.3.1 | Real-time strategy about building an economy and its roads, in the line of The Settlers II | `44_apps` |

### games-rpg

RPGs, roguelikes and interactive fiction. 8 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `brogue-ce` | 1.16 | Brogue Community Edition — a roguelike of 26 dungeon levels, drawn in SDL2 tiles or glyphs | `44_apps` |
| `cataclysm-dda` | 0.I.1 | Cataclysm: Dark Days Ahead — turn-based survival in a procedurally generated post-apocalyptic world, in its tiles build | `44_apps` |
| `crawl-tiles` | 0.34.1 | Dungeon Crawl Stone Soup — the open-ended roguelike of the Orb of Zot, in its graphical tiles build | `44_apps` |
| `devilutionx` | 1.5.5 | Diablo and Hellfire engine, for a player's own copy of the game data | `44_apps` |
| `flare-engine` | 1.15 | Engine of the Flare isometric action RPG, run by the game data of flare-game or any other mod | `42_graphics` |
| `flare-game` | 1.15 | Flare: Empyrean Campaign — the art, music, maps and story that make the FLARE engine a game | `44_apps` |
| `frotz` | 2.55 | Z-machine interpreter — Infocom-era interactive fiction in a terminal | `41_system` |
| `nethack` | 5.0.0 | Roguelike dungeon game in characters, with saves under the player's own home | `41_system` |

### games-board

Board, card, puzzle, chess and classic small games, whatever toolkit or desktop project they come
from. 48 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aisleriot` | 3.22.35 | Over eighty solitaire card games, each written in Scheme | `44_apps` |
| `black-hole-solver` | 1.14.0 | Solver for the Black Hole, All in a Row and Golf patience games | `41_system` |
| `bovo` | 26.12.0 | Gomoku: five in a row against the computer on a pen-and-paper board | `44_apps` |
| `bsd-games` | 2.17 | Three of the BSD games — Colossal Cave, tetris and worm | `41_system` |
| `chess-tui` | 2.9.0 | Chess in a terminal, against Stockfish or a second player | `41_system` |
| `freecell-solver` | 6.16.0 | Solver for Freecell, Simple Simon and related patience games, as a library and a command | `41_system` |
| `gnome-mahjongg` | 51.2 | Match pairs of mahjong tiles until the board is clear | `44_apps` |
| `gnome-mines` | 50.0 | Clear hidden mines from a minefield | `44_apps` |
| `gnome-sudoku` | 51.0.1 | Sudoku, the number-grid puzzle, generated at four difficulties | `44_apps` |
| `gnugo` | 3.8 | GNU Go — a Go engine that plays over GTP, and the opponent for KDE's Kigo | `41_system` |
| `kajongg` | 26.12.0 | Classical four-player Mah Jongg, with computer players and a game server | `44_apps` |
| `kapman` | 26.12.0 | Pac-Man clone: eat every pill in the maze while the ghosts hunt you | `44_apps` |
| `katomic` | 26.12.0 | Slide atoms into place to build the molecule | `44_apps` |
| `kblackbox` | 26.12.0 | Black Box logic game: find the hidden balls by firing laser rays into the box | `44_apps` |
| `kblocks` | 26.12.0 | The falling-blocks game, against the clock or a computer player | `44_apps` |
| `kbounce` | 26.12.0 | Fence off the field while the balls bounce around it | `44_apps` |
| `kbreakout` | 26.12.0 | Breakout: keep the ball in play with the paddle and break every brick | `44_apps` |
| `kdiamond` | 26.12.0 | Match three: swap neighbouring diamonds into lines of three or more | `44_apps` |
| `kdominate` | 26.12.0 | Ataxx-style tactics: spread across the board and convert your opponent's pieces | `44_apps` |
| `kfourinline` | 26.12.0 | Four in a row against the computer, or against another player over the network | `44_apps` |
| `kgoldrunner` | 26.12.0 | Lode Runner-style puzzle: collect the gold, dig traps and dodge the enemies | `44_apps` |
| `kigo` | 26.12.0 | Go board game, played against GNU Go or any engine that speaks GTP | `44_apps` |
| `killbots` | 26.12.0 | Turn-based robot evasion: lure the killer robots into wrecking each other | `44_apps` |
| `kiriki` | 26.12.0 | Yahtzee-style dice game for up to six players, human or computer | `44_apps` |
| `kjumpingcube` | 26.12.0 | Territory dice game: grow your cubes until they jump and take their neighbours | `44_apps` |
| `klickety` | 26.12.0 | SameGame-style puzzle: clear the board by removing groups of same-coloured blocks | `44_apps` |
| `klines` | 26.12.0 | Color Lines: line up five balls of one colour before the board fills | `44_apps` |
| `kmahjongg` | 26.12.0 | Mahjong solitaire: clear the board by matching pairs of free tiles | `44_apps` |
| `kmines` | 26.12.0 | The classic minesweeper, on a themed board | `44_apps` |
| `knavalbattle` | 26.12.0 | Battleship: sink the hidden fleet, against the computer or over the network | `44_apps` |
| `knetwalk` | 26.12.0 | Turn the cable pieces until every terminal is connected to the server | `44_apps` |
| `knights` | 26.12.0 | Chess board for local engines, two players at one desk or the Free Internet Chess Server | `44_apps` |
| `kolf` | 26.12.0 | Miniature golf on top-down courses, with a course editor | `44_apps` |
| `kollision` | 26.12.0 | Steer a ball clear of the others bouncing around the field | `44_apps` |
| `konquest` | 26.12.0 | Conquer the galaxy by sending fleets of ships between planets | `44_apps` |
| `kpat` | 26.12.0 | KPatience — fourteen solitaire card games, with a solver for each deal | `44_apps` |
| `kreversi` | 26.12.0 | Reversi against the computer or a second player | `44_apps` |
| `kshisen` | 26.12.0 | Shisen-Sho: clear the board by joining pairs of tiles with a path of at most two turns | `44_apps` |
| `ksquares` | 26.12.0 | Dots and Boxes: draw lines and complete squares, against the computer or friends | `44_apps` |
| `ksudoku` | 26.12.0 | Sudoku, jigsaw, killer and 3-D Roxdoku puzzles, generated and solved | `44_apps` |
| `ktuberling` | 26.12.0 | Potato Guy: a picture-stamping game for children, with sounds and several playgrounds | `44_apps` |
| `kubrick` | 26.12.0 | Rubik's Cube puzzles in 3D, in several sizes and shapes, with solving demos | `44_apps` |
| `lskat` | 26.12.0 | Lieutenant Skat: a card game for two, from the Skat family | `44_apps` |
| `palapeli` | 26.12.0 | Jigsaw puzzles cut from any picture, with pieces moved freely on an open table | `44_apps` |
| `picmi` | 26.12.0 | Nonograms: reveal the hidden picture from the number clues | `44_apps` |
| `qqwing` | 1.3.4 | Sudoku generator and solver, as a C++ library and a command | `41_system` |
| `skladnik` | 26.12.0 | Sokoban: push every gem into the store room | `44_apps` |
| `stockfish` | 19 | UCI chess engine, with its evaluation network built in | `41_system` |

### emulators

Standalone emulators of computers and consoles, and compatibility layers. 19 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `amiberry` | 8.5.0 | Amiga emulator from the A500 to the A4000 and CD32, with WHDLoad booting and the AROS ROMs | `44_apps` |
| `dosbox-staging` | 0.83.1 | DOS PC emulator for games and old software | `44_apps` |
| `dosbox-x` | 2026.10.01 | x86 PC emulator for DOS, Windows 3.x/9x, PC-98 and PCjr/Tandy software | `44_apps` |
| `fuse-emulator` | 1.10.2 | The Free Unix Spectrum Emulator: ZX Spectrum 16K to +3, Pentagon and Timex, with its ROMs | `44_apps` |
| `hatari` | 2.6.1 | Atari ST, STE, TT and Falcon emulator, with the Hatari UI configuration front end | `44_apps` |
| `libretro-mgba` | 0.10.5 | mGBA as a libretro core — Game Boy Advance, Game Boy and Game Boy Color in RetroArch | `41_system` |
| `libspectrum` | 1.9.0 | ZX Spectrum emulator file formats — snapshots, tapes, disks and RZX recordings | `41_system` |
| `mednafen` | 1.32.1 | Command-line multi-system emulator: NES, SNES, Game Boy, GBA, Mega Drive, PC Engine, PlayStation, Saturn and more | `44_apps` |
| `mgba` | 0.10.5 | Game Boy Advance, Game Boy and Game Boy Color emulator, SDL front end | `44_apps` |
| `mupen64plus` | 2.6.0 | Nintendo 64 emulator: core, console front end, SDL audio and input, HLE RSP, Rice and Glide64mk2 video | `44_apps` |
| `openmsx` | 22.0 | MSX home computer emulator with C-BIOS, a built-in debugger and GUI | `44_apps` |
| `ppsspp` | 1.20.4 | PlayStation Portable emulator, OpenGL and Vulkan, drawn through SDL | `44_apps` |
| `scummvm` | 2026.4.0 | Runs classic point-and-click adventure and role-playing games from their original data files | `44_apps` |
| `stella` | 7.0c | Atari 2600 VCS emulator with a built-in debugger | `44_apps` |
| `vice` | 3.10 | Commodore 64, 128, VIC-20, PET, Plus/4 and CBM-II emulators, with their ROMs | `44_apps` |
| `wine` | 11.0 | Runs Windows programs on Linux, 64- and 32-bit, on Wayland or X11 | `44_apps` |
| `wine-gecko` | 2.47.4 | The HTML engine Wine's MSHTML uses, 32- and 64-bit, as upstream builds it | `41_system` |
| `wine-mono` | 10.4.1 | The .NET Framework runtime Wine installs into a prefix, as upstream builds it | `41_system` |
| `winetricks` | 20260125 | Winetricks — installs runtimes, fonts and settings into a Wine prefix to make Windows programs run | `41_system` |

### libretro

RetroArch, its assets, databases and libretro cores. 12 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `libretro-beetle-psx` | 20260927 | Beetle PSX as libretro cores — Mednafen's PlayStation emulator, software and OpenGL/Vulkan renderers | `44_apps` |
| `libretro-core-info` | 1.22.2 | libretro core info files — what each core is called, which files it opens and which firmware it wants | `41_system` |
| `libretro-database` | 1.22.1 | libretro game databases — the checksums RetroArch's scanner names a game by, and the cursors that query them | `41_system` |
| `libretro-gambatte` | 20260821 | Gambatte as a libretro core — an accuracy-first Game Boy and Game Boy Color emulator | `41_system` |
| `libretro-genesis-plus-gx` | 20260912 | Genesis Plus GX as a libretro core — Mega Drive, Mega-CD, Master System and Game Gear (non-commercial licence) | `41_system` |
| `libretro-melonds` | 20260719 | melonDS as a libretro core — Nintendo DS emulator | `44_apps` |
| `libretro-mupen64plus-next` | 20260912 | Mupen64Plus-Next as a libretro core — Nintendo 64 emulator with the GLideN64 renderer | `44_apps` |
| `libretro-nestopia` | 20260925 | Nestopia UE as a libretro core — Nintendo Entertainment System and Famicom Disk System emulator | `41_system` |
| `libretro-snes9x` | 1.63 | Snes9x as a libretro core — Super Nintendo emulator (non-commercial licence) | `41_system` |
| `retroarch` | 1.22.2 | The libretro frontend: one window, one menu and one set of controls for every emulator core | `44_apps` |
| `retroarch-assets` | 1.22.0 | RetroArch menu artwork — the XMB, Ozone, RGUI and GLUI themes, their icons, fonts and sounds | `41_system` |
| `retroarch-joypad-autoconfig` | 1.22.0 | RetroArch controller profiles — a game pad is mapped the moment it is plugged in | `41_system` |

### education

Learning software, offline encyclopedias and reference dictionaries. 29 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `artikulate` | 26.12.0 | KDE pronunciation trainer — record yourself and compare with native speakers | `44_apps` |
| `blinken` | 26.12.0 | KDE memory game — repeat ever longer sequences of lights and sounds | `44_apps` |
| `gcompris` | 26.2 | Educational activities for children aged 2 to 10 — reading, counting, science, games and art | `44_apps` |
| `goldendict-ng` | 26.11.1 | Dictionary lookup — StarDict, DSL, MDict, ZIM, Babylon and hunspell morphology, offline | `44_apps` |
| `kalm` | 26.12.0 | Breathing exercises — guided techniques with an animated pace to follow | `44_apps` |
| `kalzium` | 26.12.0 | KDE periodic table of the elements — properties, isotopes, spectra and a molar mass calculator | `44_apps` |
| `kanagram` | 26.12.0 | KDE anagram game — unscramble words from KVTML vocabulary lists, with spoken hints | `44_apps` |
| `kbruch` | 26.12.0 | KDE fraction trainer — exercises on fractions, ratios, percentages and factorisation | `44_apps` |
| `kdeedu-data` | 26.12.0 | KDE Education shared data — KVTML vocabulary lists and icons for the education apps | `43_toolkits` |
| `kgeography` | 26.12.0 | KDE geography trainer — maps, capitals and flags of countries and regions, as quizzes | `44_apps` |
| `khangman` | 26.12.0 | KDE hangman game — guess words from KVTML vocabulary lists in many languages | `44_apps` |
| `kiten` | 26.12.0 | KDE Japanese reference — EDICT and KANJIDIC dictionary, kanji browser and radical search | `44_apps` |
| `kiwix-desktop` | 2.5.1 | Offline reader for ZIM libraries such as Wikipedia, with search, tabs and a reading list | `44_apps` |
| `kiwix-tools` | 3.8.2 | kiwix-serve, kiwix-manage and kiwix-search over ZIM archives | `41_system` |
| `klettres` | 26.12.0 | KDE alphabet trainer — letters and syllables spoken aloud, in 22 languages | `44_apps` |
| `kolibri` | 0.19.5 | Offline learning platform — courses, lessons and quizzes from content channels, served on the LAN | `41_system` |
| `ktouch` | 26.12.0 | KDE touch typing tutor — graded courses, keyboard layouts and progress statistics | `44_apps` |
| `kturtle` | 26.12.0 | KDE educational programming environment — steer a turtle with TurtleScript and learn to program | `44_apps` |
| `kwordquiz` | 26.12.0 | KDE flashcard trainer — flashcards, multiple choice and question-and-answer quizzes on KVTML decks | `44_apps` |
| `libkeduvocdocument` | 26.12.0 | KDE vocabulary document library — reads and writes the KVTML files of Parley and KWordQuiz | `43_toolkits` |
| `libkiwix` | 14.2.1 | The library under kiwix-serve and kiwix-desktop that searches and serves ZIM archives | `41_system` |
| `libzim` | 9.8.2 | Library that reads and writes ZIM archives, the format offline Wikipedia ships in | `41_system` |
| `minuet` | 26.12.0 | KDE ear trainer — intervals, chords, scales and rhythm, played through FluidSynth | `44_apps` |
| `openboard` | 1.7.7 | OpenBoard: an interactive whiteboard for teaching, with pages, PDF annotation and a second-screen view | `44_apps` |
| `parley` | 26.12.0 | KDE vocabulary trainer — spaced repetition over KVTML word lists, with themes and HTML export | `44_apps` |
| `rocs` | 26.12.0 | KDE graph theory IDE — draw graphs and run algorithms on them in JavaScript | `44_apps` |
| `sdcv` | 0.5.5 | Look a word up in a StarDict dictionary, offline | `41_system` |
| `step` | 26.12.0 | KDE physics simulator — mechanics, springs, gases and charged particles | `44_apps` |
| `tuxpaint` | 0.9.35 | Drawing program for children — brushes, stamps, shapes, text and magic tools | `44_apps` |

### office

Office suites, word processors, spreadsheets, presentations, accounting and finance, and
office-format import libraries. 33 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `abiword` | 3.0.8 | AbiWord word processor — reads and writes Word, OpenDocument, RTF and HTML | `44_apps` |
| `alkimia` | 8.2.1 | Library for exact money values and online price quotes, used by KMyMoney | `43_toolkits` |
| `aqbanking` | 6.9.2 | Online banking library and command-line tools — FinTS/HBCI, OFX Direct Connect and bank file formats | `43_toolkits` |
| `calligra` | 26.12.0 | Office suite — Words, Sheets, Stage and Karbon on OpenDocument, with import filters | `44_apps` |
| `calligraplan` | 4.0.1 | Project planner — tasks, resources, costs, Gantt charts and portfolios | `44_apps` |
| `freexl` | 2.0.0 | Reads Excel .xls, .xlsx and LibreOffice .ods sheets, for SpatiaLite and GDAL | `41_system` |
| `gnucash` | 5.17 | Double-entry accounting — personal and small-business books, invoices, reports | `44_apps` |
| `gnumeric` | 1.12.62 | GNOME spreadsheet — accurate statistics, and reads Excel, OpenDocument and Lotus files | `44_apps` |
| `goffice` | 0.10.62 | GLib/GTK office library — charts, formats and canvas shared by Gnumeric and AbiWord | `43_toolkits` |
| `gwenhywfar` | 5.14.6 | Helper library under AqBanking — TLS networking, crypto tokens, settings files and dialogs for Qt and GTK | `43_toolkits` |
| `homebank` | 5.10.4 | Personal finance manager — accounts, budgets, reports, QIF, CSV and OFX import | `44_apps` |
| `kmymoney` | 5.2.2 | Personal finance manager — accounts, budgets, investments and reports, with online banking over FinTS and OFX | `44_apps` |
| `ledger` | 3.4.1 | Double-entry accounting over a plain-text journal | `44_apps` |
| `libcdr` | 0.1.9 | CorelDRAW file import library | `41_system` |
| `libetonyek` | 0.1.15 | Import filter library and conversion tools for Apple Keynote, Pages and Numbers documents | `41_system` |
| `libgsf` | 1.14.61 | GNOME Structured File library — OLE2, ZIP and ODF containers for office formats | `41_system` |
| `libixion` | 0.20.0 | Threaded spreadsheet formula engine, the calculation half of orcus | `41_system` |
| `libodfgen` | 0.1.9 | Library that writes OpenDocument files from librevenge's interfaces, for import filters | `41_system` |
| `libofx` | 0.10.9 | Open Financial Exchange (OFX, QFX) statement parser library, ofxdump and ofx2qif | `41_system` |
| `liborcus` | 0.20.2 | Spreadsheet import filters for ODS, XLSX, Excel 2003 XML, Gnumeric, CSV, JSON and YAML | `41_system` |
| `libreoffice` | 26.8.3.1 | Office suite — Writer, Calc, Impress, Draw, Math and Base, with the gtk3, qt6 and kf6 front ends | `44_apps` |
| `librevenge` | 0.0.6 | Base library for document import filters: the drawing, text and spreadsheet interfaces | `41_system` |
| `libvisio` | 0.1.12 | Microsoft Visio diagram import library | `41_system` |
| `libwpd` | 0.10.3 | WordPerfect document import library | `41_system` |
| `libwpg` | 0.3.4 | WordPerfect Graphics import library | `41_system` |
| `libwps` | 0.4.15 | Import filter library and conversion tools for Microsoft Works documents | `41_system` |
| `libxlsxwriter` | 1.2.5 | C library for writing Excel XLSX files | `41_system` |
| `mdds` | 3.2.1 | Header-only multi-dimensional data structures for ixion and orcus | `41_system` |
| `presenterm` | 0.16.1 | Slides from a markdown file, drawn in the terminal | `41_system` |
| `sc-im` | 0.8.5 | Terminal spreadsheet with vi keys | `44_apps` |
| `tryton` | 7.0.45 | Desktop client for the Tryton business platform and GNU Health, in GTK 3 | `44_apps` |
| `vym` | 3.0.0 | Mind-map editor — branches, notes, links and tasks, with export to HTML, PDF, LaTeX and more | `44_apps` |
| `wv` | 1.2.9 | Library and converters for Microsoft Word 2000, 97, 95 and 6 documents | `41_system` |

### documents

PDF, PostScript, DjVu, EPUB, CHM and DOCX viewers, libraries and tools, and ebook managers. 25
ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `arianna` | 26.12.0 | E-book reader — an EPUB library with progress, search and themes, rendered by foliate-js | `44_apps` |
| `calibre` | 9.19.0 | E-book library manager, converter, viewer and editor | `44_apps` |
| `catdoc` | 0.95 | The text of Word, Excel and PowerPoint 97–2003 files on standard output — catdoc, xls2csv and catppt | `41_system` |
| `chmlib` | 0.40a | Library for reading Microsoft Compiled HTML Help (CHM) files, with extract_chmLib | `41_system` |
| `convertlit` | 1.8 | clit, which unpacks and converts Microsoft Reader (.lit) ebooks to OEB | `41_system` |
| `djvulibre` | 3.5.30 | DjVu document library and command-line tools — ddjvu, djvused, c44, cjb2 | `42_graphics` |
| `docx2txt` | 1.4 | Extracts the text of a .docx to standard output | `41_system` |
| `doxx` | 0.1.4 | A .docx reader in the terminal | `41_system` |
| `ebook-tools` | 0.2.2 | EPUB reading library (libepub) and the einfo tool | `41_system` |
| `epy` | 2023.6.11 | An ebook reader in the terminal — epub, mobi, azw3, fb2 | `41_system` |
| `jbig2dec` | 0.20 | JBIG2 image decoder, the scanned-page codec in PDF | `41_system` |
| `koreader` | 2026.07.2 | E-book and document reader for EPUB, PDF, DjVu, FB2 and comics, on SDL3 with no toolkit | `42_graphics` |
| `libharu` | 2.4.6 | Haru: a C library for writing PDF files — Blender's Grease Pencil PDF export | `41_system` |
| `libspectre` | 0.2.12 | PostScript rendering library over the Ghostscript API | `41_system` |
| `mupdf` | 1.28.7 | mutool — the PDF the command line can take apart — and the mupdf-gl and mupdf-x11 viewers | `42_graphics` |
| `okular` | 26.12.0 | Universal document viewer — PDF, PostScript, DjVu, EPUB, XPS, comics, Markdown | `43_toolkits` |
| `pdf4qt` | 1.7.1.0 | PDF viewer and editor — annotate, redact, sign, compare, split and merge pages | `44_apps` |
| `pdfio` | 1.6.7 | C library for reading and writing PDF files | `41_system` |
| `pdfium` | 7988 | Chromium's PDF renderer, as a shared library with its C headers | `42_graphics` |
| `podofo` | 1.1.3 | C++ library to read, create and modify PDF documents | `41_system` |
| `poppler` | 26.11.0 | PDF rendering library, and pdftotext with the other poppler utilities | `43_toolkits` |
| `poppler-data` | 0.4.12 | CMaps and encoding tables poppler needs to render CJK and Cyrillic PDFs | `41_system` |
| `qpdf` | 12.4.2 | Restructure a PDF — split, merge, decrypt, repair | `41_system` |
| `xournalpp` | 1.3.8 | Handwritten notes and PDF annotation with a pen, a mouse or a touchscreen | `44_apps` |
| `yacreader` | 10.6.0 | Comic reader and comic library manager (Qt 6) | `44_apps` |

### pim

Personal information: calendars, contacts, tasks, time tracking, notes and genealogy. 49 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `akonadi` | 26.12.0 | KDE PIM storage service: the Akonadi server, its agent framework and its client libraries | `43_toolkits` |
| `akonadi-calendar` | 26.12.0 | KDE PIM library that keeps calendars in Akonadi, with iTIP handling and the kalendarac reminder daemon | `43_toolkits` |
| `akonadi-calendar-tools` | 26.12.0 | Command-line tools for Akonadi calendars — konsolekalendar and calendarjanitor | `44_apps` |
| `akonadi-contacts` | 26.12.0 | KDE PIM libraries that keep contacts in Akonadi, with the contact editor, viewer and vCard serializer | `43_toolkits` |
| `akonadi-import-wizard` | 26.12.0 | Wizard that imports mail, accounts, contacts and calendars from other mail clients into KDE PIM | `43_toolkits` |
| `akonadi-search` | 26.12.0 | Xapian indexing and search for Akonadi: the indexing agent, the search plugin and the contacts runner | `43_toolkits` |
| `akonadiconsole` | 26.12.0 | Akonadi management and debugging console — agents, collections, items, the database and notifications | `44_apps` |
| `calcurse` | 4.9.1 | A calendar and todo list whose storage is two text files | `41_system` |
| `calendarsupport` | 26.12.0 | KDE PIM calendar support library: printing, incidence helpers and calendar selection for KOrganizer | `43_toolkits` |
| `calindori` | 26.12.0 | Kirigami calendar — events, to-dos and reminders in local iCalendar files | `44_apps` |
| `eventviews` | 26.12.0 | KDE PIM library of calendar views: agenda, month, timeline, to-do list and journal | `43_toolkits` |
| `francis` | 26.12.0 | Pomodoro timer — focus and break periods with a progress ring and notifications | `44_apps` |
| `gramps` | 6.0.8 | Genealogy: family trees, people, places, sources and reports | `44_apps` |
| `grantleetheme` | 26.12.0 | KDE PIM library that loads and renders KTextTemplate themes for mail, contacts and feeds | `43_toolkits` |
| `incidenceeditor` | 26.12.0 | KDE PIM library of the event, to-do and journal editor dialogs | `43_toolkits` |
| `itinerary` | 26.12.0 | KDE Itinerary — tickets, bookings and boarding passes on one timeline, with live connections | `44_apps` |
| `kaddressbook` | 26.12.0 | KDE address book — Akonadi contacts and groups, LDAP search and vCard import and export | `43_toolkits` |
| `kalarm` | 26.12.0 | Personal alarm scheduler — message, sound, command and email reminders | `44_apps` |
| `kclock` | 26.12.0 | Clock — alarms, timers, a stopwatch and world clocks, with a panel widget | `44_apps` |
| `kdepim-addons` | 26.12.0 | Plugins for KDE PIM — message viewer formatters, an ad blocker, editor tools, and calendar events for the Plasma clock | `44_apps` |
| `kdepim-runtime` | 26.12.0 | Akonadi resources and agents — IMAP, POP3, Maildir, mbox, CalDAV, CardDAV, Google, EWS and local files | `43_toolkits` |
| `khal` | 0.14.1 | Terminal calendar over a vdir | `41_system` |
| `khard` | 0.22.0 | Terminal address book over a vdir | `41_system` |
| `khealthcertificate` | 26.12.0 | Library that decodes and verifies digital health and vaccination certificates | `43_toolkits` |
| `kitinerary` | 26.12.0 | KDE PIM library that extracts travel bookings from mail, PDF, Apple Wallet passes and ticket barcodes | `43_toolkits` |
| `kongress` | 26.12.0 | Conference companion — talk schedules, favourites, reminders and venue indoor maps | `44_apps` |
| `kontact` | 26.12.0 | KDE personal information suite — KMail, KOrganizer, KAddressBook and Akregator in one window | `44_apps` |
| `kontactinterface` | 26.12.0 | KDE PIM library that embeds PIM applications in Kontact as plugins | `43_toolkits` |
| `korganizer` | 26.12.0 | KDE calendar and scheduler — events, to-dos and journals on Akonadi | `44_apps` |
| `kpkpass` | 26.12.0 | KDE PIM library that reads Apple Wallet .pkpass boarding passes and tickets | `43_toolkits` |
| `kteatime` | 26.12.0 | Tea timer — counts down a steeping time from the tray and says when the tea is ready | `44_apps` |
| `ktimer` | 26.12.0 | Countdown launcher — run a command or raise a notification once a set delay has passed | `44_apps` |
| `libical` | 4.0.8 | Reference implementation of the iCalendar and vCard formats | `41_system` |
| `libkdepim` | 26.12.0 | KDE PIM shared widgets: progress manager, multi-line editors and service D-Bus interfaces | `43_toolkits` |
| `libkgapi` | 26.12.0 | KDE library for Google Calendar, People, Drive, Tasks and Blogger APIs, with a SASL XOAUTH2 plugin | `43_toolkits` |
| `merkuro` | 26.12.0 | Kirigami calendar, contacts and mail applications on Akonadi, with a Plasma contacts widget | `44_apps` |
| `nb` | 7.25.6 | Notes and bookmarks in a git repository, from one command | `41_system` |
| `pim-data-exporter` | 26.12.0 | Backs up and restores KDE PIM mail, accounts, identities, contacts, calendars and settings | `44_apps` |
| `pimcommon` | 26.12.0 | KDE PIM shared library: autocorrection, address completion, Akonadi folder widgets and plugin interfaces | `43_toolkits` |
| `plasma-phonebook` | 26.12.0 | Kirigami contact book — view and edit vCard contacts through KPeople | `44_apps` |
| `qownnotes` | 26.11.18 | Plain-text Markdown notes with a live preview, to-do lists and optional Nextcloud sync | `44_apps` |
| `taskwarrior` | 3.6.0 | Tasks with dates, dependencies and a query language | `41_system` |
| `taskwarrior-tui` | 0.27.0 | Terminal UI for taskwarrior | `41_system` |
| `tellico` | 4.3.2 | Collection manager — books, films, music, games, coins, stamps and wine, with online lookups | `44_apps` |
| `timewarrior` | 1.10.0 | Time tracking in a text file | `41_system` |
| `vdirsyncer` | 0.21.0 | Makes a CalDAV or CardDAV collection and a local vdir equal | `41_system` |
| `workrave` | 1.11.6 | Break reminder — timed micro-breaks, rest breaks and a daily limit against repetitive strain injury | `44_apps` |
| `zanshin` | 26.12.0 | Getting Things Done task manager on Akonadi to-dos, with a KRunner plugin | `44_apps` |
| `zim` | 0.77.2 | Desktop wiki — linked notebook pages, journal, tasks and attachments in plain text | `44_apps` |

### printing

Printing, printer drivers, labels, scanning and OCR. 30 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `brlaser` | 6.2.8 | CUPS driver for Brother monochrome laser printers | `41_system` |
| `cups` | 2.4.21 | Print spooler and associated utilities | `41_system` |
| `cups-browsed` | 2.1.1 | Daemon that turns printers announced on the network into local CUPS queues | `43_toolkits` |
| `cups-filters` | 2.0.1 | The filters CUPS needs to turn a job into something a printer prints | `43_toolkits` |
| `epson-inkjet-printer-escpr` | 1.8.10 | CUPS driver for Epson inkjet printers that speak ESC/P-R | `41_system` |
| `foo2zjs` | 20261211 | CUPS drivers for ZjStream, XQX and other host-based laser printers: HP LaserJet 1018 to P2035, Minolta, Oki, Samsung | `44_apps` |
| `foomatic-db` | 20261209 | Foomatic printer database — printer and driver XML plus manufacturer PPDs for CUPS | `44_apps` |
| `foomatic-db-engine` | 4.0.13 | Foomatic PPD generator — builds CUPS PPDs from the foomatic-db printer database | `43_toolkits` |
| `ghostscript` | 10.08.0 | PostScript and PDF interpreter | `41_system` |
| `gimagereader` | 3.4.5 | OCR front end for Tesseract — scan or open images and PDFs, recognise and edit text | `44_apps` |
| `glabels` | 3.4.1 | Labels, business cards and envelopes, with barcodes and mail merge | `44_apps` |
| `gutenprint` | 5.3.5 | Printer drivers for inkjet and dye-sublimation printers | `41_system` |
| `hplip` | 3.26.6 | HP printer and scanner drivers — hpcups, the hp backend, PPDs and the hpaio SANE backend | `44_apps` |
| `ipp-usb` | 0.9.34 | A USB printer that speaks IPP-over-USB, presented to cups as a network one | `41_system` |
| `ksanecore` | 26.12.0 | Qt 6 library that drives SANE scanners, without a user interface | `43_toolkits` |
| `libcupsfilters` | 2.2.1 | The filter functions behind every CUPS print filter, as a library | `43_toolkits` |
| `libksane` | 26.12.0 | Qt 6 scanner widget over ksanecore, used by Skanlite and KolourPaint | `43_toolkits` |
| `libpaper` | 2.3.0 | Library and paper(1) tool for the system's default paper size and the known paper sizes | `41_system` |
| `libppd` | 2.1.1 | The PPD handling CUPS 3 drops, as a library for its filters and daemons | `43_toolkits` |
| `ocrmypdf` | 17.13.0 | Adds an invisible OCR text layer to a scanned PDF, in place | `42_graphics` |
| `print-manager` | 6.8.4 | Plasma printing — the Printers page of System Settings, the print queue, the tray applet and new-printer notices | `50_desktop` |
| `ptouch-print` | 1.9 | Prints text and images on Brother P-touch label printers over USB | `42_graphics` |
| `sane-airscan` | 0.99.38 | Driverless scanning over eSCL and WSD | `44_apps` |
| `sane-backends` | 1.4.0 | The scanner driver set, and the udev rules 70-kdos-*.rules already grant | `43_toolkits` |
| `skanlite` | 26.12.0 | Image scanning application — preview, select and save scans through SANE | `44_apps` |
| `skanpage` | 26.12.0 | Document scanner — scan pages through SANE, reorder and edit them, recognise the text and save searchable PDFs | `44_apps` |
| `splix` | 2.0.2 | CUPS driver for Samsung, Xerox, Dell and Lexmark SPL2/SPLc laser printers | `44_apps` |
| `system-config-printer` | 1.5.18 | Printer configuration tool for CUPS — add, configure and manage print queues (GTK 3) | `43_toolkits` |
| `tessdata-eng` | 4.1.0 | English and script-detection models for the tesseract OCR engine | `41_system` |
| `tesseract` | 5.5.5 | OCR engine — text from scanned images | `41_system` |

### math

Mathematics applications and libraries: computer algebra, arbitrary precision, solvers, calculators,
statistics and plotting apps. 33 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `analitza` | 26.12.0 | KDE mathematical expression library — the parser, evaluator and 2D/3D plotter behind KAlgebra | `43_toolkits` |
| `cantor` | 26.12.0 | Worksheet front end for Python, R, Octave, Maxima, Lua, Qalculate and KAlgebra | `43_toolkits` |
| `ceres-solver` | 2.2.0.git20251109 | Ceres Solver: non-linear least squares — Blender's camera and motion tracker | `41_system` |
| `coolprop` | 8.1.0 | Thermophysical properties for 122 fluids, IAPWS-95 water/steam and humid air | `41_system` |
| `cudd` | 3.0.0 | CUDD, the Colorado decision-diagram package — BDDs, ADDs and ZDDs for yices2's bit-vector reasoning | `41_system` |
| `glpk` | 5.0 | Linear and mixed-integer programming, with its own modelling language | `41_system` |
| `gmp` | 6.3.0 | Arbitrary-precision arithmetic library | `20_selfhost` (as a dependency) |
| `gnuplot` | 6.0.6 | Plotting program driven by scripts, drawing to the terminal, to a Qt window or to PNG | `43_toolkits` |
| `highs` | 1.16.1 | Linear and mixed-integer programming solver | `41_system` |
| `kalgebra` | 26.12.0 | KDE graph calculator — expressions, 2D and 3D plots, and a console calculator | `44_apps` |
| `kalk` | 26.12.0 | Convergent calculator — expressions, unit conversion and binary arithmetic on libqalculate | `44_apps` |
| `kcalc` | 26.12.0 | Scientific calculator — arbitrary precision, bases, bit editing, constants and statistics | `44_apps` |
| `kig` | 26.12.0 | KDE interactive geometry — constructions, loci, macros and Python scripts | `44_apps` |
| `kmplot` | 26.12.0 | KDE function plotter — Cartesian, parametric, polar, implicit and differential plots | `44_apps` |
| `labplot` | 2.12.1 | Data visualisation and analysis: plots, fits, FFT, spreadsheets and live data | `44_apps` |
| `libpoly` | 0.2.1 | Polynomial arithmetic and real algebraic numbers — the library yices2's MCSAT solver reasons with | `41_system` |
| `libqalculate` | 5.13.2 | Calculator library with unit and expression parsing | `41_system` |
| `maxima` | 5.50.0 | Computer algebra in the terminal — symbolic integrals, equations, matrices, series and plots | `41_system` |
| `mpc` | 1.4.1 | A library for the arithmetic of complex numbers with arbitrarily high precision | `20_selfhost` (as a dependency) |
| `mpdecimal` | 4.0.1 | Correctly rounded arbitrary precision decimal floating point arithmetic — the library behind Python's decimal module | `30_foundation` |
| `mpfr` | 4.2.2 | Functions for multiple precision math | `20_selfhost` (as a dependency) |
| `nlopt` | 2.11.0 | Nonlinear optimisation library used by slicers and nesting tools | `41_system` |
| `numbat` | 1.24.0 | Calculator with physical units and dimension checking | `41_system` |
| `octave` | 11.3.0 | MATLAB-compatible numerical computing, with its Qt 6 desktop | `44_apps` |
| `pari` | 2.19.1 | Number theory and arbitrary-precision arithmetic, at a prompt | `41_system` |
| `qalculate-qt` | 5.13.0 | Qalculate! desktop calculator (Qt) — units, currencies, symbolic algebra, plots | `44_apps` |
| `rkward` | 0.8.3 | KDE front end to R: data editor, plots, dialogs and R Markdown | `44_apps` |
| `sympy` | 1.14.0 | Symbolic mathematics for Python | `41_system` |
| `units` | 2.27 | Unit conversion program and its units database | `41_system` |
| `veusz` | 4.2.1 | Publication-quality 2D and 3D scientific plots, in Python and PyQt6 | `44_apps` |
| `wxmaxima` | 26.12.2 | Worksheets for the Maxima computer algebra system — formulas, plots and text in one document | `44_apps` |
| `yices2` | 2.8.0 | The SMT solver SymbiYosys proves properties with | `41_system` |
| `z3` | 5.4.1 | Microsoft Research's SMT solver and theorem prover — libz3, the z3 command and its Python bindings | `41_system` |

### sci-libs

Numerical and scientific-data libraries, and the unprefixed core Python science stack. 22 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `arpack-ng` | 3.9.1 | Large sparse eigenvalue problems, for Octave's eigs and SciPy-style solvers | `41_system` |
| `eigen` | 5.0.1 | Header-only C++ linear algebra library (nextpnr's timing analysis uses it) | `41_system` |
| `fftw` | 3.3.11 | Fast Fourier transform library | `41_system` |
| `gsl` | 2.8 | GNU Scientific Library — numerical routines outside linear algebra | `41_system` |
| `hdf5` | 2.3.0 | Hierarchical Data Format library for scientific data | `41_system` |
| `kissfft` | 131.2.0.git20261118 | Small mixed-radix fast Fourier transform library in C, real and complex, in one or more dimensions | `41_system` |
| `libcerf` | 3.9 | Complex error, Faddeeva, Voigt and Dawson functions | `41_system` |
| `libmed` | 6.0.1 | MED-file, the Salome mesh and field format library over HDF5 (FreeCAD FEM meshes) | `41_system` |
| `matio` | 1.6.0 | Reads and writes MATLAB MAT files, v4, v5 and the HDF5-based v7.3 | `41_system` |
| `matplotlib` | 3.11.2 | 2D plotting library for Python, Agg backend only | `42_graphics` |
| `nco` | 5.4.2 | Subset, regrid and do arithmetic on gridded data without loading it | `42_graphics` |
| `netcdf-c` | 4.10.1 | Library for netCDF, the self-describing array format of climate, ocean and atmosphere data | `41_system` |
| `numpy` | 2.5.5 | N-dimensional array library for Python | `41_system` |
| `openblas` | 0.3.34 | Optimised BLAS and LAPACK library | `41_system` |
| `pandas` | 3.1.2 | Data frames for Python — tables, joins and group-bys | `42_graphics` |
| `qrupdate` | 1.3.1 | QR and Cholesky factorisation updates — Octave's qrupdate, cholupdate and friends | `41_system` |
| `scipy` | 1.18.1 | Scientific computing for Python — optimisation, integration, signal, sparse, statistics and physical constants | `41_system` |
| `spooles` | 2.2 | Sparse direct solver library (LU and Cholesky factorisation, serial and threaded), the default solver of CalculiX | `41_system` |
| `suitesparse` | 7.14.1 | Sparse matrix algebra — CHOLMOD, UMFPACK, KLU, SPQR and CXSparse, under Octave | `41_system` |
| `sundials` | 7.9.0 | ODE and DAE solvers, behind Octave's ode15s and ode15i | `41_system` |
| `udunits` | 2.2.28 | Unit conversion library for scientific data | `41_system` |
| `xsimd` | 14.3.0 | C++ wrappers for SIMD intrinsics (headers) | `41_system` |

### astronomy

Astronomy, planetaria, ephemerides, FITS and satellite prediction. 19 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `astropy` | 8.0.3 | Coordinates, times, FITS, WCS and cosmology | `42_graphics` |
| `celestia` | 1.7.0.git20260926 | Real-time 3D space simulator — fly through the solar system, the stars and the galaxies | `44_apps` |
| `celestia-content` | 1.7.0.git20260923 | Celestia's universe — star and deep-sky catalogues, planet textures, models and orbits | `43_toolkits` |
| `cfitsio` | 4.7.0 | Library for reading and writing FITS, the standard astronomical data format | `41_system` |
| `cspice` | 67.0.0.git20260416 | NASA NAIF's SPICE toolkit (N0067) for planetary ephemerides and observation geometry, as a shared C library | `41_system` |
| `erfa` | 2.0.1 | Essential Routines for Fundamental Astronomy — the IAU standard, relicensed | `41_system` |
| `gnuastro` | 0.24 | The GNU astronomy toolset — arithmetic, cropping, photometry, on FITS | `41_system` |
| `gpredict` | 2.7 | Real-time satellite tracking and pass prediction with radio and rotator control | `44_apps` |
| `kstars` | 3.8.6 | Desktop planetarium and observatory control: sky map, observing tools and telescope automation (Ekos) | `44_apps` |
| `libindi` | 2.2.6.1 | INDI: telescope, camera and focuser control over a network protocol, with its server, drivers and simulators | `41_system` |
| `libnova` | 0.15.0 | Celestial mechanics and astronomical calculation library — sun and moon rise, set and phase for Viking | `41_system` |
| `libxisf` | 0.2.18 | Read and write XISF, the picture format of the PixInsight astronomy program | `41_system` |
| `predict` | 3.0.3 | Curses satellite tracker — passes, doppler and footprints from a TLE | `41_system` |
| `sgp4` | 3.0 | C++ library for satellite orbit propagation from two-line element sets | `41_system` |
| `siril` | 1.4.6 | Siril — process pictures of the night sky: calibrate, align, stack and enhance | `44_apps` |
| `skyfield` | 1.55 | Planet, moon and satellite positions from JPL kernels | `41_system` |
| `stellarium` | 26.3 | Planetarium — a realistic sky in 3D, as seen with the eye, binoculars or a telescope | `44_apps` |
| `stellarsolver` | 2.9 | Star extractor and plate solver library, built on SExtractor's and astrometry.net's code | `43_toolkits` |
| `wcslib` | 8.10 | The FITS World Coordinate System — pixel to sky, and back | `41_system` |

### bioscience

Bioinformatics, chemistry and medical informatics or imaging. 13 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `avogadroapp` | 2.1.0 | Avogadro 2 — molecule editor: build, view and analyse molecules and crystals, and write input for quantum chemistry programs | `44_apps` |
| `avogadrolibs` | 2.1.0 | Avogadro libraries — molecular data, file formats, OpenGL rendering and Qt widgets for chemistry programs | `43_toolkits` |
| `bcftools` | 1.25 | Call and filter variants | `41_system` |
| `dcmtk` | 3.7.1 | The OFFIS DICOM toolkit — medical image conversion, network storage and query tools | `41_system` |
| `diamond` | 2.2.9 | Protein and translated-DNA sequence aligner, a faster BLASTP/BLASTX | `41_system` |
| `gnuhealth` | 5.0.7 | Hospital and clinic information system — patients, labs, pharmacy, imaging and stock, on Tryton | `42_graphics` |
| `hmmer` | 3.4 | Profile hidden Markov models — the sequence search Pfam is built on | `41_system` |
| `htslib` | 1.25 | The SAM/BAM/CRAM/VCF reader samtools and bcftools are built on | `41_system` |
| `mafft` | 7.526 | Multiple sequence alignment | `41_system` |
| `minimap2` | 2.31 | Align long reads to a reference | `41_system` |
| `openbabel` | 3.2.1 | Chemistry toolbox — reads, writes and converts over a hundred molecular file formats | `42_graphics` |
| `samtools` | 1.25 | Sort, index and view alignments | `41_system` |
| `seqkit` | 2.14.0 | FASTA/FASTQ manipulation toolkit | `41_system` |

### gis

GIS, maps, projections, GPS, navigation and location. 27 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `gdal` | 3.13.3 | Raster and vector geospatial data format library | `43_toolkits` |
| `geoclue` | 2.8.2 | D-Bus geolocation service (what xdg-desktop-portal's Location portal asks) | `41_system` |
| `geos` | 3.15.1 | Computational geometry library for GIS software | `41_system` |
| `go-pmtiles` | 1.31.2 | Create, inspect and serve PMTiles map archives | `41_system` |
| `gpsd` | 3.28 | GPS daemon that presents receivers as a socket | `41_system` |
| `gpxsee` | 16.20 | GPXSee: GPS track, route and waypoint viewer and analyser over offline raster and vector maps | `44_apps` |
| `josm` | 19729 | Java OpenStreetMap editor: map data, GPS traces, imagery and validation (Java Swing) | `42_graphics` |
| `kopeninghours` | 26.12.0 | Library that parses, validates and evaluates OpenStreetMap opening_hours expressions | `43_toolkits` |
| `kosmindoormap` | 26.12.0 | OpenStreetMap indoor map renderer for stations and airports, with QML components | `43_toolkits` |
| `kpublictransport` | 26.12.0 | Library and QML module for public-transport journeys, departures and onboard train Wi-Fi APIs | `43_toolkits` |
| `ktrip` | 26.12.0 | Public transport journey planner — connections and departures through KPublicTransport | `44_apps` |
| `kweather` | 26.12.0 | Weather forecasts — hourly and daily forecasts for saved places, with a Plasma widget and a KRunner plugin | `44_apps` |
| `kweathercore` | 26.12.0 | Library that fetches met.no weather forecasts and alerts by place, with QML bindings | `43_toolkits` |
| `libgeotiff` | 1.7.4 | Reads and writes the georeferencing tags of GeoTIFF rasters, with listgeo and geotifcp | `41_system` |
| `librttopo` | 1.1.0 | RT Topology Library — PostGIS-style topology and validity functions, for SpatiaLite | `41_system` |
| `libspatialindex` | 2.1.0 | R-tree spatial indexing, under QGIS | `41_system` |
| `marble` | 26.12.0 | Marble: virtual globe and world atlas, with offline Atlas, satellite and OpenStreetMap vector views | `43_toolkits` |
| `opencpn` | 5.14.2 | Chart plotter and navigation for S-57/S-63 ENC and raster charts, AIS and GPS (wxWidgets) | `44_apps` |
| `organicmaps` | 2025.09.05.1 | Organic Maps: offline maps with search and turn-by-turn routing for walking, cycling and driving, from OpenStreetMap data | `44_apps` |
| `osm-gps-map` | 1.2.2 | GTK 3 widget that shows and caches OpenStreetMap tiles, with tracks, images and markers | `43_toolkits` |
| `pdal` | 2.10.2 | Point cloud translation and processing: LAS/LAZ, E57, Draco, HDF and the pdal tool | `43_toolkits` |
| `proj` | 9.9.0 | Cartographic projection and coordinate transformation library | `41_system` |
| `qgis` | 4.4.0 | Desktop geographic information system, with PyQGIS and Processing | `44_apps` |
| `qmapshack` | 1.23.0 | QMapShack: offline topographic maps, elevation models, GPS tracks and route planning with Routino | `44_apps` |
| `routino` | 3.5 | Offline route planning over an OSM extract | `41_system` |
| `shapelib` | 1.6.3 | Read and write ESRI shapefiles and their dBase attribute tables | `41_system` |
| `viking` | 1.11 | GPS track, waypoint and route manager on maps, with MBTiles and gpsd (GTK 3) | `44_apps` |

### eda

Electronics: schematic and PCB, circuit simulation, antenna modelling, FPGA synthesis and
simulation, logic analysers and bench instruments. 29 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `digital` | 0.31 | Digital logic designer and circuit simulator for teaching, with FSM and HDL export (Java Swing) | `42_graphics` |
| `horizon-eda` | 2.7.2 | Schematic capture and PCB layout around a pool of parts with unique identities | `44_apps` |
| `icestorm` | 1.1 | The iCE40 bitstream database, packer and programmer | `41_system` |
| `iverilog` | 13_0 | Event-driven Verilog simulation with real delays and X propagation | `41_system` |
| `kicad` | 10.0.8 | Schematic capture, PCB layout, Gerber viewer and SPICE simulation for electronics design | `44_apps` |
| `kicad-footprints` | 10.0.8 | KiCad's official PCB footprint library, with the global fp-lib-table template | `41_system` |
| `kicad-symbols` | 10.0.8 | KiCad's official schematic symbol library, with the global sym-lib-table template | `41_system` |
| `kicad-templates` | 10.0.8 | KiCad's official project templates — board outlines and starting points for common form factors | `41_system` |
| `liblxi` | 1.22 | Discover and talk to an LXI instrument | `41_system` |
| `libmodbus` | 3.2.0 | Modbus RTU and TCP library | `41_system` |
| `librepcb` | 2.1.1 | Schematic and PCB design with managed libraries, STEP 3D export and Gerber output (Qt 6, Slint) | `44_apps` |
| `libsigrok` | 0.5.2 | Hardware drivers for logic analysers, oscilloscopes and meters | `41_system` |
| `libsigrokdecode` | 0.5.3 | Protocol decoder library, with the decoders written in Python | `41_system` |
| `logisim-evolution` | 5.1.0 | Digital logic designer and simulator with FPGA synthesis export (Java Swing) | `42_graphics` |
| `lxi-tools` | 2.8 | Drive a bench instrument over ethernet with SCPI, from the lxi command or the lxi-gui window | `44_apps` |
| `mbpoll` | 1.5.4 | Read and write Modbus registers from a prompt, over RTU or TCP | `41_system` |
| `nec2c` | 1.3.3 | NEC-2 antenna simulation from a card deck | `41_system` |
| `nextpnr` | 0.11.1 | Place and route — the second stage of the open FPGA flow | `44_apps` |
| `ngspice` | 47 | SPICE circuit simulation from a prompt — transient, AC, DC, noise, Monte Carlo | `41_system` |
| `openfpgaloader` | 1.2.0 | FPGA programming tool for the boards the FPGA flow targets | `41_system` |
| `prjtrellis` | 1.4.git20260920 | The ECP5 bitstream database and packer | `41_system` |
| `qucs-s` | 26.1.1 | Circuit schematic capture and simulation front end for ngspice, with RF filter, attenuator and line calculators | `44_apps` |
| `sigrok-cli` | 0.7.2 | Command-line capture and protocol decoding for sigrok hardware | `41_system` |
| `sigrok-firmware-fx2lafw` | 0.1.7 | The firmware libsigrok uploads to a Cypress FX2 logic analyser, compiled here with sdcc | `41_system` |
| `surfer` | 0.7.0 | Waveform viewer for VCD, FST and GHW simulation traces, drawn with egui | `42_graphics` |
| `symbiyosys` | 0.71 | Formal property verification over yosys — sby, and the solvers behind it | `44_apps` |
| `verilator` | 5.054 | Verilog simulator and linter | `41_system` |
| `xnec2c` | 4.4.18 | GTK antenna modelling with NEC2: patterns, impedance, gain and SWR over frequency | `44_apps` |
| `yosys` | 0.71 | Verilog synthesis — the first stage of the open FPGA flow | `43_toolkits` |

### embedded

Microcontroller and bare-metal development: cross toolchains, C libraries, flashers, debug probes
and serial consoles. 30 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `avr-libc` | 2.3.2 | The C library for AVR microcontrollers | `41_system` |
| `avrdude` | 8.3 | Programmer for AVR microcontrollers — flash, EEPROM and fuse bytes | `41_system` |
| `binutils-arm-none-eabi` | 2.47 | The assembler, linker and object tools for arm-none-eabi | `41_system` |
| `binutils-avr` | 2.47 | The assembler, linker and object tools for avr | `41_system` |
| `binutils-riscv64-unknown-elf` | 2.47 | The assembler, linker and object tools for riscv64-unknown-elf | `41_system` |
| `dfu-util` | 0.11 | Flashes a device over USB DFU, with no separate programmer | `41_system` |
| `espflash` | 4.7.0 | Flash an ESP32-family chip over its own ROM bootloader, and watch its serial output | `41_system` |
| `flashrom` | 1.8.0 | Read and write a SPI flash chip — including this machine's BIOS | `41_system` |
| `gcc-arm-none-eabi` | 16.2.0 | The bare-metal Cortex-M and Cortex-R compiler | `41_system` |
| `gcc-avr` | 16.2.0 | GCC for AVR microcontrollers (ATmega and ATtiny) | `41_system` |
| `gcc-riscv64-unknown-elf` | 16.2.0 | The RISC-V bare-metal compiler, for MCUs and the soft cores the FPGA flow synthesises | `41_system` |
| `gputils` | 1.5.2 | Assembler, linker and librarian for Microchip PIC microcontrollers — the back end of sdcc's PIC14 and PIC16 ports | `41_system` |
| `libjaylink` | 0.5.0 | Library to drive SEGGER J-Link debug probes over USB and TCP | `41_system` |
| `libstdcxx-arm-none-eabi` | 16.2.0 | The C++ standard library for arm-none-eabi, built against picolibc | `41_system` |
| `libstdcxx-riscv64-unknown-elf` | 16.2.0 | The C++ standard library for riscv64-unknown-elf, built against picolibc | `41_system` |
| `lrzsz` | 0.13.1 | X, Y and ZMODEM file transfer over a serial line | `41_system` |
| `minicom` | 2.11.1 | Serial terminal program | `41_system` |
| `openocd` | 0.12.0 | On-chip debugging and flashing over JTAG or SWD | `41_system` |
| `picocom` | 3.1 | Minimal serial terminal | `41_system` |
| `picolibc-arm-none-eabi` | 1.8.12 | The C library for arm-none-eabi — newlib trimmed for a microcontroller | `41_system` |
| `picolibc-riscv64-unknown-elf` | 1.8.12 | The C library for riscv64-unknown-elf — newlib trimmed for a microcontroller | `41_system` |
| `picotool` | 2.3.1 | RP2040 and RP2350 UF2 inspection and USB loading | `41_system` |
| `probe-rs` | 0.32.0 | ARM and RISC-V flash and debug over CMSIS-DAP, ST-Link and J-Link, with RTT | `41_system` |
| `sdcc` | 4.6.0 | A C compiler for the 8-bit families AVR does not cover — 8051, STM8, Z80, PIC | `41_system` |
| `srecord` | 1.65 | HEX, S-record and TI-TXT conversion, fill, CRC and offset | `41_system` |
| `stlink` | 1.9.0 | The ST-Link tools — flash and debug an STM32 directly | `41_system` |
| `stlink-gui` | 1.9.0 | GTK 3 window over the ST-Link tools: connect a probe, read and write STM32 flash | `44_apps` |
| `stm32flash` | 0.7 | Flash an STM32 over its own ROM bootloader, with no debugger attached | `41_system` |
| `tio` | 3.9 | Serial terminal that reconnects when the device returns | `41_system` |
| `xa` | 2.4.1 | Cross-assembler for the 6502, 65816 and R65C02 (xa65), with the o65 relocation tools | `41_system` |

### sdr-hw

SDR hardware drivers and the SoapySDR device layer. 18 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `airspy` | 1.0.10 | libairspy and the airspy_* tools for the Airspy R2 and Mini receivers | `41_system` |
| `airspyhf` | 1.8.1.git20260722 | libairspyhf and the airspyhf_* tools for the Airspy HF+ Discovery and Dual Port receivers | `41_system` |
| `bladerf` | 2025.10 | libbladeRF and bladeRF-cli for the Nuand bladeRF and bladeRF 2.0 micro transceivers | `41_system` |
| `hackrf` | 2026.01.3 | libhackrf and the hackrf_* tools for the HackRF One, Jawbreaker and rad1o transceivers | `41_system` |
| `libad9361` | 0.4.0 | AD936x transceiver helpers over libiio — filter design and multichip sync for ADALM-Pluto in gr-iio | `41_system` |
| `libfobos` | 2.4.1.git20260618 | Driver library and fobos_* tools for the RigExpert Fobos SDR receiver | `41_system` |
| `libiio` | 0.26 | Linux Industrial I/O client library — ADALM-Pluto and other ADI SDRs over USB and the network, for gr-iio and SDRangel | `41_system` |
| `libmirisdr` | 2.0.0 | Driver library and the miri_sdr and miri_fm tools for Mirics MSi2500/MSi001 receivers (libmirisdr-4) | `41_system` |
| `libperseus-sdr` | 0.8.2 | Driver library and perseustest for the Microtelecom Perseus HF receiver | `41_system` |
| `limesuite` | 23.11.0.git20260603 | Driver library, LimeUtil and the SoapySDR module for LimeSDR boards | `41_system` |
| `limesuite-gui` | 23.11.0.git20260603 | The wxWidgets control panel for LimeSDR boards: LMS7002M registers, calibration and FFT viewer | `44_apps` |
| `rtl-sdr` | 2.0.3 | RTL2832U SDR driver library and the rtl_* tools | `41_system` |
| `soapyairspy` | 0.2.1 | The SoapySDR module for Airspy R2 and Mini receivers, through libairspy | `41_system` |
| `soapybladerf` | 0.4.4 | The SoapySDR module for the bladeRF family, through libbladeRF | `41_system` |
| `soapyhackrf` | 0.3.6 | The SoapySDR module for the HackRF family, through libhackrf | `41_system` |
| `soapyrtlsdr` | 0.3.3 | The SoapySDR module for RTL2832U sticks, through librtlsdr | `41_system` |
| `soapysdr` | 0.9.0 | Vendor-neutral API over SDR hardware | `41_system` |
| `uhd` | 4.10.0.0 | USRP Hardware Driver — Ettus/NI USRP radios for GNU Radio's gr-uhd, with the uhd_* utilities and Python API | `41_system` |

### sdr

SDR DSP libraries, GNU Radio and its blocks, receivers, decoders and signal analysis. 24 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `aptdec` | 1.7.0.git20250920 | NOAA APT weather-satellite image decoding library (libapt), the libaptdec branch SDRangel's APT demodulator links | `41_system` |
| `cm256cc` | 1.1.2 | Cauchy MDS erasure codes over GF(256); SDRangel's remote sink and source | `41_system` |
| `cubicsdr` | 0.2.7 | Software radio receiver with an OpenGL spectrum and waterfall, over SoapySDR and liquid-dsp | `44_apps` |
| `dsdcc` | 1.9.6 | Digital voice decoder for D-STAR, DMR, dPMR, NXDN and YSF, and the dsdccx tool | `41_system` |
| `gnuradio` | 3.10.12.0 | Signal-processing blocks for software radio, and GNU Radio Companion to wire them into flow graphs | `43_toolkits` |
| `gqrx` | 2.17.7 | Software radio receiver with a spectrum and waterfall, over GNU Radio and gr-osmosdr | `44_apps` |
| `gr-funcube` | 3.10.0.git20260208 | GNU Radio source and control blocks for the FUNcube Dongle Pro and Pro+ | `43_toolkits` |
| `gr-iqbal` | 0.38.3 | GNU Radio blocks that estimate and correct I/Q imbalance, used by gr-osmosdr | `43_toolkits` |
| `gr-osmosdr` | 0.2.6 | GNU Radio source and sink blocks for RTL-SDR, HackRF, Airspy, bladeRF, SoapySDR and network radios | `43_toolkits` |
| `inspectrum` | 0.4.0 | Inspect recorded radio signals: spectrogram, cursors, and demodulated traces | `44_apps` |
| `libdab` | 0.8.git20260323 | The DAB and DAB+ decoder library from dab-cmdline; SDRangel's DAB demodulator | `41_system` |
| `libinmarsatc` | 20260112 | Inmarsat-C demodulator, decoder and message parser libraries, the fork SDRangel's Inmarsat demodulator links | `41_system` |
| `libosmo-dsp` | 0.5.0 | Osmocom complex-vector DSP and I/Q imbalance estimation | `41_system` |
| `libsigmf` | 20260606 | C++ reader and writer for SigMF signal recordings, with the SDRangel namespace | `41_system` |
| `libvolk` | 3.3.0 | Vector-Optimized Library of Kernels — runtime-dispatched SIMD kernels for GNU Radio and SDR tools | `41_system` |
| `liquid-dsp` | 1.8.3 | Filters, modems, resamplers and FEC for software radio, in C | `41_system` |
| `mbelib` | 1.3.0 | AMBE and IMBE vocoder decoding for digital voice radio | `41_system` |
| `multimon-ng` | 1.6.2 | POCSAG, FLEX, AFSK, DTMF and the rest, demodulated from a stream of samples | `42_graphics` |
| `rtl-433` | 25.12 | Decodes 433/868 MHz transmissions from weather stations, sensors and tyre monitors | `41_system` |
| `satdump` | 1.2.2 | Receive, demodulate and decode weather and science satellites into images and products | `44_apps` |
| `sdrangel` | 8.2.0 | Software radio receiver, transmitter and analyser with decoders for ADS-B, AIS, APRS, FT8, DATV and more | `44_apps` |
| `sdrpp` | 1.3.0.dev.20260704 | Software radio receiver with its own GPU-drawn interface, no toolkit | `44_apps` |
| `serialdv` | 1.1.5 | AMBE3000 hardware vocoder dongles over serial and UDP, and the dvtest tool | `41_system` |
| `urh` | 2.10.0 | Record, demodulate, decode and replay wireless protocols | `44_apps` |

### hamradio

Amateur-radio operation: rig control, digital modes, logging, packet and APRS, propagation, and mesh
radio. 26 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `ardopcf` | 1.0.4.1.3 | ARDOP HF sound-card modem that Pat drives for Winlink email over radio | `41_system` |
| `chirp` | 20260927 | Programs the memory channels of hundreds of amateur radios, with a wxPython interface and the chirpc CLI | `44_apps` |
| `contact` | 1.7.4 | A terminal client for a Meshtastic radio — chat, nodes and settings in curses | `41_system` |
| `direwolf` | 1.8.1 | Software TNC — AX.25, APRS and KISS over a sound card | `41_system` |
| `flamp` | 2.2.14 | Amateur Multicast Protocol file transfer to many stations at once through fldigi | `44_apps` |
| `fldigi` | 4.2.13 | Sound-card digital modes for amateur radio (PSK, RTTY, Olivia, MFSK, CW) with flarq | `44_apps` |
| `flmsg` | 4.0.24 | Amateur radio message forms (ICS, Radiogram, Red Cross) sent through fldigi | `44_apps` |
| `flrig` | 2.0.12 | Transceiver control over CAT for amateur radio, and the rig server fldigi talks to | `44_apps` |
| `flxmlrpc` | 1.0.1 | XML-RPC library shared by fldigi, flmsg and flamp | `41_system` |
| `freedv-gui` | 2.4.1 | HF digital voice for amateur radio: RADE, 700D, 700E and 1600 modes over a sound card | `44_apps` |
| `ggmorse` | 0.1.0.git20250920 | Morse code decoding library, the fork SDRangel's Morse decoder links | `41_system` |
| `gpsman` | 6.4.4.2 | GPS Manager — waypoints, routes and tracks to and from Garmin, Lowrance and Magellan receivers, with the gpsmanshp Shapefile layer | `43_toolkits` |
| `hamlib` | 4.7.2 | Radio and rotator control library | `41_system` |
| `js8call` | 3.0.3 | Weak-signal keyboard-to-keyboard and store-and-forward messaging for HF amateur radio | `44_apps` |
| `klog` | 2.6 | Amateur radio logbook with DXCC and award tracking, ADIF, LoTW and a DX cluster | `44_apps` |
| `meshtastic-firmware` | 2.7.26 | Meshtastic radio firmware images, to flash a LoRa node with no network | `41_system` |
| `nomadnet` | 1.5.2 | Messages, pages and files over a Reticulum mesh, in a terminal | `42_graphics` |
| `pat` | 1.0.1 | Winlink email client for amateur radio, over ARDOP, AX.25 packet and telnet | `41_system` |
| `qsstv` | 9.5.8 | Slow-scan television and digital image modes (HamDRM) for amateur radio | `44_apps` |
| `rnode-firmware` | 1.86 | RNode LoRa radio firmware images, for rnodeconf to flash with no network | `41_system` |
| `sideband` | 2.3.1 | LXMF messaging, voice, telemetry and maps over a Reticulum mesh | `42_graphics` |
| `splat` | 1.4.2 | Terrain-aware VHF/UHF path loss and coverage over Longley-Rice | `41_system` |
| `tlf` | 1.4.1 | Curses contest logger with hamlib and Cabrillo output | `41_system` |
| `voacapl` | 0.7.7 | HF propagation prediction (VOACAP) | `41_system` |
| `wsjtx` | 3.0.1 | FT8, FT4, JT65, Q65, WSPR and other weak-signal digital modes for amateur radio | `44_apps` |
| `xastir` | 2.2.6 | APRS mapping and messaging over TNCs, AX.25 and APRS-IS (Motif, under Xwayland) | `44_apps` |

### ai

Machine learning inference, speech recognition, computer vision and neural translation. 7 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `libggml` | 1.1.1 | ggml, the tensor library under llama.cpp and whisper.cpp: CPU variants, OpenBLAS and Vulkan backends as loadable modules | `42_graphics` |
| `llama.cpp` | 1.1.0 | Local language models on the CPU or a Vulkan GPU: llama-cli, llama-server and the GGUF tools, with nothing sent anywhere | `42_graphics` |
| `onnxruntime` | 1.30.0 | ONNX Runtime: inference for ONNX models on the CPU, as a C/C++ library and a Python module | `41_system` |
| `opencv` | 4.14.0 | Computer vision and machine-learning library, with the tracking, optical-flow and extended image-processing contrib modules and Python bindings | `43_toolkits` |
| `translatelocally` | 0.0.2.20250330 | translateLocally: machine translation on the CPU with Bergamot models, with the text never leaving the machine | `44_apps` |
| `whisper-model-base-en` | 20241029 | The Whisper base.en speech model in ggml form, for whisper.cpp, kdos speech and Dolphin's Transcribe | `41_system` |
| `whisper.cpp` | 1.9.6 | Speech to text on the CPU or a Vulkan GPU, with the model on the disk and nothing sent anywhere | `42_graphics` |

### python

The python3 interpreter, tkinter, and Python build, packaging and extension tooling. 37 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3` | 3.14.11 | The Python 3 interpreter and standard library, without tkinter | `30_foundation` |
| `python3-calver` | 2025.10.20 | Date-based versions for setuptools — trove-classifiers builds with it | `30_foundation` |
| `python3-cffi` | 2.1.1 | Foreign function interface for calling C from Python | `40_lang` |
| `python3-cppy` | 1.3.1 | C++ headers for writing CPython extensions — kiwisolver builds with it | `40_lang` |
| `python3-cython` | 3.3.2 | The C extension compiler numpy is written against | `40_lang` |
| `python3-extension-helpers` | 1.5.0 | The setuptools glue astropy compiles its C extensions through | `40_lang` |
| `python3-flit-core` | 4.2.0 | The minimal PEP 517 backend packaging itself builds with | `30_foundation` |
| `python3-hatch-jupyter-builder` | 0.10.0 | The hatchling hook that builds and checks Jupyter front-end assets | `40_lang` |
| `python3-hatch-nodejs-version` | 0.4.0 | Hatchling plugins that read version and metadata from package.json | `40_lang` |
| `python3-hatch-vcs` | 0.5.0 | Version from VCS for hatchling projects, through setuptools-scm | `30_foundation` |
| `python3-hatchling` | 1.33.0 | Hatch's PEP 517 backend, which bootstraps itself — scikit-build-core builds with it | `30_foundation` |
| `python3-incremental` | 24.11.0 | Version numbering for Python projects, with the setuptools and hatchling plugins that read it | `40_lang` |
| `python3-maturin` | 1.16.0 | Build backend for Rust-based Python extensions | `40_lang` |
| `python3-meson-python` | 0.22.1 | The PEP 517 backend numpy, scipy and matplotlib build through | `40_lang` |
| `python3-nanobind` | 3.1.0 | C++17 binding library for Python — pikepdf and CoolProp generate through it | `40_lang` |
| `python3-packaging` | 26.4 | Version and marker parsing every build backend uses | `30_foundation` |
| `python3-pathspec` | 1.1.1 | Gitignore-style path matching — how hatchling and scikit-build-core choose files | `30_foundation` |
| `python3-pip` | 26.3 | Python package installer | `30_foundation` |
| `python3-pkgconfig` | 1.6.0 | Python interface to pkg-config — how uharfbuzz finds the system harfbuzz | `40_lang` |
| `python3-pluggy` | 1.7.0 | The plugin hook system hatchling and ocrmypdf are extended through | `30_foundation` |
| `python3-poetry-core` | 2.5.0 | Poetry's PEP 517 backend, which bootstraps itself — tomlkit builds with it | `30_foundation` |
| `python3-pybind11` | 3.1.0 | C++11 bindings — matplotlib and scipy generate through it | `40_lang` |
| `python3-pycparser` | 3.12 | A C parser in pure python — what cffi reads a header with | `40_lang` |
| `python3-pyproject-metadata` | 0.12.1 | PEP 621 metadata, which meson-python reads | `40_lang` |
| `python3-pyqt-builder` | 1.21.0 | The sip-build backend every PyQt6 binding is configured with | `40_lang` |
| `python3-scikit-build-core` | 1.1.2 | The PEP 517 backend for CMake projects — pybind11, nanobind, pikepdf and CoolProp build through it | `40_lang` |
| `python3-semantic-version` | 2.10.0 | Semantic-version parsing — what setuptools-rust compares against | `40_lang` |
| `python3-setuptools` | 84.2.1 | Library for building, packaging and installing Python projects | `30_foundation` |
| `python3-setuptools-rust` | 1.13.0 | Builds a Rust extension from setup.py — how maturin bootstraps itself | `40_lang` |
| `python3-setuptools-scm` | 10.3.4 | Version from VCS — matplotlib requires it at build time | `30_foundation` |
| `python3-sip` | 6.17.3 | The binding generator PyQt6, QScintilla and QGIS are built with | `40_lang` |
| `python3-tkinter` | 3.14.11 | Python's binding to Tk, the _tkinter module and the tkinter package, with turtle and the IDLE editor (X11 under Xwayland) | `42_graphics` |
| `python3-tomlkit` | 0.15.3 | Style-preserving TOML reading and writing — hatchling requires it | `30_foundation` |
| `python3-trove-classifiers` | 2026.9.21.13 | The canonical PyPI classifier list hatchling validates metadata against | `30_foundation` |
| `python3-vcs-versioning` | 2.6.0 | The VCS version machinery setuptools-scm is built on | `30_foundation` |
| `python3-versioneer` | 0.29 | Derives a package version from git metadata — a build-time import pandas needs | `40_lang` |
| `python3-wheel` | 0.48.0 | The reference implementation of the Python wheel format | `40_lang` |

### python-libs

General-purpose python3-* runtime libraries: text, templating, markup, parsing, config, CLI, system,
files, crypto, imaging. 75 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-attrs` | 26.1.0 | Classes without boilerplate: declared attributes, validators and converters for Python | `40_lang` |
| `python3-automat` | 25.4.16 | Finite-state machines for Python, declared as states, inputs and outputs on a class | `40_lang` |
| `python3-bcrypt` | 5.0.0 | The bcrypt password hash for Python, in Rust | `40_lang` |
| `python3-cattrs` | 26.2.1 | Structuring and unstructuring of attrs classes and dataclasses to and from plain Python data | `40_lang` |
| `python3-click` | 8.5.1 | Composable command-line interfaces for python programs | `40_lang` |
| `python3-click-log` | 0.4.0 | Logging integration for click command-line programs | `40_lang` |
| `python3-colorama` | 0.4.6 | ANSI colour codes in Python that also work on a Windows console | `40_lang` |
| `python3-configobj` | 5.0.9 | INI-style configuration files with validation, for python programs | `40_lang` |
| `python3-constantly` | 23.10.4 | Symbolic constants for Python: named, valued and flag constants grouped in containers | `40_lang` |
| `python3-cryptography` | 50.0.2 | Cryptographic primitives and recipes for Python | `40_lang` |
| `python3-cssselect` | 1.6.0 | CSS selectors translated to XPath — Inkscape's extension library selects with it | `40_lang` |
| `python3-cups` | 2.0.4 | libcups bindings for Python, for system-config-printer | `41_system` |
| `python3-dateutil` | 2.9.0.post0 | Date parsing, relative deltas and time zones — pandas and matplotlib import it | `40_lang` |
| `python3-decorator` | 5.3.2 | Signature-preserving function decorators for Python | `40_lang` |
| `python3-defusedxml` | 0.7.1 | XML parsing for Python hardened against entity expansion attacks | `40_lang` |
| `python3-distro` | 1.9.0 | Linux distribution identification from os-release for Python | `40_lang` |
| `python3-docutils` | 0.23 | Set of tools for processing plaintext docs into formats such as HTML, XML, or LaTeX | `30_foundation` |
| `python3-dotenv` | 1.2.4 | Read key-value pairs from a .env file into the environment, with a dotenv command | `40_lang` |
| `python3-ecdsa` | 0.19.2 | Pure-python ECDSA and EdDSA signatures — adafruit-nrfutil signs nRF52 firmware packages with it | `40_lang` |
| `python3-glad2` | 2.0.8 | OpenGL and EGL loader generator — writes libplacebo's GL loader at build time | `40_lang` |
| `python3-hatch-tryton` | 0.1.1 | Hatchling plugin that builds Tryton modules and their metadata | `40_lang` |
| `python3-isodate` | 0.7.2 | ISO 8601 date, time and duration parsing and formatting for Python | `40_lang` |
| `python3-jellyfish` | 1.3.0 | Approximate and phonetic string matching for Python, in Rust | `40_lang` |
| `python3-jinja2` | 3.1.6 | The template engine libplacebo generates its shader sources with | `30_foundation` |
| `python3-jsonschema` | 4.26.0 | JSON Schema validation for Python | `40_lang` |
| `python3-jsonschema-specifications` | 2025.9.1 | The JSON Schema meta-schemas and vocabularies, packaged for jsonschema | `40_lang` |
| `python3-keyring` | 25.7.0 | Python access to the desktop's Secret Service, with the keyring command | `40_lang` |
| `python3-lark` | 1.3.1 | Parsing toolkit for context-free grammars, under JupyterLab's RFC 3987 validator | `40_lang` |
| `python3-libvirt` | 12.9.0 | Python binding of the libvirt API — what virt-manager and virt-install drive libvirt through | `43_toolkits` |
| `python3-lxml` | 6.2.1 | libxml2 and libxslt bindings for Python | `40_lang` |
| `python3-mako` | 1.4.3 | Templating library for Python | `40_lang` |
| `python3-markdown` | 3.11.4 | Markdown to HTML conversion for Python | `40_lang` |
| `python3-markdown-it-py` | 4.3.0 | CommonMark parser for python — what rich renders Markdown with | `40_lang` |
| `python3-markupsafe` | 3.0.4 | Markup-safe string type for XML, HTML and XHTML in Python | `30_foundation` |
| `python3-mdurl` | 0.1.2 | URL parsing and formatting for markdown-it-py | `40_lang` |
| `python3-networkx` | 3.7 | Graphs and networks for python: the structures and the algorithms over them | `40_lang` |
| `python3-openpyxl` | 3.1.5 | Read and write xlsx from python — what visidata opens one with | `42_graphics` |
| `python3-orjson` | 3.13.0 | JSON for Python, written in Rust | `40_lang` |
| `python3-pathvalidate` | 3.3.1 | Validates and sanitises file names and paths for every platform's rules | `40_lang` |
| `python3-pefile` | 2024.8.26 | Read and rewrite the headers of a PE executable, the format of every EFI binary | `40_lang` |
| `python3-pikepdf` | 10.18.4 | qpdf bindings — read and rewrite a PDF without rasterising it | `42_graphics` |
| `python3-pillow` | 13.0.0 | Python imaging library | `42_graphics` |
| `python3-pillow-heif` | 1.9.0 | HEIF and AVIF for Pillow, through libheif | `42_graphics` |
| `python3-platformdirs` | 4.14.9 | Where a python program's config, cache and data directories are | `40_lang` |
| `python3-ply` | 3.11 | Lex and yacc for python — libcamera generates its control tables with it | `40_lang` |
| `python3-protobuf` | 7.36.2 | Protocol Buffers runtime for Python, with the upb C extension | `40_lang` |
| `python3-psutil` | 7.2.2 | Processes, CPU, memory, disks and network from python | `40_lang` |
| `python3-psycopg2` | 2.9.13 | The PostgreSQL adapter for Python, over libpq | `41_system` |
| `python3-pydantic-core` | 2.46.5 | pydantic's validation core, in Rust — pinned to the version pydantic names | `40_lang` |
| `python3-pyemf3` | 3.3 | Pure-Python Enhanced Metafile writer, for Veusz's EMF export | `40_lang` |
| `python3-pyenchant` | 3.3.0 | Python bindings for the Enchant spell-checking library | `41_system` |
| `python3-pygments` | 2.21.0 | Python syntax highlighter | `30_foundation` |
| `python3-pyicu` | 2.17 | ICU bindings for Python: collation, transliteration, locale-aware formatting | `40_lang` |
| `python3-pyparsing` | 3.3.3 | Grammar-based text parsing — matplotlib's mathtext and fontconfig patterns | `40_lang` |
| `python3-pypdfium2` | 5.15.2 | Python bindings to PDFium — render, read and edit a PDF from Python | `42_graphics` |
| `python3-pytz` | 2026.6 | The Olson time zone database for python datetime | `40_lang` |
| `python3-pyxdg` | 0.28 | The freedesktop.org base directories, desktop entries, menus and icon themes in Python | `41_system` |
| `python3-qrcode` | 8.2 | QR code generator for python, as text or as an image | `42_graphics` |
| `python3-referencing` | 0.37.0 | JSON reference resolution across JSON Schema dialects, under jsonschema | `40_lang` |
| `python3-rich` | 15.0.0 | Colour, tables and progress bars in a terminal, for python programs | `40_lang` |
| `python3-rpds-py` | 2026.9.1 | Persistent data structures in Rust, under jsonschema's referencing | `40_lang` |
| `python3-ruamel-yaml` | 0.19.1 | YAML 1.2 loader and dumper for python that keeps comments and key order through a round trip | `40_lang` |
| `python3-scour` | 0.38.2 | SVG optimiser — the scour command and Inkscape's Optimized SVG output | `40_lang` |
| `python3-send2trash` | 2.2.0 | Send files to the freedesktop.org trash instead of deleting them | `40_lang` |
| `python3-six` | 1.17.0 | Python 2 and 3 compatibility shims — python-dateutil imports it | `40_lang` |
| `python3-sphinx` | 9.2.0 | Documentation generator — the manual pages of LLVM, CMake, mpd and flashrom | `30_foundation` |
| `python3-tinycss2` | 1.5.1 | CSS parser for Python — Inkscape's extension library reads style with it | `40_lang` |
| `python3-typing-extensions` | 4.16.0 | Backported and experimental type hints for Python's typing module | `40_lang` |
| `python3-uharfbuzz` | 0.57.0 | Cython bindings to HarfBuzz — text shaping from Python | `42_graphics` |
| `python3-wcwidth` | 0.9.6 | The column width of a Unicode string in a terminal | `40_lang` |
| `python3-yaml` | 6.0.4 | Python bindings for YAML, using libyaml | `30_foundation` |
| `python3-yapps` | 2.2.0 | Yet Another Python Parser System, the yapps2 LL(1) parser generator | `40_lang` |
| `python3-yt-dlp-ejs` | 0.9.0 | yt-dlp's JavaScript challenge solver for YouTube, run by an external JavaScript runtime | `40_lang` |
| `python3-zope-interface` | 8.7 | Interfaces for Python: declared contracts that objects provide and adapters look up | `40_lang` |
| `python3-zstandard` | 0.25.0 | Python bindings for the zstd library | `40_lang` |

### python-net

python3-* HTTP, web-framework, TLS-trust and network-stack modules. 25 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-asgiref` | 3.13.0 | ASGI specification helpers and sync/async adapters for Python | `40_lang` |
| `python3-beautifulsoup4` | 4.15.0 | Lenient HTML and XML parsing, for nbconvert and toot | `40_lang` |
| `python3-blinker` | 1.9.0 | In-process object-to-object and broadcast signalling for Python | `40_lang` |
| `python3-certifi` | 2026.11.20 | The CA bundle python libraries look for by name | `30_foundation` |
| `python3-charset-normalizer` | 3.5.3 | Character encoding detection for undeclared text | `40_lang` |
| `python3-flask` | 3.1.3 | Flask, a WSGI web application framework for Python | `40_lang` |
| `python3-flask-cors` | 6.0.5 | Cross-origin resource sharing (CORS) headers for Flask applications | `40_lang` |
| `python3-html5lib` | 1.1 | An HTML parser following the WHATWG HTML specification, for Python | `40_lang` |
| `python3-httplib2` | 0.32.1 | An HTTP client with caching, keep-alive and digest authentication | `40_lang` |
| `python3-hyperlink` | 21.0.0 | Immutable URL objects for Python, with parsing, joining and IRI to URI conversion | `40_lang` |
| `python3-idna` | 3.21 | Internationalised domain names in applications (IDNA 2008 and UTS #46) | `40_lang` |
| `python3-itsdangerous` | 2.2.0 | Cryptographically signed serialisation of data for passing through untrusted channels | `40_lang` |
| `python3-lxmf` | 1.3.2 | Store-and-forward messaging over Reticulum, and the lxmd propagation node | `40_lang` |
| `python3-meshtastic` | 2.7.11 | Meshtastic LoRa mesh client — text and position messages | `40_lang` |
| `python3-pysocks` | 1.7.1 | SOCKS4 and SOCKS5 proxy client module for Python sockets and urllib | `40_lang` |
| `python3-requests` | 2.34.2 | HTTP client library for Python | `40_lang` |
| `python3-rns` | 1.6.2 | Reticulum encrypted mesh networking over LoRa, packet radio, WiFi or anything that carries bytes | `40_lang` |
| `python3-soupsieve` | 4.1.4 | CSS selectors for Beautiful Soup | `40_lang` |
| `python3-truststore` | 0.10.5 | Verify TLS against the system certificate store through the ssl module | `40_lang` |
| `python3-twisted` | 26.10.0 | Event-driven networking engine for Python: TCP, UDP, TLS, HTTP, SSH, DNS and mail protocols | `40_lang` |
| `python3-urllib3` | 2.8.0 | HTTP client with connection pooling, retries and TLS verification | `40_lang` |
| `python3-waitress` | 3.0.2 | Waitress, a pure-Python production WSGI server | `40_lang` |
| `python3-webencodings` | 0.6.1 | The WHATWG Encoding standard's labels and legacy decoders, for Python | `40_lang` |
| `python3-werkzeug` | 3.1.9 | Werkzeug, the WSGI toolkit under Flask: request, response, routing and a development server | `40_lang` |
| `python3-ytmusicapi` | 1.12.3 | Unofficial YouTube Music API for Python: search, library, playlists and uploads | `40_lang` |

### python-sci

python3-* science, numerics, astronomy and geo modules. 13 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-astropy-iers-data` | 0.2026.12.7.0.34.41 | The IERS Earth-orientation and leap-second tables astropy reads, frozen at release | `40_lang` |
| `python3-contourpy` | 1.4.0 | Contour lines and filled contours over a 2D grid — matplotlib's contouring | `41_system` |
| `python3-cycler` | 0.12.1 | Composable style cycles — matplotlib's property cycle | `40_lang` |
| `python3-gmpy2` | 2.3.2 | Multiple-precision integers, rationals, reals and complex numbers from python, through GMP, MPFR and MPC | `40_lang` |
| `python3-h5py` | 3.16.0 | HDF5 files from Python as numpy arrays, for Veusz's HDF5 import | `41_system` |
| `python3-iminuit` | 2.33.0 | Minuit2 minimiser and error analysis from Python, for Veusz's fitting | `41_system` |
| `python3-jplephem` | 2.24 | Reads JPL ephemeris kernels for planetary positions | `41_system` |
| `python3-kiwisolver` | 1.5.1 | Cassowary constraint solver — matplotlib's layout engine | `40_lang` |
| `python3-mpmath` | 1.4.1 | Arbitrary-precision floating point — sympy computes numerically through it | `40_lang` |
| `python3-owslib` | 0.36.0 | Python client for OGC web services (WMS, WFS, WCS, CSW, OGC API), for QGIS MetaSearch | `40_lang` |
| `python3-pyerfa` | 2.0.1.5 | The python binding for ERFA — fundamental astronomy, and astropy's floor | `41_system` |
| `python3-sgp4` | 2.27 | SGP4 satellite orbit propagation from a TLE | `41_system` |
| `python3-shapely` | 2.2.0 | Planar geometry (points, lines, polygons and their set operations) over GEOS, for Python | `41_system` |

### python-gui

python3-* GUI toolkit, desktop and D-Bus bindings. 17 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-cairo` | 1.29.2 | Cairo drawing for Python, and the cairo half of PyGObject | `42_graphics` |
| `python3-dasbus` | 1.7 | D-Bus library for Python on top of GLib's GDBus, which Orca talks through | `42_graphics` |
| `python3-dbus` | 1.5.1 | The libdbus bindings for Python that system-config-printer and PyQt6's D-Bus main loop use | `41_system` |
| `python3-gobject` | 3.58.1 | GObject introspection bindings: GLib, GTK and every introspected library, from Python | `42_graphics` |
| `python3-kivy` | 2.3.1 | Python UI framework drawing with OpenGL through SDL2 | `42_graphics` |
| `python3-opengl` | 3.1.10 | The OpenGL, GLU and GLUT bindings for Python, loaded through ctypes | `42_graphics` |
| `python3-pyatspi` | 2.58.2 | The AT-SPI2 accessibility API as a Python module, over Atspi's introspection | `42_graphics` |
| `python3-pyqt5` | 5.15.11 | Python bindings for Qt 5, which GNU Radio's gr-qtgui and the Qt 5 Python tools are written in | `43_toolkits` |
| `python3-pyqt5-sip` | 12.20.1 | The sip runtime module every PyQt5 extension is linked through | `41_system` |
| `python3-pyqt6` | 6.12.1 | Python bindings for Qt 6, which Calibre, Anki, QGIS, Picard and git-cola are written in | `43_toolkits` |
| `python3-pyqt6-sip` | 13.13.1 | The sip runtime module every PyQt6 extension is linked through | `41_system` |
| `python3-pyqt6-webengine` | 6.140.1 | QtWebEngine from Python, for the Calibre viewer, Anki and Spyder | `43_toolkits` |
| `python3-pyqtgraph` | 0.14.0 | Fast plotting and image display for Python on Qt and NumPy | `43_toolkits` |
| `python3-qtpy` | 2.4.3 | One Qt import layer over PyQt6, for git-cola and Spyder | `43_toolkits` |
| `python3-urwid` | 5.2.1 | Console user interface library for python | `41_system` |
| `python3-wxpython` | 4.2.5 | The wxWidgets GTK 3 toolkit for Python programs such as CHIRP and Pronterface | `43_toolkits` |
| `python3-xlib` | 0.33 | The X11 client protocol implemented in pure Python | `41_system` |

### python-dev

python3-* Jupyter, kernel, language-server and debugger modules. 14 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-cloudpickle` | 3.1.3 | Pickling of functions and classes, which Spyder's kernel sends variables with | `40_lang` |
| `python3-comm` | 0.2.3 | The Jupyter comm protocol for kernel-side widgets | `41_system` |
| `python3-debugpy` | 1.8.22 | The Debug Adapter Protocol server for Python, behind the debuggers of Spyder and the IPython kernel | `40_lang` |
| `python3-ipykernel` | 6.31.0 | The IPython kernel for Jupyter, under JupyterLab and Spyder | `41_system` |
| `python3-jupyter-client` | 8.10.0 | The Jupyter messaging protocol and kernel manager | `41_system` |
| `python3-jupyter-core` | 5.9.1 | Jupyter's paths, configuration and the jupyter command | `41_system` |
| `python3-jupyterlab-pygments` | 0.3.0 | Pygments highlighting in JupyterLab's colours, for nbconvert | `40_lang` |
| `python3-lsp-ruff` | 2.3.4 | Ruff's diagnostics, fixes and formatting inside the Python language server | `41_system` |
| `python3-lsp-server` | 1.15.0 | The Python language server, with Pylint, flake8, Rope, YAPF and Black | `41_system` |
| `python3-nbconvert` | 7.17.2 | Notebooks to HTML, PDF, Markdown and scripts, with nbformat and nbclient | `41_system` |
| `python3-nest-asyncio` | 1.6.0 | Re-entrant asyncio event loops, which ipykernel runs cells in | `40_lang` |
| `python3-pygccxml` | 3.0.2 | C++ declarations from CastXML as a Python object tree | `40_lang` |
| `python3-pyzmq` | 27.3.0 | Python bindings for ZeroMQ, the transport of Jupyter kernels | `41_system` |
| `python3-tornado` | 6.6.2 | The asynchronous web server and networking library under Jupyter | `40_lang` |

### python-hw

python3-* hardware, serial, USB, instrument, CAN and device-protocol modules. 14 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `python3-adafruit-nrfutil` | 0.5.3.post16 | Serial DFU flasher for nRF52 boards; rnodeconf flashes RAK4631, T-Echo and Heltec T114 RNodes with it | `40_lang` |
| `python3-cantools` | 45.2.0 | Decode a live candump into named signals, and generate the MCU-side C | `42_graphics` |
| `python3-esptool` | 5.7.0 | Talk to the ESP8266 and ESP32 ROM bootloader over serial | `40_lang` |
| `python3-evdev` | 2.0.0 | Linux input events from python — reads keyboards and mice and creates virtual ones through uinput | `41_system` |
| `python3-obd` | 0.7.3 | Reads and clears engine fault codes over an ELM327 OBD-II adapter | `40_lang` |
| `python3-pyarcus` | 5.12.0 | Python bindings for the Arcus socket Cura talks to CuraEngine through | `41_system` |
| `python3-pynest2d` | 5.11.0.alpha0 | Python bindings for libnest2d, the build-plate arranger in Cura | `41_system` |
| `python3-pysavitar` | 5.12.0 | Python bindings for Savitar, Cura's 3MF reader and writer | `41_system` |
| `python3-pyserial` | 3.5 | Serial port access from Python | `40_lang` |
| `python3-pyudev` | 0.24.5 | libudev from python — lists devices and watches them come and go | `41_system` |
| `python3-pyusb` | 1.3.1 | USB access from python through libusb — what pyvisa-py opens a USB instrument with | `41_system` |
| `python3-pyuvula` | 1.1.0 | UV unwrapping and projection for Cura's paint tool, with its Python module | `41_system` |
| `python3-pyvisa` | 1.16.2 | VISA instrument-automation API for Python, with no NI-VISA dependency | `40_lang` |
| `python3-pyvisa-py` | 0.8.1 | The pure-python VISA backend — USB, TCPIP and serial with no vendor library | `41_system` |

### perl-cpan

The perl interpreter and every perl-* CPAN module. 20 ports.

| Port | Version | Description | Phase |
|---|---|---|---|
| `perl` | 5.44.0 | The Perl programming language | `30_foundation` |
| `perl-authen-sasl` | 2.2100 | SASL authentication framework for perl | `40_lang` |
| `perl-class-inspector` | 1.36 | Get information about a perl class and its structure | `30_foundation` |
| `perl-crypt-urandom` | 0.55 | The operating system's cryptographic random source for perl | `40_lang` |
| `perl-db-file` | 1.861 | Perl access to Berkeley DB hash, btree and recno files (DB_File) | `41_system` |
| `perl-digest-hmac` | 1.05 | Keyed-hashing for message authentication (HMAC) in perl | `40_lang` |
| `perl-file-homedir` | 1.006 | Find the home and XDG user directories of the current or another user, in pure perl | `40_lang` |
| `perl-file-sharedir` | 1.118 | Locate per-distribution and per-module shared files of perl modules | `30_foundation` |
| `perl-file-sharedir-install` | 0.14 | Install shared files of a perl distribution — the configure-time half of File::ShareDir | `30_foundation` |
| `perl-file-which` | 1.27 | Find the full path of an executable on PATH, in pure perl | `40_lang` |
| `perl-font-ttf` | 1.07 | Read, edit and write TrueType and OpenType font tables from perl | `40_lang` |
| `perl-io-socket-ssl` | 2.099 | TLS sockets for perl, over Net::SSLeay | `40_lang` |
| `perl-io-string` | 1.08 | Emulate a file handle over an in-memory string in perl | `40_lang` |
| `perl-mime-base32` | 1.303 | Base32 encoding and decoding for perl (MIME::Base32) | `40_lang` |
| `perl-net-ssleay` | 1.96 | OpenSSL bindings for perl | `40_lang` |
| `perl-parse-yapp` | 1.21 | An LALR parser generator in perl — samba builds its IDL compiler with it | `40_lang` |
| `perl-uri` | 5.40 | URI class for Perl | `40_lang` |
| `perl-xml-parser` | 2.61 | Expat-based XML parser module for perl | `30_foundation` |
| `perl-xml-simple` | 2.25 | Perl module that reads and writes XML as nested data structures (config files especially) | `40_lang` |
| `perl-yaml-tiny` | 1.77 | Read and write a subset of YAML in pure perl | `40_lang` |

## KDOS's own programs

These are the programs KDOS writes itself, filed under `src/` by [area](glossary.md#area).

Three directories there have no recipe. `src/system/kinstall-core` is the installer's back end, which
`kdos-installer` compiles in. `src/devtools` holds the two tools that run on the build host: the build
orchestrator, and the version checker behind `ports/update`. `src/libs` holds the libraries these
programs compile in.

### src/system

The system layer: the package manager, the files KDOS ships from `fs/`, the `kdos` command and its
services, [packs](glossary.md#pack) and [boxes](glossary.md#box), the installer, and the two books.
11 ports. Phases `40_lang` to `60_kernel` can build them.

| Port | Version | Description | Phase |
|---|---|---|---|
| `kdos-appbox` | 1.3.0 | KDOS alien app runtime and appbox manager | `43_toolkits` |
| `kdos-base-files` | 0.5.0 | The files KDOS ships from fs/ — the boot scripts, /etc's defaults and the desktop's | `41_system` |
| `kdos-boxinit` | 0.1.0 | pid 1 inside a pack box, in place of distrobox-init | `41_system` |
| `kdos-boxsock` | 0.2.0 | Per-launcher tagged Wayland socket in a box's private runtime directory — the security-context-v1 engine | `42_graphics` |
| `kdos-doc` | 1.0.0 | The KDOS book as HTML, kdos(7), kdos-doc and a manual page per kdos-* command | `41_system` |
| `kdos-installer` | 5.0 | KDOS installer — the terminal wizard and the headless backend, C with no libraries | `41_system` |
| `kdos-kfs` | 1.0.0 | KDOS from Scratch, the build book, as HTML and one PDF | `41_system` |
| `kdos-kpkg` | 1.0.0 | kpkg, the KDOS package manager, and what puts a package's /etc defaults in place | `41_system` |
| `kdos-pack` | 0.1.0 | Build, sign, index and delta packs | `41_system` |
| `kdos-stubld` | 0.1.0 | What answers a program built for glibc: why it cannot start here, and that a box runs it | `41_system` |
| `kdos-tools` | 1.3.0 | KDOS system tools — kdos, services, getty, slots, fetch | `42_graphics` |

### src/art

The look of the system: icons, wallpapers, sounds, the login screen, the boot
[splash](glossary.md#splash) and the demo. 8 ports. Phases `40_lang` to `60_kernel` can build them.

| Port | Version | Description | Phase |
|---|---|---|---|
| `kdos-addons` | 1.0.0 | KDOS's curated offline add-ons — wallpapers, Plasma and Konsole colour schemes, KWin scripts and widgets | `50_desktop` |
| `kdos-bb` | 1.3.0 | The AAlib demo, hard-forked and rebranded, with a threaded mixer | `41_system` |
| `kdos-icons` | 20261028 | KDOS icon themes — the KDOS marks over Breeze, following the accent | `41_system` |
| `kdos-sddm-theme` | 1.0.0 | KDOS login screen for SDDM — the Breeze greeter in the accent, with the KDOS mark | `50_desktop` |
| `kdos-sounds` | 1.0.0 | KDOS sound theme — the machine's synthesised voices under their freedesktop names | `43_toolkits` |
| `kdos-splash` | 1.2 | Boot splash drawn on the framebuffer — a fade from black, or Phosphor mode's CRT power-on | `41_system` |
| `kdos-theme` | 2.0.0 | KDOS identity generators — KDE colour schemes, editor themes, Konsole, qt5ct, wallpapers, greeter palette | `41_system` |
| `kdos-wallpapers` | 1.0.0 | KDOS wallpapers — the mark in each accent, dark and light, as Plasma wallpaper packages | `41_system` |

### src/desktop

KDOS's parts of the [Plasma](glossary.md#plasma) desktop: settings pages, widgets,
[KWin](glossary.md#kwin) effects and scripts, the [Discover](glossary.md#discover) and
[KRunner](glossary.md#krunner) plugins, the [global themes](glossary.md#global-theme), the Welcome
Center pages and the graphical installer. 25 ports. Only `50_desktop` can build them, because
they need KWin, Plasma and Discover, which it installs.

| Port | Version | Description | Phase |
|---|---|---|---|
| `kcm-kdos-boxes` | 1.0.0 | Boxes — the application that makes and looks after them, and the System Settings page of what each may reach, both over kdos-box | `50_desktop` |
| `kcm-kdos-firewall` | 1.0.0 | System Settings Firewall and Encrypted DNS pages, and the prompt that offers to let a blocked program in | `50_desktop` |
| `kcm-kdos-health` | 1.0.0 | Health page of Info Center and System Settings, and the KDOS rows of About this System | `50_desktop` |
| `kcm-kdos-look` | 1.0.0 | System Settings KDOS Look page — one accent everywhere, and Phosphor mode | `50_desktop` |
| `kcm-kdos-system` | 1.0.0 | System Settings page for the A/B system slots — which version starts, its trial, and where updates come from | `50_desktop` |
| `kded-kdos` | 1.0.0 | KDOS kded6 module — keeps the accent in step with Plasma, offers sets found on sticks, starts Samba for a login that can share folders, restarts a stopped plasmashell | `50_desktop` |
| `kdos-about` | 1.0.0 | About KDOS — the release, the licence of every package, and the projects it is made from | `50_desktop` |
| `kdos-appimage` | 1.0.0 | AppImages — the question before one is installed, and their pictures in Dolphin | `50_desktop` |
| `kdos-discover` | 0.1.0 | Discover backend for packs, boxes and ports, and the A/B update tray notifier | `50_desktop` |
| `kdos-installer-gui` | 1.0.0 | Install KDOS — the graphical installer, a Kirigami front end over kinstall | `50_desktop` |
| `kdos-kwin-motion` | 1.0.0 | KDOS CRT motion for KWin — windows unfold and fold, the splash powers on, logout powers down | `50_desktop` |
| `kdos-migrate` | 1.0.0 | Move from Windows — files, bookmarks and Firefox profiles, and an answer to a Windows program | `50_desktop` |
| `kdos-notice` | 0.1.0 | The system's notices in Plasma: restarts after an update, CVEs, the trial slot, a rollback, memory kills, missing firmware; confirms a booted slot | `50_desktop` |
| `kdos-plasma-look` | 1.0.0 | KDOS Modern for Plasma — eight global themes, the kdos Plasma style, the desks, KSplash | `50_desktop` |
| `kdos-runner` | 0.1.0 | KDOS in KRunner: kdos verbs, favourites, routes, packs on the boot medium, shortcuts, the offline library and the local model | `50_desktop` |
| `kdos-transcribe` | 1.0.0 | Transcribe in the file manager's menu for audio and video, offline, while a speech model is installed | `50_desktop` |
| `kdos-webapps` | 1.0.0 | Web Apps — a web site as an application, with its own window and menu entry | `50_desktop` |
| `kdos-welcome` | 1.0.0 | The KDOS tour in Welcome Center — accessibility, accent, Phosphor mode, desk, hardware, system, help and program-group pages | `50_desktop` |
| `kio-library` | 1.0.0 | library:/, the offline library as a folder, its Places entry and the menu's Library category | `50_desktop` |
| `ksystemstats-kdos` | 1.0.0 | KDOS sensors for System Monitor: boxes, energy by application, the A/B slots; the KDOS Meters face and page | `50_desktop` |
| `kwin-effect-kdos-keys` | 1.0.0 | KDOS key card for KWin — every global shortcut on one searchable card, on Meta+F1 and Meta+/ | `50_desktop` |
| `kwin-script-kdos-runraise` | 1.0.0 | KDOS run-or-raise for KWin — one key per terminal program raises its Konsole window or opens one | `50_desktop` |
| `kwin-script-kdos-window-memory` | 1.0.0 | KDOS window memory for KWin — a program's window opens where its last one closed | `50_desktop` |
| `plasmoid-kdos-checklist` | 1.0.0 | First-run checklist that ticks itself: the org.kdos.checklist QML module and its tray entry | `50_desktop` |
| `plasmoid-kdos-privacy` | 1.0.0 | Privacy lamps for the system tray: microphone, camera and screen, naming the program and its box | `50_desktop` |

### src/daemons

Programs that run in the background as root, except `kdos-mdnsd`, which drops to `nobody`.
7 ports, built by `50_desktop`.

| Port | Version | Description | Phase |
|---|---|---|---|
| `kdos-energyd` | 0.2.0 | Relative per-app Energy Impact from RAPL, attributed by container | `50_desktop` |
| `kdos-mdnsd` | 0.2.1 | DNS answers for .local host names, asked of Avahi | `50_desktop` |
| `kdos-oomd` | 0.2.0 | PSI-triggered memory-pressure killer that spares the desktop | `50_desktop` |
| `kdos-packd` | 0.1.0 | Mounts packs, composes box root filesystems, verifies signatures | `50_desktop` |
| `kdos-powerd` | 0.2.0 | The firewall's named services and the look of the machine before a login, for a desktop that is not root | `50_desktop` |
| `kdos-settingsd` | 0.1.0 | hostname1, timedate1, locale1 and encrypted DNS on the system bus, over the files KDOS keeps | `50_desktop` |
| `kdos-sysupdated` | 0.1.0 | org.freedesktop.sysupdate1 and io.kdos.Slots1 over the A/B root slots, for Discover | `50_desktop` |

## The application-developer platform

No port in the tree uses these libraries. KDOS builds them for programs you write yourself. Install one
with its headers by `sudo kdos update install --dev <port>`.

| Port | Shelf | Platform |
|---|---|---|
| `glog` | `devlibs` | C++ logging |
| `goocanvas` | `graphics-libs` | GTK 3 canvas |
| `gtkmm4` | `gtk` | GTK 4 from C++ |
| `gumbo-parser` | `formats` | HTML5 parsing in C |
| `libdbusmenu-lxqt` | `qt-extra` | Qt 6 tray-icon menus |
| `libetpan` | `mail` | Mail protocols in C |
| `libgrapheme` | `i18n` | Unicode segmentation in C |
| `libspelling` | `spelling` | GTK 4 spell checking |
| `libxdg-basedir` | `base-libs` | XDG base directories in C |
| `qt5-qtquickcontrols2` | `qt5` | Qt 5 Quick Controls 2 |
| `rttr` | `devlibs` | C++ run-time reflection |
| `sdl3-mixer` | `game-libs` | SDL 3 audio mixing |
| `webkitgtk6` | `web-engines` | The GTK 4 web view |

`testing/bookcounts.py` fails when a port here gains a user in the tree. Take it out of this table then.

## Ports named in more than one list

`20_selfhost` installs the first compilers and their tools. `30_foundation` names them again, so that one
whose recipe changed is rebuilt before anything uses it. A port whose recipe is unchanged is skipped.

| Port | Named by | Installed by |
|---|---|---|
| `binutils` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `diffutils` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `fortify-headers` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `gawk` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `gcc` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `m4` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `musl` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `tar` | `20_selfhost`, `30_foundation` | `20_selfhost` |
| `zlib` | `20_selfhost`, `30_foundation` | `20_selfhost` |

## See also

- [Packaging](../03-architecture/packaging.md) — recipes, shelves, phase lists and the `group =` key
- [The build system](../05-developer/build-system.md) — how a phase runs
- [Writing ports](../05-developer/writing-ports.md) — every recipe key, and how to add a port
- [Build troubleshooting](../05-developer/build-troubleshooting.md) — when a port fails to build
- [Repository layout](repository-layout.md) — where `ports/`, `script/` and `src/` sit

<!-- book-nav -->
---

*Part VI — Reference, chapter 38.* Previous: [37. Testing](../05-developer/testing.md) · [Contents](../README.md) · Next: [39. Command index](command-index.md)
