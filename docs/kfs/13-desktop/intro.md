# The desktop

<!-- kfs:phase 50_desktop -->

`50_desktop` builds everything you see from the login screen on. That is KDE
[Plasma](../../kdos/06-reference/glossary.md#plasma): the login screen [SDDM]{.idx}, the
[compositor]{.idx} KWin, the Plasma shell, System Settings, the [input method]{.idx} and Discover.
KDOS's own Plasma code and its daemons are built here too.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf), with KDOS's own ports
last. Within a shelf they are in the order kpkgdepends builds them.

## Why the desktop is a phase of its own

<!-- kfs:include script/phases/50_desktop/packages.txt lines=13-18 pin=f578e095ae03 -->

Qt, KDE Frameworks and the Plasma libraries that applications link are in
[Part XI](../11-toolkits/intro.md).

KDOS's desktop code and daemons can be built in no earlier phase, because only this one searches their
directories:

<!-- kfs:include script/phases/50_desktop/phase.env lines=25-29 pin=7ed612b2a98f -->

So an earlier port must never depend on one of them.
[`testing/phaseclosure.py`]{.idx term="phaseclosure.py"} refuses it.

The list is one file, `script/phases/50_desktop/packages.txt`, with a heading for each shelf. When the
build writes [snapshots](../../kdos/05-developer/build-system.md#snapshots), the one of `44_apps` holds
every application and no desktop, so you can start again from there.

## A tour of the build

### The login screen

[sddm](#port-sddm) shows the login screen and starts the session. The port installs KDOS's own PAM files
for it. [kwallet-pam](#port-kwallet-pam) opens your wallet with the password you log in with.
[Login and autologin](../16-wiki/login-and-autologin.md) says how to change any of this.

### The input method

[fcitx5](#port-fcitx5) lets you type languages that have more characters than a keyboard has keys. Its
engines are ports of their own:

| Language | Ports |
|---|---|
| Chinese | [fcitx5-chinese-addons](#port-fcitx5-chinese-addons), [fcitx5-rime](#port-fcitx5-rime), [fcitx5-chewing](#port-fcitx5-chewing), [fcitx5-table-extra](#port-fcitx5-table-extra) |
| Japanese | [fcitx5-anthy](#port-fcitx5-anthy) |
| Korean | [fcitx5-hangul](#port-fcitx5-hangul) |
| Vietnamese | [fcitx5-unikey](#port-fcitx5-unikey) |
| Sinhala | [fcitx5-sayura](#port-fcitx5-sayura) |
| Indic scripts and many others | [fcitx5-m17n](#port-fcitx5-m17n), [fcitx5-table-other](#port-fcitx5-table-other) |

[fcitx5-configtool](#port-fcitx5-configtool) is the settings page, and
[plasma-keyboard](#port-plasma-keyboard) the on-screen keyboard. The dictionaries are second sources of
the recipes, because the build cannot download them. See
[Input methods](../../kdos/03-architecture/session.md#input-methods).

### KWin and Plasma

[kwin](#port-kwin) is the compositor and window manager. It carries KDOS's patches, which its page lists.
[kscreenlocker](#port-kscreenlocker) locks the screen, and [kscreen](#port-kscreen) sets up displays.

[plasma-workspace](#port-plasma-workspace) is the shell, the start and end of the session, KRunner and
notifications. [plasma-desktop](#port-plasma-desktop) is the panel, the desktop and the Application
Launcher. [systemsettings](#port-systemsettings) shows every settings page.

Other ports of the session:

- Hardware and network: [powerdevil](#port-powerdevil), [plasma-nm](#port-plasma-nm),
  [plasma-pa](#port-plasma-pa), [bluedevil](#port-bluedevil), [plasma-disks](#port-plasma-disks),
  [plasma-thunderbolt](#port-plasma-thunderbolt) and [print-manager](#port-print-manager)
- Permission and software: [polkit-kde-agent-1](#port-polkit-kde-agent-1) asks for the administrator's
  password, [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde) is the [portal]{.idx} backend, and
  [flatpak-kcm](#port-flatpak-kcm) is the Application Permissions page. [discover](#port-discover)
  installs system updates, Flatpaks and firmware.
- Tools: [plasma-systemmonitor](#port-plasma-systemmonitor), [kinfocenter](#port-kinfocenter),
  [spectacle](#port-spectacle) for screenshots, [kup](#port-kup) for backups,
  [plasma-vault](#port-plasma-vault) and [ksshaskpass](#port-ksshaskpass)
- First use: [plasma-setup](#port-plasma-setup) creates the first account, and
  [plasma-welcome](#port-plasma-welcome) is the tour.
- [krohnkite](#port-krohnkite) tiles windows. It is off until you choose the tiling
  [desk](../../kdos/06-reference/glossary.md#desk).

All of them are built without systemd, and [the session](../../kdos/03-architecture/session.md) is
started by Plasma itself.

### KDOS's own artwork and Plasma code

- **The look:** [kdos-plasma-look](#port-kdos-plasma-look) (the colour schemes, the Plasma style and the
  desks), [kdos-sddm-theme](#port-kdos-sddm-theme) and [kdos-addons](#port-kdos-addons), a set of
  wallpapers, schemes and widgets that needs no network
- **Settings pages:** [kcm-kdos-system](#port-kcm-kdos-system) for the two system slots,
  [kcm-kdos-boxes](#port-kcm-kdos-boxes), [kcm-kdos-firewall](#port-kcm-kdos-firewall),
  [kcm-kdos-look](#port-kcm-kdos-look) and [kcm-kdos-health](#port-kcm-kdos-health)
- **In KWin:** [kdos-kwin-motion](#port-kdos-kwin-motion),
  [kwin-effect-kdos-keys](#port-kwin-effect-kdos-keys),
  [kwin-script-kdos-runraise](#port-kwin-script-kdos-runraise) and
  [kwin-script-kdos-window-memory](#port-kwin-script-kdos-window-memory)
- **In the shell:** [kdos-welcome](#port-kdos-welcome),
  [plasmoid-kdos-checklist](#port-plasmoid-kdos-checklist),
  [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy), [kded-kdos](#port-kded-kdos),
  [kdos-runner](#port-kdos-runner), [kdos-notice](#port-kdos-notice),
  [ksystemstats-kdos](#port-ksystemstats-kdos) and [kio-library](#port-kio-library)
- **Programs:** [kdos-migrate](#port-kdos-migrate) (Move from Windows), [kdos-webapps](#port-kdos-webapps)
  (Web Apps), [kdos-about](#port-kdos-about) (the release, the licences and the credits),
  [kdos-transcribe](#port-kdos-transcribe) and the graphical installer,
  [kdos-installer-gui](#port-kdos-installer-gui)
- **In Discover:** [kdos-discover](#port-kdos-discover), for packs, boxes and ports

[The programs](../../kdos/04-programs/README.md) says what each one does.

### The root daemons

[kdos-powerd](#port-kdos-powerd), [kdos-energyd](#port-kdos-energyd), [kdos-oomd](#port-kdos-oomd),
[kdos-packd](#port-kdos-packd), [kdos-settingsd](#port-kdos-settingsd) and
[kdos-sysupdated](#port-kdos-sysupdated) run as root, and are installed in `/usr/sbin`.
[kdos-mdnsd](#port-kdos-mdnsd), which answers `.local` names, opens its port as root and then runs as
`nobody`. [The daemons](../../kdos/04-programs/daemons.md) describes them, and who may ask them what.

### The meta ports

A meta port installs no file. It names other ports, so that one command installs them all:

- [kde-plasma](#port-kde-plasma): the session
- [kde-gear-core](#port-kde-gear-core), [kde-gear-games](#port-kde-gear-games),
  [kde-gear-education](#port-kde-gear-education), [kde-gear-pim](#port-kde-gear-pim),
  [kde-gear-multimedia](#port-kde-gear-multimedia), [kde-gear-graphics](#port-kde-gear-graphics),
  [kde-gear-utilities](#port-kde-gear-utilities) and [kde-gear-devtools](#port-kde-gear-devtools): KDE
  Gear, by kind
- [kde-gear](#port-kde-gear): those eight together
- [kde-all](#port-kde-all): Plasma and all of Gear, so `kpkg install kde-all` adds the whole desktop

Gear is split because a recipe may name at most 128 dependencies.

## Changing a desktop program

An edit to one file in `src/libs` makes every port under `src/` out of date, not only those that use it.
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing) has the command that
rebuilds one program, and the faster way to try it in a running image.

## See also

- [Writing desktop software](../../kdos/05-developer/writing-desktop-software.md): how KDOS's Plasma code is written
- [The desktop: `50_desktop`](../../kdos/05-developer/how-kdos-is-built.md#the-desktop-50_desktop): this phase in the whole build

<!-- book-nav -->
---

*Part XIII. The desktop.* Previous: [Part XII. Applications](../12-apps/intro.md) · [Contents](../README.md) · Next: [Part XIV. The kernel](../14-kernel/intro.md)
