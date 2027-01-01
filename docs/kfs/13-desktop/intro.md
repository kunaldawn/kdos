# The desktop

<!-- kfs:phase 50_desktop -->

This part covers the graphical desktop: everything you see from the login screen onwards. On KDOS
that desktop is KDE [Plasma](../../kdos/06-reference/glossary.md#plasma). Read this part if you
are building KDOS and want to know what the desktop is made of and in what order it is built.

The build is divided into [phases](../17-appendices/glossary.md#phase), and each phase installs a
list of [ports](../17-appendices/glossary.md#port). A port is one piece of software as the tree
describes it. This part's phase, `50_desktop`, installs the ports of the desktop:

- the display manager [SDDM]{.idx}, which is the login screen;
- the [compositor]{.idx} KWin, the program that puts every window on the screen;
- the Plasma shell, which draws the panels and the desktop, and its daemons (a daemon is a program
  that runs in the background);
- System Settings;
- the [portal]{.idx} backend, which lets a sandboxed application ask the host for something it
  cannot do itself, such as opening a file chooser;
- the [input method]{.idx}, the program that lets you type languages a keyboard has no keys for,
  with its language engines;
- Discover, KDE's software centre;
- KDOS's own Plasma code from `src/desktop`;
- KDOS's daemons from `src/daemons`;
- the meta ports that name the KDE install set. A meta port only names other ports, so installing
  one installs a whole group.

The sections below first explain why the desktop is a phase of its own, and why those two `src/`
directories are searched here and nowhere else. They then walk through the phase in the order it
builds, with a link to each port's page and to the chapter of *The KDOS book* that describes how
the program behaves.

The package pages follow this introduction. They are grouped into chapters by
[shelf](../17-appendices/glossary.md#shelf), the subject directory a port is filed under, in the
shelves' own order. Within a shelf they are in the order [kpkgdepends]{.idx} builds them.
kpkgdepends is the tool that turns a list of ports into the order they must be installed in.

## Why the desktop is a phase of its own

The phase's package list is the file that names the ports it installs. Its header says what the
phase is for and what it leaves to the phases before it:

<!-- kfs:include script/phases/50_desktop/packages.txt lines=13-18 pin=f578e095ae03 -->

That header decides where the neighbouring pages are:

- The Qt and KDE Frameworks libraries, and the Plasma libraries that applications link, have their
  pages in [Part XI](../11-toolkits/intro.md).
- Wayland's own libraries are in [Part IX](../09-system/intro.md) and
  [Part X](../10-graphics/intro.md). Wayland is the protocol an application uses to hand its
  windows to the compositor.

What is left for this phase is what only the
[session](../../kdos/06-reference/glossary.md#session) needs. A session is the running desktop of
one person who has logged in. The phase table in
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port)
gives exactly that as its rule.

fcitx5, the input method, shows the rule at work. Its dependencies are all installed by the end of
Part XI, so by closure alone it could be built there. (A port's closure is everything it depends
on, directly or through another port.) It is listed here because it is the program on the other
end of KWin's input-method protocol, and the list's comment above it says so.

The programs from `src/` have a stronger reason. Each phase has a [`phase.env`]{.idx} file that
sets its environment, and one of its variables, [`PORT_REPO`]{.idx}, names the directories that
hold ports. This phase's `phase.env` is the only one whose `PORT_REPO` names `src/desktop` and
`src/daemons`:

<!-- kfs:include script/phases/50_desktop/phase.env lines=25-29 pin=7ed612b2a98f -->

kpkg, the package manager that builds and installs ports, looks for a port only in the
repositories `PORT_REPO` names (see
[Where kpkg looks for a port](../../kdos/05-developer/build-system.md#where-kpkg-looks-for-a-port)).
Two things follow:

- No earlier phase can build these programs.
- The check [`testing/phaseclosure.py`]{.idx term="phaseclosure.py"} refuses a port in an earlier
  phase that depends on one of them, since that dependency could only be resolved by a later
  phase's `PORT_REPO`.

KDOS's settings pages, widgets, KWin plugins and Discover backend link libplasma, KWin and
libdiscover, which this phase installs. The daemons are built beside them.

The split also gives the build a restore point. A [snapshot]{.idx} is the archive of a completed
phase's result, which a later build can restore and continue from. The one taken at the end of
`44_apps` holds the whole userland and none of the desktop, so resuming from it re-runs only this
phase, the kernel and the image (see
[The desktop: `50_desktop`](../../kdos/05-developer/how-kdos-is-built.md#the-desktop-50_desktop)).
A userland is the set of programs and libraries that run on top of the kernel.

## The list and its chapters

The list is one file, `script/phases/50_desktop/packages.txt`. A heading of the form
`# <shelf> — <description>` opens each shelf's ports. The headings come in this order:

- `auth`, `sysmon`, `hardware`, `input`, `disk`, `filesystem`, `security`, `transfer`, `graphics`,
  `xdg`, `kde` and `printing` for the upstream ports, the software written outside KDOS;
- `src-art`, `src-desktop` and `src-daemons` for KDOS's own;
- `meta` last, for the ports that only name others.

No name comes before the first heading. Names written there would be the list's
[pinned run]{.idx}, a run of ports whose order a comment fixes, so this list has none (see
[Package lists](../../kdos/05-developer/build-system.md#package-lists)). For the same reason, when
the build runs several ports side by side under
[`kdosbuild --port-jobs`]{.idx term="--port-jobs"}, the phase has no [serial prefix]{.idx}, the
opening stretch of ports that are built one at a time (see
[Building a package phase by level](../../kdos/05-developer/build-system.md#building-a-package-phase-by-level)).

The chapters below follow the ports' own shelves, with the `src-` chapters after the upstream
ones. A meta port sits on the `kde` shelf.

## A tour of the build

kpkgdepends builds the phase in the order the list gives, each port after what it depends on. Read
in that order, the phase falls into six groups.

### The login screen

[sddm](#port-sddm) is the display manager: the program that shows the login screen and starts your
desktop. It is built for Qt 6 with elogind and no systemd. elogind is the service that keeps track
of who is logged in.

SDDM checks a password through PAM, the Linux framework for authentication, and a PAM stack is the
list of checks one program asks for. The port installs three PAM stacks of KDOS's own, `sddm`,
`sddm-autologin` and `sddm-greeter`, in place of upstream's; the page explains each line.

[kwallet-pam](#port-kwallet-pam) opens the user's wallet with the password typed at the greeter,
which is the login screen itself. The greeter's theme, [kdos-sddm-theme](#port-kdos-sddm-theme),
is in the `src-art` group below.

How SDDM is started and when it gives way to a text prompt is in
[Login and autologin](../16-wiki/login-and-autologin.md).

### The input method

[fcitx5](#port-fcitx5) is the input method. It comes with its engines, listed here by the
languages they handle:

- [libime](#port-libime) and [fcitx5-chinese-addons](#port-fcitx5-chinese-addons) for Chinese;
- [anthy-unicode](#port-anthy-unicode) and [fcitx5-anthy](#port-fcitx5-anthy) for Japanese;
- [libhangul](#port-libhangul) and [fcitx5-hangul](#port-fcitx5-hangul) for Korean;
- [fcitx5-m17n](#port-fcitx5-m17n) over [m17n-lib](#port-m17n-lib) and [m17n-db](#port-m17n-db)
  for the Indic scripts and the rest of m17n's languages;
- the tables of [fcitx5-table-other](#port-fcitx5-table-other) and
  [fcitx5-table-extra](#port-fcitx5-table-extra);
- [fcitx5-sayura](#port-fcitx5-sayura) for Sinhala;
- [fcitx5-unikey](#port-fcitx5-unikey) for Vietnamese;
- [fcitx5-rime](#port-fcitx5-rime) over [librime](#port-librime) and [rime-data](#port-rime-data),
  and [fcitx5-chewing](#port-fcitx5-chewing) over [libchewing](#port-libchewing), for more
  Chinese.

After the engines come [fcitx5-qt](#port-fcitx5-qt), [fcitx5-gtk](#port-fcitx5-gtk) and
[fcitx5-configtool](#port-fcitx5-configtool). [plasma-keyboard](#port-plasma-keyboard) is the
on-screen keyboard.

fcitx5 is built for Wayland only, with no X11 frontend and no systemd.

Its build would download data at build time. The build runs inside the
[chroot](../17-appendices/glossary.md#chroot), the tree being built entered as if it were the
whole system, and the chroot cannot download. So the recipe declares the data archive as a second
source, and `build.sh` puts it where the download would have written it. libime and the Chinese
engine carry their dictionaries the same way.

How KWin relays the input method to applications is in
[Input methods](../../kdos/03-architecture/session.md#input-methods).

### KWin and Plasma

The `kde` section is the session itself.

[kwin](#port-kwin) is the compositor and window manager, with Xwayland for X11 clients.
[Xwayland](../../kdos/06-reference/glossary.md#xwayland) lets a program written for X11, the older
Linux display system, run on a Wayland desktop.

[kglobalacceld](#port-kglobalacceld), [kscreenlocker](#port-kscreenlocker),
[aurorae](#port-aurorae), [knighttime](#port-knighttime) and [kscreen](#port-kscreen) are the
parts it loads or serves. KWin carries KDOS patches, each with its `Subject:` line on the kwin
page.

The shell and System Settings come next:

- [plasma-workspace](#port-plasma-workspace) is `plasmashell`, the session's start and end,
  KRunner and the notifications. `plasmashell` is the program of the Plasma shell, and
  [KRunner](../../kdos/06-reference/glossary.md#krunner) is Plasma's search and command line;
- [plasma-desktop](#port-plasma-desktop) is the panel and desktop containments and Kickoff. A
  containment is an area of the shell that holds widgets, and Kickoff is the application menu;
- [milou](#port-milou) is KRunner's results view;
- [systemsettings](#port-systemsettings) hosts every settings page.

The rest of the section is the session's tools, services and applets:
[kde-cli-tools](#port-kde-cli-tools), [kmenuedit](#port-kmenuedit),
[kactivitymanagerd](#port-kactivitymanagerd), [kwrited](#port-kwrited),
[polkit-kde-agent-1](#port-polkit-kde-agent-1), [powerdevil](#port-powerdevil),
[plasma-nm](#port-plasma-nm), [plasma-pa](#port-plasma-pa), [bluedevil](#port-bluedevil),
[kde-gtk-config](#port-kde-gtk-config), [kdeplasma-addons](#port-kdeplasma-addons),
[plasma-browser-integration](#port-plasma-browser-integration), [discover](#port-discover),
[sddm-kcm](#port-sddm-kcm), [plasma-setup](#port-plasma-setup),
[plasma-welcome](#port-plasma-welcome) and [krohnkite](#port-krohnkite). krohnkite is the
auto-tiling script. It is off by default, and the tiling desk turns it on. A
[desk](../../kdos/06-reference/glossary.md#desk) is one of the three panel layouts KDOS offers.

Every one of them is built with its systemd parts turned off or removed, and the classic session
start is the only one; the pages say how. In the classic start, Plasma's own `plasma_session`
starts the parts of the session itself, where a systemd user instance would otherwise start them.
How the session starts is in [The session](../../kdos/03-architecture/session.md).

The sections before `kde` hold the Plasma pieces that belong to a subject shelf:

- the system monitor: [ksystemstats](#port-ksystemstats),
  [plasma-systemmonitor](#port-plasma-systemmonitor) and [kinfocenter](#port-kinfocenter);
- [plasma-thunderbolt](#port-plasma-thunderbolt);
- [plasma-disks](#port-plasma-disks);
- [plasma-vault](#port-plasma-vault);
- [ksshaskpass](#port-ksshaskpass);
- the backup tool [kup](#port-kup);
- [spectacle](#port-spectacle);
- under `xdg`, [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde), the portal backend.
  `xdg-desktop-portal` itself was built in Part X.

[print-manager](#port-print-manager) closes the upstream ports.

### KDOS's own artwork and Plasma code

The `src-art` and `src-desktop` sections are KDOS's own. They are Qt 6 and KDE Frameworks code,
QML and generated data. QML is Qt's language for describing a user interface. Each has an ECM
`build.sh` or a short install, and each page shows it. ECM is Extra CMake Modules, the build
helpers KDE software shares.

- the look: [kdos-plasma-look](#port-kdos-plasma-look) (the eight colour schemes and global
  themes, the `kdos` Plasma style, the three desks), [kdos-sddm-theme](#port-kdos-sddm-theme) and
  [kdos-addons](#port-kdos-addons), the offline add-on set;
- System Settings pages: [kcm-kdos-system](#port-kcm-kdos-system) (the two root slots),
  [kcm-kdos-boxes](#port-kcm-kdos-boxes), [kcm-kdos-firewall](#port-kcm-kdos-firewall),
  [kcm-kdos-look](#port-kcm-kdos-look) and [kcm-kdos-health](#port-kcm-kdos-health);
- KWin plugins: [kdos-kwin-motion](#port-kdos-kwin-motion), [kwin-effect-kdos-keys](#port-kwin-effect-kdos-keys),
  [kwin-script-kdos-runraise](#port-kwin-script-kdos-runraise) and
  [kwin-script-kdos-window-memory](#port-kwin-script-kdos-window-memory);
- the shell and its services: [kdos-welcome](#port-kdos-welcome),
  [plasmoid-kdos-checklist](#port-plasmoid-kdos-checklist),
  [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy), [kded-kdos](#port-kded-kdos),
  [kdos-runner](#port-kdos-runner), [kdos-notice](#port-kdos-notice),
  [ksystemstats-kdos](#port-ksystemstats-kdos), [kio-library](#port-kio-library),
  [kdos-transcribe](#port-kdos-transcribe), [kdos-migrate](#port-kdos-migrate) and
  [kdos-webapps](#port-kdos-webapps);
- [kdos-discover](#port-kdos-discover), the Discover backend for packs, boxes and host ports and
  the system-update notifier;
- [kdos-installer-gui](#port-kdos-installer-gui), the graphical installer over the same backend
  as the terminal one.

What each does once it runs is in *The KDOS book*: [The Plasma shell](../../kdos/04-programs/plasma-shell.md),
[KWin](../../kdos/04-programs/kwin.md), [KDOS's settings](../../kdos/04-programs/kdos-settings.md)
and [Discover](../../kdos/04-programs/discover.md).

### The root daemons

The `src-daemons` section holds KDOS's own daemons. Six of them run as root, the administrator
account:
[kdos-powerd](#port-kdos-powerd), [kdos-energyd](#port-kdos-energyd),
[kdos-oomd](#port-kdos-oomd), [kdos-packd](#port-kdos-packd),
[kdos-settingsd](#port-kdos-settingsd) and [kdos-sysupdated](#port-kdos-sysupdated).

- Each is a small C program compiled with `libkbase` and whatever else it needs, and installed in
  `/usr/sbin`.
- The two with a command-line client, `kdos-powerd` and `kdos-energyd`, install that client as a
  link in `/usr/bin` (`kdos-power`, `kdos-energy`) to the same binary.
- They share one shape. Each is a root process under
  [`ksvc supervise`]{.idx term="supervisor (ksvc)"} that owns a socket in `/run` or a name on the
  system bus. It authorises each request by the caller's credentials or through polkit. That
  shape is described in
  [The shape they share](../../kdos/04-programs/daemons.md#the-shape-they-share).

Three terms in that last point need a word each. A socket is an endpoint that another program
connects to when it wants to talk to the daemon. The system bus is the D-Bus message channel on which
system services answer calls. polkit is the service that decides whether a caller may perform a
privileged action.

The seventh, [kdos-mdnsd](#port-kdos-mdnsd), answers `.local` host names from Avahi. It binds
UDP port 5380 on `127.0.0.1` as root, then runs as `nobody`. NetworkManager's dnsmasq forwards
the `local` domain to it (see
[kdos-mdnsd](../../kdos/04-programs/daemons.md#kdos-mdnsd)).

### The meta ports

A meta port has no source and installs no file. It only names other ports in `depends`, the line
of a recipe that lists what the port needs, so `kpkg install kde-all` gives a machine the whole
desktop.

The `meta` section closes the phase with these:

- [kde-plasma](#port-kde-plasma), the session;
- the sets of KDE Gear, KDE's collection of applications: [kde-gear-core](#port-kde-gear-core), [kde-gear-games](#port-kde-gear-games),
  [kde-gear-education](#port-kde-gear-education), [kde-gear-pim](#port-kde-gear-pim),
  [kde-gear-multimedia](#port-kde-gear-multimedia), [kde-gear-graphics](#port-kde-gear-graphics),
  [kde-gear-utilities](#port-kde-gear-utilities) and [kde-gear-devtools](#port-kde-gear-devtools);
- then [kde-gear](#port-kde-gear) and [kde-all](#port-kde-all).

Gear is split by kind because kpkg accepts at most 128 ports on one recipe's `depends` line.

## Changing a desktop program

Read this before you edit one of KDOS's own programs or libraries, because one edit can rebuild
more than you expect.

The build decides whether a port is out of date from its recipe hash, a fingerprint of the port's
build files that changes when they change. Every port under `src/` that has no `source =` counts
the whole of `src/libs` as part of its [recipe]{.idx term="recipe hash"}. An edit to a library
therefore makes every one of them out of date, in this phase and in the userland phases that build
KDOS's own programs (see
[The recipes under src/](../../kdos/03-architecture/packaging.md#the-recipes-under-src)).

The build plan for one program, and the faster loop that puts a rebuilt program into a running
image without packaging a new one, are in
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing).

## Which ports have full pages

Each port's page in this book is one of three kinds, called tiers. Two groups of ports in this
phase are [Tier A]{.idx}: KDOS's own ports other than `kdos-mdnsd`, and the core of the session.
Tier A ports have full pages, `docs/kfs/data/tier-a.txt` names them, and each page carries the
hand-written note beside its recipe (see
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)).

The core of the session here is SDDM, the input method and its engines, KWin, the screen locker,
`plasma-workspace`, `plasma-desktop`, PowerDevil, Discover and the KDE portal backend.

The other ports of the phase, `kdos-mdnsd` among them, are Tier B or C by the general rule.

## See also

- [The programs](../../kdos/04-programs/README.md): every program of KDOS's own and where it is documented
- [The session](../../kdos/03-architecture/session.md): how the programs built here start and fit together
- [Writing desktop software](../../kdos/05-developer/writing-desktop-software.md): how KDOS's Plasma code is written
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part XIV](../14-kernel/intro.md): the next phase

<!-- book-nav -->
---

*Part XIII. The desktop.* Previous: [Part XII. Applications](../12-apps/intro.md) · [Contents](../README.md) · Next: [Part XIV. The kernel](../14-kernel/intro.md)
