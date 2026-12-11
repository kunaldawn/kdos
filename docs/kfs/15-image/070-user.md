# Creating the homes

A home is the directory where one user keeps their own files and settings. This page explains how
the build makes the home of the image's user account. Read it if you add a file to `/etc/skel`, or
if a home on the live medium is missing a folder or holds a file it should not.

`fs/etc/passwd` declares the accounts the image ships. One of them is for a person: `kdos`, whose
home is `/home/kdos`. The build copies the repository's `fs/` directory into the system, but the
home cannot come from there, for two reasons:

- git records no owner and no empty directory;
- the `fs/` copy runs in `10_bootstrap`, before any package exists.

`script/phases/70_image/070_user.sh` therefore makes the home here, from [`/etc/skel`]{.idx}.
`/etc/skel` is the template directory: its contents are copied into each new home. The step runs
only after every package and the theme have written their part of that template.

The step does two smaller jobs as well:

- it sets the modes git cannot carry on two mail files (a mode is the set of permission bits that
  says who may read, write or run a file);
- it removes the backups of the account files.

## Fixing /etc/skel first

The template is put right before anything is copied from it. The first fix is to the modes of two
mail files:

<!-- kfs:include script/phases/70_image/070_user.sh lines=33-35 pin=7063b9f1910c -->

`.msmtprc` is the settings file of msmtp, which sends mail. `.mbsyncrc` is the settings file of
mbsync, which copies mailboxes between a mail server and the disk. Both hold, or will hold, a
password or the command that prints one.

git records only the execute bit, so the `fs/` copy lands them at mode 644, which lets every user
read them. Mode 600 lets only the owner read and write the file. msmtp refuses to send through an
`.msmtprc` that has a `password` line and is not mode 600.

Both files are set to 600 here, after every package phase, because a port may install one of these
paths as well.

aerc is a terminal mail client. Its `accounts.conf` is not shipped, so the loop above does not
name it: aerc's own wizard writes it at 600 on first run.

The second fix removes empty directories from the template's `.config`:

<!-- kfs:include script/phases/70_image/070_user.sh lines=43-45 pin=13c08bfb9ae1 -->

The `fs/` manifest is the record the build keeps of every path `fs/` provided. The build uses it
to remove files that `fs/` has dropped. It never removes the directory that a removal emptied.
git cannot carry an empty directory, so an empty directory under
[`/etc/skel/.config`]{.idx} is never one `fs/` asked for. Left alone it would be copied into every
home.

Only `.config` is pruned. The generated icon and theme trees have empty directories that belong
there.

## The account backups

The step then deletes four backup files that would otherwise carry password hashes onto the image:

<!-- kfs:include script/phases/70_image/070_user.sh lines=52-52 pin=42eca05132f9 -->

shadow is the package that provides the tools for managing accounts. Its tools write
[`/etc/passwd-`]{.idx}, `group-`, `shadow-` and `gshadow-` beside each file they change. Those
copies carry the password hashes of the accounts as the build left them. A password hash is the
scrambled form in which a password is stored. The image ships none of these four files.

## Each home

The rest of the step is a loop that makes one home for each ordinary account. It starts by
choosing which accounts qualify:

<!-- kfs:include script/phases/70_image/070_user.sh lines=54-60 pin=48067c085e2e -->

The loop reads `/etc/passwd`, the file that lists every account with its numeric user ID (UID),
group ID (GID) and home directory. It makes a home for each ordinary account: a numeric UID from
1000 to 65533, with a home directory named. It skips the service accounts, below 1000, and any UID
from 65534 up. On a KDOS root the only account that qualifies is `kdos`.

<!-- kfs:include script/phases/70_image/070_user.sh lines=62-79 pin=31653ab661cc -->

The home is made again from nothing on every run. In the build tree it is an artifact, something
the build produces: the template plus the directories below. `cp -r` overwrites but never
deletes, so a home kept from an earlier build would ship every file and directory the template or
the list has since dropped. One
example is a boxed-application launcher that [030_launchers.sh](030-launchers.md) renamed in
`/etc/skel`: the old name would stay, and the menu would then list the application twice.

Deleting the home first matters in two ways:

- Anything edited by hand in the home is gone at the next image build. The home is written into
  the root the step runs in: the [image stage](017-stage.md), or `build/fs` under
  `KDOS_IMAGE=full`.
- The step checks the path before it deletes. A home that is not one directory directly under
  `/home` stops the build before anything is removed.

<!-- kfs:include script/phases/70_image/070_user.sh lines=98-103 pin=fd6cfeb3e20e -->

git cannot carry these directories either, so they are made here. Each is a directory a program
expects and will not create before its first use:

| Directory | Why it is made |
|---|---|
| The folders `/etc/xdg/user-dirs.defaults` lists (`Desktop`, `Downloads`, `Documents` and the rest) | The first Plasma login's `xdg-user-dirs-update` records them in `~/.config/user-dirs.dirs`, and Dolphin's Places shows them from the start |
| `Pictures/Screenshots` | Where Spectacle saves |
| `Mail` | notmuch and mbsync both name it, and both report an error rather than create it |
| `.local/share/calendars/personal` | The one empty calendar under the `.local/share/calendars/*` glob khal's shipped configuration reads; without it, `khal import` has no calendar to write into |
| `.local/share/addressbooks/personal` | The address book khard's configuration names. It is kept out of `.local/share/contacts`, because Akonadi's default address book claims that directory and everything in it. |
| `.local/bin`, `.local/share/applications` | A user's own commands and desktop entries |

<!-- kfs:include script/phases/70_image/070_user.sh lines=105-106 pin=f4b559a1f5cc -->

The copy gives the two mail files the template's mode, 600. The whole home is then given to the
account's UID and GID, so the account owns every file in it. The home directory itself is mode
0700, which lets only its owner open it.

## Why it runs here

The step runs after [030_launchers.sh](030-launchers.md) and [050_theme.sh](050-theme.md), because
both write into `/etc/skel`. Anything written into `/etc/skel` after this step reaches no home on
the image.

## What it leaves

When the step has finished, the image has:

- `/home/kdos`, owned by `kdos` (1000:1000) and mode 0700, holding a copy of `/etc/skel` and the
  empty directories above;
- [`/etc/skel/.msmtprc`]{.idx} and `.mbsyncrc` at 600;
- no `/etc/passwd-`, `group-`, `shadow-` or `gshadow-`.

## See also

- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): how `fs/` is copied, and the trees `/etc/skel` owns
- [Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups): accounts on the running system
- [Modes and owners git cannot carry](../03-bootstrap/000-file-system.md#modes-and-owners-git-cannot-carry): what the bootstrap sets instead

<!-- book-nav -->
---

*Part XV. The image, chapter 372.* Previous: [371. The udev hardware database](060-udev-hwdb.md) · [Contents](../README.md) · Next: [373. The manual index](080-whatis.md)
