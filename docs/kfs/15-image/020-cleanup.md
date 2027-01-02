# Cleaning up the root

Every package was built inside the root, and building leaves files behind. This step deletes them, so
that the image holds only what a package or `fs/` put there. It also stops the image when a packaged
Python module has no bytecode.

## The switches

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=30-34 pin=c45592f59c67 -->

To skip a pass, set its line in the script to `0`. No `make` variable does it. The passes over
podman's stores and `/root` have no switch.

The step works on `/`, which is the [image stage](017-stage.md). With `KDOS_IMAGE=full` it is
`build/fs`, and that loses these files for good.

## The build cache

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=55-68 pin=e547544be06f -->

These are scratch directories: `/var/tmp` holds the build's home directory, and
`/var/cache/kpkg/work` is where ports are unpacked.

## The package cache

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=75-84 pin=c20e8d77290e -->

This directory holds packages that a build [by levels](../04-chroot/kpkg-install.md#building-in-levels)
made and did not install. With `KDOS_MAKE_BINHOST=1` it also holds every package made, which
[010_binhost.sh](010-binhost.md) has moved away by now. A `.pending` record names a package here, so
the two go together.

## Python bytecode

`/usr` is read-only on the live medium, so Python could not save bytecode there, and a module without
it would be compiled at every start. `kpkg` therefore puts the bytecode inside each package. This pass:

- deletes every `.pyc` and `.pyo` that no package owns, which build tools wrote;
- stops the phase when a packaged module under `/usr` or `/opt` has no bytecode for this Python.

Scripts in `/usr/bin` and `/usr/sbin`, `*.tmpl.py` templates, and the debugger scripts of gcc and gdb
are not checked. A file that is not valid Python 3 is listed and passes.

If the phase stops here, the log lists the modules. Rebuild the packages that own them.

## Unowned documentation and catalogues

`kpkg` leaves other languages' messages and manuals, and HTML manuals, out of every package, by the
[size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy). The
[bootstrap](../03-bootstrap/intro.md#what-the-bootstrap-leaves-behind) installs without packages, so
the policy never sees its files. This pass deletes these files when neither a package nor `fs/`
provides them:

- message catalogues under `/usr/share/locale` in a language other than English;
- translated manual pages;
- `.html`, `.htm` and `.pdf` files under `/usr/share/doc`;
- four pages that the gawk and binutils ports delete from their own packages.

[087_gates.sh](087-gates.md) then stops the image on any unowned file left in `/usr/share/locale`,
`man`, `doc` or `info`.

Both this pass and the one above need [`python3`]{.idx}, and are skipped without it.

## podman's stores

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=309-323 pin=9abf4339ed4b -->

Container images a build pulled would be copied onto every installed system. An application's box is
made on the machine that asks for it, so the image ships none.

## root's home

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=333-340 pin=5d44f628e809 -->

Some tools write into `/root` by name: caches, logs, a CMake registry. The installer copies the live
root, so these would reach every machine. `/root` is made again from `fs/root`, open to its owner only.

## What it leaves

A root without the files above. Nothing is written outside it. The log shows the size before and after,
and what each pass freed.

## See also

- [The packaging steps](../../kdos/05-developer/build-system.md#the-packaging-steps): the step among the others
- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the bytecode rule
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md#package): where a package gets its bytecode

<!-- book-nav -->
---

*Part XV. The image, chapter 370.* Previous: [369. The account numbers](018-accounts.md) · [Contents](../README.md) · Next: [371. The application launchers](030-launchers.md)
