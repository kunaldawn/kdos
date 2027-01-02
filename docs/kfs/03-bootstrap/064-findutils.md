# Findutils

Findutils provides `find` and `xargs`, which build systems and install scripts use.

**Source:** the [findutils](#port-findutils) port\
**Approximate build time:** 0.5 SBU

## Installation of findutils

<!-- kfs:include script/phases/10_bootstrap/064_findutils.sh lines=23-44 pin=d9dbb9187d61 -->

### The meaning of the configure options

`--localstatedir=/var/lib/locate`
: The place for `updatedb`'s database. The script removes the empty directory again.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

### Removing locate

KDOS takes [`locate`]{.idx} and [`updatedb`]{.idx} from [plocate](#port-plocate), and the findutils
port leaves its own copies out. An `updatedb` left here in `/usr/bin` would belong to no package, and
would run instead of plocate's in `/usr/sbin`.

## Contents of findutils

**Installed programs:** [`find`]{.idx} and [`xargs`]{.idx}

## Built again later

The [findutils](#port-findutils) port, in `30_foundation`, installs the same two programs, and its
package takes over these files.

## See also

- [Finding a file by name](../../kdos/02-user-guide/administration.md#finding-a-file-by-name): the `locate` and `updatedb` KDOS ships

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 18.* Previous: [17. Diffutils](063-diffutils.md) · [Contents](../README.md) · Next: [19. Gawk](065-gawk.md)
