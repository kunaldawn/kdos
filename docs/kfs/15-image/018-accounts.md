# The account numbers

This step gives every account of the image the uid or gid that `ports/accounts` fixes for it. A port
makes its account with `useradd -r`, which takes the next free number. Without the table, the numbers
would follow the order of the build and change from release to release.

## Why the numbers are fixed

A file records its owner as a number. An [A/B update](../16-wiki/ab-slots-and-rollback.md) writes the
new release into the other [slot](../17-appendices/glossary.md#slot) and keeps the machine's own
account numbers, while the slot's files have the image's. If `postgres` moved from 987 to 988 between
two releases, its data would belong to whichever account has 988 on that machine.

## The table

```text
user  postgres        987
group postgres        988
```

- Never change a number that a release shipped, and never give it to another account. When a port goes,
  its line stays.
- A new account takes the next free number from 70 up. `useradd -r` hands out 101 to 999, so a
  machine's own account cannot hold one below 101.
- The accounts in `fs/etc/passwd` and `fs/etc/group` have the numbers those files give.

## The step

<!-- kfs:include script/phases/70_image/018_accounts.sh lines=50-50 pin=3c76a1874f2c -->

`apply` changes `/etc/passwd` and `/etc/group`, and gives each file whose owner moved the new number.
It puts back the setuid and setgid bits and the capabilities that `chown` clears. It prints each
account and path it changed.

It stops the image on:

- an account the table does not name ([add it](#a-port-that-makes-an-account));
- a file with a POSIX ACL, which names accounts by number;
- a file owned by a number that no account has and the table gives to one.

## The account list

<!-- kfs:include script/phases/70_image/018_accounts.sh lines=52-56 pin=a0771455cbbe -->

The [account list]{.idx} names every account the image holds. An update uses it to see which accounts
you removed from a machine, and does not bring them back
([Account lists](../../kdos/03-architecture/packaging.md#account-lists)).

KDOS 0.2 shipped no list. Its list is in the repository, as
`fs/usr/share/kdos/accounts-pristine/v0.2`. `script/release-image.sh` uses it to leave the live
account `kdos`, whose password is public, out of a release's slot image. Otherwise a 0.2 machine would
gain that account when it updates. The ISO keeps the account.

## Why it runs here

It runs after the trim, so it covers only the base, and before the steps that read an owner from
`/etc/passwd` or copy it. With `KDOS_IMAGE=full`, `build/fs` itself gets the numbers.

## A port that makes an account

Add a line to `ports/accounts` for the user and one for the group, in the same change as the
`postinstall.sh` that makes them. `testing/preflight.sh` fails when the table repeats a name or a
number, or disagrees with `fs/etc`. Before a release,
[`testing/updatecompat.sh`](../../kdos/05-developer/testing.md#updatecompatsh) compares the numbers
with a published image.

## What it leaves

The stage's account files with the table's numbers, every file with its right owner, and
`/usr/share/kdos/accounts-pristine/image`.

## See also

- [What the arm carries into the slot](../../kdos/03-architecture/packaging.md#what-the-arm-carries-into-the-slot): how an update merges the accounts
- [System accounts](../../kdos/03-architecture/security-model.md#system-accounts): what each account is for
- [Writing a hook](../../kdos/05-developer/writing-ports.md#writing-a-hook): making an account in a `postinstall.sh`

<!-- book-nav -->
---

*Part XV. The image, chapter 369.* Previous: [368. The image stage](017-stage.md) · [Contents](../README.md) · Next: [370. Cleaning up the root](020-cleanup.md)
