# Creating the homes

This step makes `/home/kdos`, the home of the live account, from the template [`/etc/skel`]{.idx}. The
home is not in `fs/`, because git records no owner and no empty directory. To put a file in every new
home, add it to `fs/etc/skel`.

## Fixing /etc/skel first

<!-- kfs:include script/phases/70_image/070_user.sh lines=33-35 pin=7063b9f1910c -->

These two mail settings files can hold a password. git does not record mode 600, so it is set here.
msmtp refuses to send with a password in a file that others can read.

<!-- kfs:include script/phases/70_image/070_user.sh lines=43-45 pin=13c08bfb9ae1 -->

An empty directory under `.config` is left over from a file that `fs/` dropped, and would be copied
into every home.

## The account backups

<!-- kfs:include script/phases/70_image/070_user.sh lines=52-52 pin=42eca05132f9 -->

The account tools leave these copies beside the files they change. They hold password hashes, so the
image ships none.

## Each home

The step makes a home for each account in `/etc/passwd` with a uid from 1000 to 65533. On KDOS that is
only `kdos`. It stops when a home is not one directory directly under `/home`.

<!-- kfs:include script/phases/70_image/070_user.sh lines=75-79 pin=4aaeac838292 -->

**The old home is deleted first**, so that it keeps nothing the template has dropped. Anything you
changed there by hand is gone at the next image build.

<!-- kfs:include script/phases/70_image/070_user.sh lines=98-106 pin=88356e56bc28 -->

These are directories that programs expect and do not make themselves:

| Directory | Needed by |
|---|---|
| `Desktop`, `Downloads`, `Documents` and the other standard folders | The first login, which records them, and Dolphin's Places |
| `Pictures/Screenshots` | Spectacle saves there |
| `Mail` | notmuch and mbsync |
| `.local/share/calendars/personal` | `khal import`, which needs a calendar to write to |
| `.local/share/addressbooks/personal` | khard. It is not in `.local/share/contacts`, which Akonadi takes for itself |
| `.local/bin`, `.local/share/applications` | Your own commands and menu entries |

Everything in the home belongs to the account, and only the account can open it.

## Why it runs here

[030_launchers.sh](030-launchers.md) and [050_theme.sh](050-theme.md) write into `/etc/skel` and run
first. What is written there after this step reaches no home on the image.

## What it leaves

- `/home/kdos`, mode 0700, with a copy of `/etc/skel` and the directories above;
- [`/etc/skel/.msmtprc`]{.idx} and `.mbsyncrc`, mode 600;
- no `/etc/passwd-`, `group-`, `shadow-` or `gshadow-`.

## See also

- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): how `fs/` is copied
- [Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups): accounts on the running system
- [Modes and owners git cannot carry](../03-bootstrap/000-file-system.md#modes-and-owners-git-cannot-carry): what the bootstrap sets

<!-- book-nav -->
---

*Part XV. The image, chapter 376.* Previous: [375. The udev hardware database](060-udev-hwdb.md) · [Contents](../README.md) · Next: [377. The manual index](080-whatis.md)
