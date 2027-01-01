# KDOS from Scratch

This book gives the commands. It is for two kinds of reader: someone who wants to build KDOS from
its source code, and someone who looks after a running KDOS machine. For the first it shows the
build [phase](../kdos/06-reference/glossary.md#phase) by phase and package by package. A phase is
one stage of the build. For the second it covers the upkeep of a machine, one task at a time.

It is the second of KDOS's two books. [The KDOS book](../kdos/README.md) explains what each part
of the system is and why it was chosen. Where the two books cover the same ground, this one links
to the other rather than repeating it.

Where to start depends on what you are doing:

- **Running or administering a KDOS machine.** Go straight to
  [Part XVI, System administration](16-wiki/intro.md). Each of its chapters is one self-contained
  task, so you can read only the one you need. They cover services, boot, storage, security,
  networking, hardware, packages, the desktop and troubleshooting.
- **Building KDOS yourself.** Read the [front matter](00-front/intro.md) first, then Parts I to XV
  in order. Each part is one stage of the build. The first prepares the host, which is the machine
  you build on. The last writes the ISO, a disc image file.
- **Looking up one package.** From Part V to Part XIV, each phase's part has a chapter for each
  [shelf](../kdos/06-reference/glossary.md#shelf), the subject directory a package is filed under.
  The bootstrap packages of Part III, such as musl libc, Bash, GCC and kpkg, each have a chapter of
  their own. A package's page or card gives its version, sources, dependencies, patches, how it is
  built and installed, and what it installs.
  [Reading a package page](00-front/reading-a-package-page.md) explains the layout.
- **Looking something up.** [Part XVII, Appendices](17-appendices/intro.md) holds the reference
  material: the canonical build shapes, a glossary of build flags, build times, licences and a
  glossary of terms.

**Edition.** The edition tells you which state of the source tree your copy of the book describes.
The book always matches the source tree it was rendered from. Rendering means turning the book's
source files into the HTML and PDF you read. The edition line on the book's title page names the
KDOS version, the edition, the commit and that commit's date. A commit is one recorded state of
the source tree in git, the version control system. The edition is named in one of three ways:

- a commit carrying a `v*` release tag renders as the *release edition* of that tag;
- any other commit renders as the *development edition*;
- setting `KDOS_EDITION` when rendering names the edition outright.

The book published on [kdos.dev](https://kdos.dev/kfs/) is rendered from `main`, so it is the
development edition. Every KDOS release carries the PDF and HTML of its own commit. That is the
edition that matches the system the release ships.

**How it is made.** The book has two kinds of page, and they are written in different ways:

- The narrative chapters are written by hand under `docs/kfs/`.
- The package pages are generated. `make book` writes each one from its
  [recipe](../kdos/06-reference/glossary.md#recipe), the files that describe how to build one
  package, every time the book is rendered. A package page therefore cannot describe a recipe
  other than the one in the tree.

Sizes, build times and installed contents come from a snapshot of a built tree kept under
`docs/kfs/data/`. `make book-data` refreshes that snapshot after a build.

## Contents

This list names every part and hand-written chapter, in reading order, numbered as the rendered
book numbers them. The package pages are generated when the book is rendered, so each phase's part
lists its generated chapters, one per shelf, without links.

<!-- testing/booknav.py --write writes the list between the book-contents markers. -->

<!-- book-contents -->

### [Front matter](00-front/intro.md)

- [Preface](00-front/preface.md)
- [Typographical conventions](00-front/conventions.md)
- [Reading a package page](00-front/reading-a-package-page.md)

### [Part I. Preparing](01-preparing/intro.md)

1. [The build host and the builder image](01-preparing/host-container.md)
2. [Sources and the archive](01-preparing/sources.md)
3. [The fs/ overlay](01-preparing/fs-overlay.md)
4. [The build tree](01-preparing/build-tree.md)
5. [kdosbuild](01-preparing/kdosbuild.md)

### [Part II. The cross toolchain](02-cross/intro.md)

6. [Cross binutils](02-cross/binutils.md)
7. [Cross GCC, pass 1](02-cross/gcc.md)

### [Part III. The bootstrap](03-bootstrap/intro.md)

8. [The file system](03-bootstrap/000-file-system.md)
9. [Linux API headers](03-bootstrap/010-linux-headers.md)
10. [musl libc](03-bootstrap/020-musl-libc.md)
11. [libstdc++](03-bootstrap/030-libstdcxx.md)
12. [Ncurses](03-bootstrap/040-ncurses.md)
13. [Xz](03-bootstrap/050-xz.md)
14. [Gzip](03-bootstrap/060-gzip.md)
15. [Tar](03-bootstrap/061-tar.md)
16. [Coreutils](03-bootstrap/062-coreutils.md)
17. [Diffutils](03-bootstrap/063-diffutils.md)
18. [Findutils](03-bootstrap/064-findutils.md)
19. [Gawk](03-bootstrap/065-gawk.md)
20. [Grep](03-bootstrap/066-grep.md)
21. [Patch](03-bootstrap/067-patch.md)
22. [Sed](03-bootstrap/068-sed.md)
23. [Readline](03-bootstrap/070-readline.md)
24. [Bash](03-bootstrap/080-bash.md)
25. [Binutils](03-bootstrap/090-binutils.md)
26. [GCC](03-bootstrap/100-gcc.md)
27. [Make](03-bootstrap/110-make.md)
28. [kpkg](03-bootstrap/120-kpkg.md)
29. [kinstall](03-bootstrap/130-kinstall.md)
30. [What the bootstrap leaves](03-bootstrap/what-you-have.md)

### [Part IV. The chroot and kpkg](04-chroot/intro.md)

31. [Entering the chroot](04-chroot/entering.md)
32. [Anatomy of a kpkg install](04-chroot/kpkg-install.md)

### [Part V. Self-hosting](05-selfhost/intro.md)

Chapters 33–38, the generated package chapters, one per shelf: `base`, `base-libs`, `toolchain`, `devlibs`, `archiver`, `math`.

### [Part VI. The build foundation](06-foundation/intro.md)

Chapters 39–59, the generated package chapters, one per shelf: `base`, `base-libs`, `auth`, `toolchain`, `buildtools`, `lang`, `vcs`, `doctools`, `devlibs`, `formats`, `database`, `archiver`, `crypto`, `containers`, `net-libs`, `i18n`, `math`, `python`, `python-libs`, `python-net`, `perl-cpan`.

### [Part VII. Compilers](07-compilers/intro.md)

Chapters 60–63, the generated package chapters, one per shelf: `toolchain`, `buildtools`, `lang`, `doctools`.

### [Part VIII. Languages](08-lang/intro.md)

Chapters 64–76, the generated package chapters, one per shelf: `toolchain`, `buildtools`, `lang`, `devtools`, `vcs`, `doctools`, `python`, `python-libs`, `python-net`, `python-sci`, `python-dev`, `python-hw`, `perl-cpan`.

### [Part IX. System](09-system/intro.md)

Chapters 77–173, the generated package chapters, one per shelf: `base`, `base-libs`, `auth`, `boot`, `toolchain`, `buildtools`, `lang`, `devtools`, `editors`, `doctools`, `devlibs`, `formats`, `database`, `archiver`, `shells`, `cli`, `files`, `sysmon`, `hardware`, `input`, `mobile`, `disk`, `filesystem`, `optical`, `crypto`, `security`, `containers`, `virt`, `net-libs`, `network`, `net-diag`, `servers`, `transfer`, `mail`, `chat`, `browsers`, `web-engines`, `x11`, `wl`, `gpu`, `graphics-libs`, `image-libs`, `graphics`, `3d`, `cad`, `fabrication`, `fonts`, `themes`, `xdg`, `accessibility`, `i18n`, `spelling`, `gtk`, `qt-extra`, `kf6`, `kde`, `toolkits`, `audio-io`, `audio-codecs`, `audio-dsp`, `music-libs`, `music-players`, `video-libs`, `media-frameworks`, `video-tools`, `game-libs`, `games-action`, `games-shooter`, `games-strategy`, `games-rpg`, `games-board`, `emulators`, `libretro`, `education`, `office`, `documents`, `pim`, `printing`, `math`, `sci-libs`, `astronomy`, `bioscience`, `gis`, `eda`, `embedded`, `sdr-hw`, `sdr`, `hamradio`, `ai`, `python-libs`, `python-sci`, `python-gui`, `python-dev`, `python-hw`, `perl-cpan`, `src-art`, `src-system`.

### [Part X. The graphics stack](10-graphics/intro.md)

Chapters 174–226, the generated package chapters, one per shelf: `base`, `boot`, `lang`, `devtools`, `doctools`, `devlibs`, `formats`, `sysmon`, `hardware`, `input`, `mobile`, `security`, `virt`, `net-libs`, `net-diag`, `servers`, `browsers`, `x11`, `wl`, `gpu`, `graphics-libs`, `image-libs`, `3d`, `cad`, `fabrication`, `xdg`, `accessibility`, `gtk`, `audio-io`, `audio-dsp`, `music-libs`, `music-players`, `video-libs`, `media-frameworks`, `video-players`, `game-libs`, `games-shooter`, `games-rpg`, `documents`, `printing`, `sci-libs`, `astronomy`, `bioscience`, `gis`, `eda`, `sdr`, `hamradio`, `ai`, `python`, `python-libs`, `python-gui`, `python-hw`, `src-system`.

### [Part XI. Toolkits](11-toolkits/intro.md)

Chapters 227–281, the generated package chapters, one per shelf: `auth`, `devtools`, `vcs`, `editors`, `shells`, `files`, `disk`, `optical`, `crypto`, `security`, `containers`, `virt`, `net-diag`, `transfer`, `mail`, `web-engines`, `graphics-libs`, `image-libs`, `graphics`, `cad`, `fabrication`, `fonts`, `themes`, `xdg`, `spelling`, `gtk`, `qt6`, `qt5`, `qt-extra`, `kf6`, `kde`, `toolkits`, `audio-io`, `audio-dsp`, `music-players`, `media-frameworks`, `video-players`, `game-libs`, `education`, `office`, `documents`, `pim`, `printing`, `math`, `astronomy`, `bioscience`, `gis`, `eda`, `sdr`, `hamradio`, `ai`, `python-libs`, `python-gui`, `src-art`, `src-system`.

### [Part XII. Applications](12-apps/intro.md)

Chapters 282–343, the generated package chapters, one per shelf: `devtools`, `vcs`, `editors`, `doctools`, `database`, `archiver`, `shells`, `cli`, `files`, `sysmon`, `hardware`, `mobile`, `disk`, `optical`, `security`, `containers`, `virt`, `net-diag`, `transfer`, `mail`, `chat`, `browsers`, `graphics-libs`, `image-libs`, `graphics`, `3d`, `cad`, `fabrication`, `fonts`, `themes`, `xdg`, `accessibility`, `i18n`, `spelling`, `kde`, `audio-io`, `studio`, `music-players`, `media-frameworks`, `video-players`, `video-tools`, `games-action`, `games-shooter`, `games-strategy`, `games-rpg`, `games-board`, `emulators`, `libretro`, `education`, `office`, `documents`, `pim`, `printing`, `math`, `astronomy`, `gis`, `eda`, `embedded`, `sdr-hw`, `sdr`, `hamradio`, `ai`.

### [Part XIII. The desktop](13-desktop/intro.md)

Chapters 344–358, the generated package chapters, one per shelf: `auth`, `sysmon`, `hardware`, `input`, `disk`, `filesystem`, `security`, `transfer`, `graphics`, `xdg`, `kde`, `printing`, `src-art`, `src-daemons`, `src-desktop`.

### [Part XIV. The kernel](14-kernel/intro.md)

359. [Configuring the kernel](14-kernel/configuring.md)
360. [Building the kernel](14-kernel/building.md)
361. [Installing the kernel](14-kernel/installing.md)

Chapters 362–363, the generated package chapters, one per shelf: `boot`, `devtools`.

### [Part XV. The image](15-image/intro.md)

364. [The binary host](15-image/010-binhost.md)
365. [The package store](15-image/015-pkgstore.md)
366. [The image stage](15-image/017-stage.md)
367. [The account numbers](15-image/018-accounts.md)
368. [Cleaning up the root](15-image/020-cleanup.md)
369. [The application launchers](15-image/030-launchers.md)
370. [Sweeping orphaned packages](15-image/040-orphans.md)
371. [Stamping the build identity](15-image/045-identity.md)
372. [Seeding the theme](15-image/050-theme.md)
373. [The udev hardware database](15-image/060-udev-hwdb.md)
374. [Creating the homes](15-image/070-user.md)
375. [The manual index](15-image/080-whatis.md)
376. [The font cache](15-image/085-fontcache.md)
377. [The software catalogue](15-image/086-swcatalog.md)
378. [The image gates](15-image/087-gates.md)
379. [The image ledger](15-image/088-ledger.md)
380. [The initramfs](15-image/090-initramfs.md)
381. [The initramfs init](15-image/091-initramfs-init.md)
382. [The pack store and the base pack](15-image/100-packs.md)
383. [The recipe tree and the source offer](15-image/105-ports.md)
384. [The /etc release lists](15-image/108-etc-pristine.md)
385. [The ISO](15-image/110-iso.md)
386. [The offline media](15-image/112-offline.md)
387. [The SDK image](15-image/115-sdk.md)

### [Part XVI. System administration](16-wiki/intro.md)

#### System

388. [Init and runlevels](16-wiki/init-and-runlevels.md)
389. [Services](16-wiki/services.md)
390. [Writing a service](16-wiki/writing-a-service.md)
391. [Timers](16-wiki/timers.md)
392. [Logs](16-wiki/logs.md)
393. [Modules and sysctl](16-wiki/modules-and-sysctl.md)
394. [zram and swap](16-wiki/zram-and-swap.md)
395. [Out of memory](16-wiki/out-of-memory.md)
396. [Time and NTP](16-wiki/time-and-ntp.md)
397. [Locale and console](16-wiki/locale-and-console.md)
398. [Users and groups](16-wiki/users-and-groups.md)

#### Boot

399. [Boot menu and kernel parameters](16-wiki/boot-menu-and-kernel-parameters.md)
400. [The initramfs and the rescue shell](16-wiki/initramfs-and-rescue.md)
401. [Microcode and firmware](16-wiki/microcode-and-firmware.md)
402. [A/B slots and rollback](16-wiki/ab-slots-and-rollback.md)
403. [Live persistence](16-wiki/live-persistence.md)

#### Storage

404. [Filesystems and fstab](16-wiki/filesystems-and-fstab.md)
405. [Storage and removable media](16-wiki/storage-and-removable-media.md)
406. [Encrypted root](16-wiki/encrypted-root.md)
407. [LVM and RAID](16-wiki/lvm-and-raid.md)
408. [Disk health](16-wiki/disk-health.md)
409. [Backups](16-wiki/backups.md)

#### Security

410. [sudo, PAM and polkit](16-wiki/sudo-pam-polkit.md)
411. [Login and autologin](16-wiki/login-and-autologin.md)
412. [Screen lock](16-wiki/screen-lock.md)
413. [Fingerprints, FIDO keys and smart cards](16-wiki/fingerprint-fido-smartcards.md)
414. [Firewall](16-wiki/firewall.md)
415. [SSH server](16-wiki/ssh-server.md)
416. [Signing keys and trust](16-wiki/signing-keys-and-trust.md)

#### Networking

417. [NetworkManager](16-wiki/networkmanager.md)
418. [DNS](16-wiki/dns.md)
419. [VPN](16-wiki/vpn.md)
420. [Mobile broadband](16-wiki/mobile-broadband.md)
421. [Access point](16-wiki/access-point.md)
422. [Wireless regulatory domain](16-wiki/wireless-regulatory-domain.md)
423. [File sharing](16-wiki/file-sharing.md)
424. [Avahi and mDNS](16-wiki/avahi-and-mdns.md)

#### Hardware

425. [udev and device groups](16-wiki/udev-and-device-groups.md)
426. [Bluetooth](16-wiki/bluetooth.md)
427. [Printing and scanning](16-wiki/printing-and-scanning.md)
428. [Audio](16-wiki/audio.md)
429. [Displays and scaling](16-wiki/displays-and-scaling.md)
430. [Graphics drivers](16-wiki/graphics-drivers.md)
431. [Power management](16-wiki/power-management.md)
432. [Laptops](16-wiki/laptops.md)
433. [Firmware updates](16-wiki/firmware-updates.md)

#### Packages and applications

434. [kpkg](16-wiki/kpkg.md)
435. [Updating](16-wiki/updating.md)
436. [Local rebuilds and kdos march](16-wiki/local-rebuilds-and-march.md)
437. [Packs](16-wiki/packs.md)
438. [Boxes](16-wiki/boxes.md)
439. [Containers](16-wiki/containers.md)
440. [Virtual machines](16-wiki/virtual-machines.md)

#### Desktop

441. [Session and environment](16-wiki/session-and-environment.md)
442. [Shortcuts and window rules](16-wiki/shortcuts-and-window-rules.md)
443. [The panel and the launcher](16-wiki/panel-and-launcher.md)
444. [Xwayland and X11 applications](16-wiki/xwayland-and-x11-apps.md)
445. [Input methods](16-wiki/input-methods.md)
446. [Fonts and theming](16-wiki/fonts-and-theming.md)
447. [Accessibility](16-wiki/accessibility.md)
448. [Portals and screen sharing](16-wiki/portals-and-screen-sharing.md)

#### Troubleshooting

449. [Diagnostics](16-wiki/diagnostics.md)
450. [Desktop troubleshooting](16-wiki/desktop-troubleshooting.md)
451. [Recovering an unbootable system](16-wiki/recovering-an-unbootable-system.md)

### [Part XVII. Appendices](17-appendices/intro.md)

452. [Canonical build shapes](17-appendices/build-shapes.md)
453. [Flag glossary](17-appendices/flag-glossary.md)
454. [Build times](17-appendices/sbu.md)
455. [Licences](17-appendices/licences.md)
456. [Glossary](17-appendices/glossary.md)

<!-- /book-contents -->

## See also

- [The KDOS book](../kdos/README.md): the first book, and the authority on how KDOS works
- [How KDOS is built](../kdos/05-developer/how-kdos-is-built.md): the whole build told once, from start to finish
- [Writing ports](../kdos/05-developer/writing-ports.md): the recipe format that every package page is generated from
