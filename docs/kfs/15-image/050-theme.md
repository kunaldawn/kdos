# Seeding the theme

This step makes a new account, and the login screen, look right from the first start. It writes the
default [accent]{.idx}'s files into `/etc/skel`, which is copied into every new home, and into the home
of the `sddm` account. The colour schemes themselves come from
[kdos-plasma-look](#port-kdos-plasma-look) and [kdos-theme](#port-kdos-theme).

## The accent check

<!-- kfs:include script/phases/70_image/050_theme.sh lines=31-36 pin=8a2745828c13 -->

The accent is named twice: here, as [KDOS_ACCENT](intro.md#the-environment), and in KDOS's programs,
as libkcolor's `KCOL_DEFAULT_ID`. `kdos-bootctl theme --print` uses the second when you give it no
name. The phase stops when they differ. Otherwise a program with no settings of its own would start
in another accent than the desktop around it.

## Writing the theme into /etc/skel

<!-- kfs:include script/phases/70_image/050_theme.sh lines=43-45 pin=3184cbaf816a -->

This is the command you use to change the accent ([Theming](../../kdos/02-user-guide/theming.md)), with
its directories pointed into `/etc/skel`.

It leaves the global theme and the lock screen out, because `/etc/xdg/kdeglobals` and
`/usr/share/kdos/xdg/kscreenlockerrc` already give them. So the accent you choose in the installer,
which goes into `/etc/xdg/kdeglobals`, reaches accounts made later.

## The files it checks

<!-- kfs:include script/phases/70_image/050_theme.sh lines=46-68 pin=93a53891309f -->

The phase stops when one of these is wrong:

| Check | What needs it |
|:--|:--|
| `.config/kdos/accent` names the accent | The terminal programs |
| A new home's global theme is `org.kdos.<accent>.desktop` | Plasma's colours, icons, fonts and wallpaper |
| `qt5ct.conf` names a KDOS palette | Qt 5 applications |
| `kdos-theme contrast` passes every scheme | Readable text. A colour under 4.5:1 stops the image |

## The login screen's look

<!-- kfs:include script/phases/70_image/050_theme.sh lines=81-96 pin=5174982e98a8 -->

The [SDDM](../../kdos/06-reference/glossary.md#sddm) greeter runs as `sddm` and takes its look from that
account's home. `kdos-plasma-look` installs one set of files for each accent. On an installed machine
the installer, and later `kdos theme`, puts the chosen set there. Nobody has chosen one on the live
medium, so the image carries the default. A set with a missing file stops the phase.

The home belongs to `sddm`, because the greeter's compositor saves its screen settings there. The step
also writes the accent's name to `/etc/kdos/accent`, which records what the screens before login wear.

## The two shared indexes

<!-- kfs:include script/phases/70_image/050_theme.sh lines=113-117 pin=892245a054e7 -->

<!-- kfs:include script/phases/70_image/050_theme.sh lines=124-127 pin=523beb0b2b35 -->

`kpkg` rebuilds these indexes when a package adds to them. `fs/` also holds such files, and a build that
changes only `fs/` installs no package, so the step rebuilds both. Without the first, GTK applications
miss KDOS's defaults. Without the second, Open With misses the `kdos-*` entries.

## What it leaves

- the theme's files under `/etc/skel`, which `070_user.sh` copies into `/home/kdos`;
- the greeter's files in `/var/lib/sddm`, and `/etc/kdos/accent`;
- `gschemas.compiled` and `mimeinfo.cache`, both new.

## See also

- [Theming](../../kdos/02-user-guide/theming.md): the accents and how to change them
- [kdos theme](../../kdos/04-programs/kdos-command.md#kdos-theme): the command this step runs
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): what `kpkg` rebuilds

<!-- book-nav -->
---

*Part XV. The image, chapter 374.* Previous: [373. Stamping the build identity](045-identity.md) · [Contents](../README.md) · Next: [375. The udev hardware database](060-udev-hwdb.md)
