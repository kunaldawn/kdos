# Seeding the theme

This page explains why a new account on KDOS looks right from its first login, before anyone has
opened a settings page. Read it if you change the default accent, or if a new home or the login
screen comes up in the wrong colours.

An [accent]{.idx} is one of KDOS's named colour sets (see
[accent](../../kdos/06-reference/glossary.md#accent) in the glossary). Every KDOS colour scheme,
terminal palette and boot theme is generated from it. A new account starts with Plasma, Konsole,
Qt 5 applications and the terminal programs all in the default accent.

Most of what makes that happen is already on disk:

- The colour schemes, global themes, Konsole profiles and qt5ct palettes are installed under
  `/usr/share` by [kdos-plasma-look](#port-kdos-plasma-look) and [kdos-theme](#port-kdos-theme).
  qt5ct is the tool that gives Qt 5 applications their colours.
- The global theme that the first login applies comes from `/etc/xdg/kdeglobals`.

Two things are left that a home directory must carry itself: the accent's name, and the files of
the programs that read only a home.

`script/phases/70_image/050_theme.sh` writes those into `/etc/skel`. `/etc/skel` is the template
directory whose contents are copied into each new home, and [070_user.sh](070-user.md) makes every
home from it. The script is one [step](../17-appendices/glossary.md#step) of the image
[phase](../17-appendices/glossary.md#phase). In order, the step:

1. checks that the accent it seeds is the one compiled into libkcolor, the KDOS library that holds
   the accents' colours;
2. writes the theme into `/etc/skel`, and checks what it wrote and the contrast of every installed
   colour scheme;
3. seeds the login screen's look into the `sddm` account's home;
4. rebuilds two shared indexes that `fs/` feeds.

## The accent check

<!-- kfs:include script/phases/70_image/050_theme.sh lines=31-36 pin=8a2745828c13 -->

This check makes sure the build and KDOS's own programs agree on which accent is the default.

`kdos-bootctl theme --print` prints the [theme]{.idx} block that Limine, the boot loader, uses for
an accent. You can call it two ways:

- With no name, it uses libkcolor's compiled default, `KCOL_DEFAULT_ID`.
- With a name, it uses that accent.

The step runs it both ways and compares the results. Identical output for the two means
[KDOS_ACCENT](intro.md#the-environment) is the compiled default. Different output stops the phase.

The two must agree because they are used in different places. A program of KDOS's own that has no
accent configured uses the compiled default. The files seeded here use `KDOS_ACCENT`. Were they
different, the medium would seed one accent while every unconfigured program picked the other. The
desktop would then change colour the first time anything was opened, which looks like a fault in
that program.

## Writing the theme into /etc/skel

<!-- kfs:include script/phases/70_image/050_theme.sh lines=43-45 pin=3184cbaf816a -->

`kdos theme <accent>` is the command a user runs to switch accents (see
[Theming](../../kdos/02-user-guide/theming.md)). Here the step runs the same command, with `HOME`
and the three XDG directories pointed into `/etc/skel`. Those are the environment variables that
tell a program where a user's configuration, cache and data live. The command therefore writes
into the template exactly what it would write into a home.

It runs outside a session, which means no desktop is running for it to talk to. So no Plasma call
is made, and the global theme is left for the first login to apply.

Two details decide what ends up in the template:

- **The global theme key is left out.** [KConfig](../../kdos/06-reference/glossary.md#kconfig),
  the library behind KDE settings files, writes no key whose value `/etc/xdg/kdeglobals` already
  gives. So the home's `kdeglobals` stays without `LookAndFeelPackage` here. Because the key is
  absent from the home, the accent the installer writes to `/etc/xdg/kdeglobals` reaches a new
  account.
- **No lock-screen file is written.** `XDG_CONFIG_DIRS` is unset, so the cascade holds no
  lock-screen picture, and `kdos theme` writes none. The cascade is the series of directories
  KConfig merges a settings file from. The template carries no `kscreenlockerrc`, and a new home
  takes its lock screen from the shipped `/usr/share/kdos/xdg/kscreenlockerrc`.

The seeded files are therefore the same, byte for byte, as those of a `kdos theme` to the same
accent.

## The files it checks

<!-- kfs:include script/phases/70_image/050_theme.sh lines=46-68 pin=93a53891309f -->

After writing the theme, the step reads back what it wrote. A value that is not the one asked for
stops the phase. The stop comes either through `set -e`, the shell option that ends a script when a
command fails, or through an explicit `FATAL` message. The checks run in this order:

| Check | What it protects |
|:--|:--|
| `.config/kdos/accent` names the accent | The KDOS accent the terminal programs and `kdos theme` read |
| `kreadconfig6`, through the cascade a login reads, answers `org.kdos.<accent>.desktop` | The global theme Plasma applies at the first login, and with it the colour scheme, icons, fonts and wallpaper |
| `.config/qt5ct/qt5ct.conf` names a KDOS palette the image carries | Qt 5 applications, which have no Plasma platform theme and reach the accent only through qt5ct |
| `kdos-theme contrast` over every `KDOS*.colors` | Every installed colour scheme clears the contrast floors; a palette edit that drops a role under 4.5:1 stops the image here |

## The login screen's look

<!-- kfs:include script/phases/70_image/050_theme.sh lines=70-96 pin=1bd98d0d94a8 -->

This part makes the login screen wear the accent from the first boot.

The [SDDM](../../kdos/06-reference/glossary.md#sddm) greeter (the login screen) runs as the `sddm`
account, and the KDOS greeter theme takes its look from that account's home:

- the colour scheme, Plasma style and cursor from `~/.config/kdeglobals`, `plasmarc` and
  `kcminputrc`;
- its background from `~/kdos-background.png`.

[kdos-plasma-look](#port-kdos-plasma-look) builds one such set per accent into
`/usr/share/kdos/greeter/<accent>/`. Who copies a set into place depends on the machine:

- On an installed machine, the installer copies the installed accent's set, and `kdos theme` later
  replaces it through `kdos-powerd`, one of KDOS's root daemons.
- On the live medium nothing chooses an accent, so this step copies the default accent's set into
  `/var/lib/sddm`.

A set missing a file stops the phase, in the same way that `kdos-powerd` refuses a half set.

The home and everything in it are handed to the `sddm` account, because the greeter's
[KWin](../../kdos/06-reference/glossary.md#kwin), the program that draws its screen, writes its
output configuration into `~/.config`.

Finally the step writes the default accent's name to `/etc/kdos/accent`. That file is the machine's
record of the accent the splash and the login screen wear. `kdos-powerd` and the installer rewrite
it later. The Look and About pages read it to say what the screens before login wear.

## The two shared indexes

<!-- kfs:include script/phases/70_image/050_theme.sh lines=106-127 pin=fbcf29e8da8b -->

`fs/` ships two kinds of file that reach their readers only through an index, a file built from
all the others in a directory:

- **GSettings defaults.** GSettings is the settings system that GTK applications read. KDOS's
  defaults for it are in `fs/usr/share/glib-2.0/schemas/90_kdos.gschema.override`. They take
  effect only once [`glib-compile-schemas`]{.idx} has written `gschemas.compiled`.
- **Desktop entries.** A desktop entry is a `.desktop` file that describes a program to the
  desktop's menus. The desktop entries `fs/` ships are the `kdos-*` handlers. They reach
  `kdos-appbox open` and Plasma's Open With only through
  [`/usr/share/applications/mimeinfo.cache`]{.idx}, which `update-desktop-database` writes.

kpkg, the KDOS package manager, rebuilds both whenever a package installs into those directories. A
build that changes only `fs/` installs no package, so kpkg never does. The step therefore rebuilds
both itself from what the directories hold.

The step skips a rebuild in these cases:

- Either index is skipped when the tool that writes it is not installed.
- The desktop index is also skipped when `/usr/share/applications` does not exist.
- The schema index is also skipped when there is no schema to compile. `glib-compile-schemas` then
  writes no index at all, and the `test -s` after it would stop the phase.

## What it leaves

When the step finishes, the image holds:

- the seeded files under `/etc/skel`, which `070_user.sh` copies into `/home/kdos` and which
  `useradd -m` copies into an account made later;
- the greeter's set in `/var/lib/sddm`, owned by `sddm`;
- `/usr/share/glib-2.0/schemas/gschemas.compiled` and `/usr/share/applications/mimeinfo.cache`,
  rewritten.

## See also

- [Theming](../../kdos/02-user-guide/theming.md): the accents, how to switch them, and which program reads which file
- [kdos theme](../../kdos/04-programs/kdos-command.md#kdos-theme): the command this step runs
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): the indexes kpkg rebuilds on install

<!-- book-nav -->
---

*Part XV. The image, chapter 370.* Previous: [369. Stamping the build identity](045-identity.md) · [Contents](../README.md) · Next: [371. The udev hardware database](060-udev-hwdb.md)
