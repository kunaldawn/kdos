# The account numbers

This page explains why the image gives every account a fixed number, and where the numbers come
from. Read it when the image phase stops on an account the table does not name, when you add a
port that makes an account, or when a file on an updated machine belongs to the wrong account.

An account is a line of `/etc/passwd` with a user number, the uid, and a line of `/etc/group` with
a group number, the gid. A file records its owner and group as those numbers, never as names. A
port whose daemon runs as an account of its own makes that account in its `postinstall.sh` with
`useradd -r` and `groupadd -r`. Both take the next free number, so the numbers in `build/fs` follow
the order the build happened to install the ports in, and that order changes from one release to
the next.

**Runs in:** the stage, `build/image-root`, under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** `ports/accounts`, at `/ports`; the root's `/etc/passwd` and `/etc/group`; the owner and
group of every file of the root\
**Writes:** the root's `/etc/passwd` and `/etc/group`, the owner and group of every file whose
account was renumbered, and the image's account list `/usr/share/kdos/accounts-pristine/image`

## Why the numbers are fixed

An [A/B update](../16-wiki/ab-slots-and-rollback.md#updating-through-the-inactive-slot) writes the
new release into the inactive [slot](../17-appendices/glossary.md#slot) and then carries the
machine's accounts into it. The carry merges `/etc/passwd` and `/etc/group` by name: every line of
the running machine, then every line only the slot has, less the accounts the machine removed (see
[The account list](#the-account-list)). The machine keeps its own numbers, while each file of the
slot keeps the number the image gave it.

So a number that moved between releases hands a file to another account. Take `/var/lib/postgres`,
which the image gives to `postgres`:

| | `postgres` | `radicale` |
|---|---|---|
| A machine installed from 0.2 | 987 | 988 |
| A build of 0.3 that installed `postgresql` earlier | 988 | 974 |

After the update the directory is owned by 988, which on that machine is `radicale`. `postgres`
cannot create its cluster in it, and `radicale` can read and write it. An account only the new
slot has keeps the image's number too, even where the machine already gives that number to an
account of its own. Two accounts then share one number, and each can open the other's files.

## The table

`ports/accounts` gives every account the image holds one number, one line each:

```text
user  postgres        987
group postgres        988
```

Three rules keep it right:

- A number a release shipped is never changed or given to another account. The 0.2 accounts keep
  the numbers 0.2's image shipped, and a removed port's line stays, so its number is not reused.
- An account added after 0.2 takes the next free number from 70 up. `useradd -r` and
  `groupadd -r` hand out only numbers from 101 to 999, so no machine's own account can hold one
  below 101.
- The accounts of `fs/etc/passwd` and `fs/etc/group` have the numbers those files give them.

## The step

`script/phases/70_image/018_accounts.sh` hands the stage to `script/lib/accounts.py`:

<!-- kfs:include script/phases/70_image/018_accounts.sh lines=50-50 pin=3c76a1874f2c -->

`apply` works in this order:

1. It reads the table and the root's two account files. An account the root holds and the table
   does not name stops the image, with `<kind> <name> not in /ports/accounts: give each the
   next free number there`.
2. It walks the root without following a link or entering a mount point, and records the owner and
   group of each file once, so a hard link's other names are skipped. A file that carries a POSIX
   ACL stops the image, because an ACL names accounts by number. So does a file owned by a number
   no account names, when the table gives that number to an account.
3. It gives each file whose owner or group moved the new number. It works from the numbers it
   recorded, never from the file as it now is, so two accounts can swap numbers. `chown` clears a
   file's setuid and setgid bits and its capabilities, and the step puts both back.
4. It rewrites `/etc/passwd` and `/etc/group` with the table's numbers, keeping every line's place
   and other fields.

It prints each account it renumbered and each path it re-owned. A stage that already has the
table's numbers prints `every account of / has its number already`.

## The account list

The step then writes the image's [account list]{.idx}, the names of every account the image holds:

<!-- kfs:include script/phases/70_image/018_accounts.sh lines=52-56 pin=a0771455cbbe -->

`accounts.py names` writes one `user <name>` line for each line of `/etc/passwd` and one
`group <name>` for each line of `/etc/group`, after three `#` lines. The list goes into every root
installed from the ISO and every slot written from the release's slot image. An account a list of
the running root names and the running root lacks is one the machine removed: the installer
renames the live account `kdos` to the owner's name, or drops it on an OEM install, and an owner
may remove any other. When an update arms the next slot, the carry adds no entry for such an
account to any of the six account files.

KDOS 0.2's image has no list and its carry reads none, so two things stand in for it:

- 0.2's list is committed as `fs/usr/share/kdos/accounts-pristine/v0.2`, written once from the
  published 0.2 image with `script/lib/accounts.py names --root <its root> --release v0.2`;
- `script/release-image.sh` writes the slot image's account files without the person's accounts
  that list names, a user or group numbered in `login.defs`' range from 1000 to 60000, which is
  `kdos` and its group (`accounts.py slot`). 0.2's carry adds every entry only the slot has, so
  without that every 0.2 machine whose owner chose another name would gain a second `kdos` at the
  owner's uid 1000, with the live system's public password. The system accounts stay, because
  the update installs packages into the slot before the carry and a `postinstall.sh` reads the
  slot's own files; a system account an owner removed comes back, locked, through 0.2's carry.
  The ISO keeps its own files, so a fresh install and the live system have the live account.
- A group's member list keeps `kdos` in the slot image's files. A group the machine lacks, such as
  `vboxsf` on a 0.2 machine, arrives through either carry as the image wrote it, and the new root's
  first boot gives each membership of `kdos`, on a machine with no such account, to the account
  numbered 1000, the owner, never in `wheel` (`kdos-bootctl settle`, see
  [Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc)).

## Why it runs here

- [017_stage.sh](017-stage.md) runs first, so the walk covers only the base.
- [050_theme.sh](050-theme.md) gives the greeter's home to `sddm` and [070_user.sh](070-user.md)
  makes the homes, each with the numbers `/etc/passwd` gives.
- [090_initramfs.sh](090-initramfs.md) copies `/etc/passwd` and `/etc/group` into the initramfs.
- [108_etc_pristine.sh](108-etc-pristine.md) and [110_iso.sh](110-iso.md) take the tree as it
  ships.

Under `KDOS_IMAGE=full` the root is `build/fs`, which then keeps the table's numbers for the rest of
the build.

## A port that makes an account

Give the account a line in `ports/accounts` in the same change as the hook that makes it, with the
next free number from 70 up, for the user and for its group. Without the line the image phase
stops at this step. `testing/preflight.sh` fails on a table that names a name or a number twice,
or that disagrees with `fs/etc`.

`testing/updatecompat.sh` holds a release candidate to the published 0.2 image. It fails when an
account of 0.2's image has another number in the candidate's slot, or when an account only the
slot has takes a number 0.2 gives to another. It then runs 0.2's own carry, and fails when a number
names two accounts afterwards, or when an owner in the image manifest names another account than
it does in the slot. Last, it runs 0.2's carry and the candidate's on machines whose installer
renamed or dropped `kdos`, and fails when either gives back an account the machine removed, or
when, after the candidate's settle, a group only the slot brought names `kdos` on such a machine
or leaves out the owner of a machine that has one.

## What it leaves

The stage's `/etc/passwd` and `/etc/group` with the table's numbers, every file of the stage
owned by the account the build gave it to, and `/usr/share/kdos/accounts-pristine/image`.

## See also

- [What the arm carries into the slot](../../kdos/03-architecture/packaging.md#what-the-arm-carries-into-the-slot): the merge by name
- [System accounts](../../kdos/03-architecture/security-model.md#system-accounts): what each account is for
- [Writing a hook](../../kdos/05-developer/writing-ports.md#writing-a-hook): making an account in a `postinstall.sh`

<!-- book-nav -->
---

*Part XV. The image, chapter 366.* Previous: [365. The image stage](017-stage.md) · [Contents](../README.md) · Next: [367. Cleaning up the root](020-cleanup.md)
