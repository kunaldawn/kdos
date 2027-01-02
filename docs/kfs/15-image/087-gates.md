# The image gates

This step checks the finished tree before it becomes an image, and stops the phase on what it finds.
The [package lint](../17-appendices/glossary.md#package-lint) has already checked each package on its
own. Some faults show only where every package sits beside every other: a library from a package
nobody declared, a menu entry whose program was removed, an account an upstream install made.

**Runs in:** the [image stage](017-stage.md) under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** the whole tree, and the phase lists and recipes in `/kdos`\
**Writes:** nothing

## The step

<!-- kfs:include script/phases/70_image/087_gates.sh lines=90-170 pin=242e1263c552 -->

Every check runs before the step decides, so one failed build shows every problem. The step comes
after the trim, the orphan sweep and the indexes, and before the initramfs and the ISO. It therefore
checks what the image will carry, and a tree that fails is never written into one.

Under `KDOS_IMAGE=base` a clean run also proves that the
[base](../17-appendices/glossary.md#base) is whole: nothing in it needs a package the trim took out.

## The six checks

`testing/unowned.py`
: Lists files that no package's [manifest]{.idx} and no path of `fs/` provides. Nothing ever updates
  or removes such a file. It stops the phase only for a file under `usr/share/locale`,
  `usr/share/man`, `usr/share/doc` or `usr/share/info`; anything else is a report. Mount points
  and generated files are not listed.

`testing/linkcheck.py`
: Fails on a library that comes from a package outside the program's transitive `depends`, on an
  interpreter that is not in the tree, and on a process that would load both `libcrypto.so.3` and
  `libcrypto.so.4`.

`testing/entrycheck.py`
: Fails on a symlink to nothing, on a [desktop entry]{.idx} or D-Bus service whose program is missing,
  on a visible desktop entry whose icon no theme has, and on a udev rule that runs a missing program.
  At run time each of these does nothing and says nothing.

`testing/accountcheck.py`
: Fails on an account or group that neither `fs/etc`, a port's `postinstall.sh` nor a boot script
  creates. It also fails on an account below uid 1000 that can log in, other than `root` and
  `plasma-setup`: its shell must be `nologin` or `false`, and its password locked.

`testing/firmwarecheck.py`
: Fails when a network, Bluetooth or WWAN driver asks for a firmware file that a port ships and the
  image lacks. `testing/firmware.allow` lists the files left out on purpose.

`script/lib/imageset.py --verify`
: Runs under `KDOS_IMAGE=base` only. It fails when a package in the base needs something at run time
  that only a dropped package provides: a library, an interpreter, or a QML or Python module. It reads
  the [run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs) kpkg recorded when it
  installed each package. A package with no record is counted and does not fail.

With `KDOS_MAKE_BINHOST=1` there is a seventh check. Every current package in the
[binhost](010-binhost.md#the-index)'s index must have an `N:` line, its run-time needs. Without one,
`kdos update install` keeps every build-only dependency of the package.

Two reports end the step and never stop it. One lists the packages that install no licence text: the
`build.sh` of each should install it, unless the source holds none (`LICENCE_TEXTLESS`). The other
sums the [debug information](../../kdos/05-developer/writing-ports.md#debug-information) left in
programs.

## When it stops the phase

Read the log, `build/logs/70_image/<NNNN>_gates.sh.log`. Most checks start a finding with `FAIL`;
`entrycheck.py` starts it with its kind: `link`, `exec`, `icon` or `udev`.

| Finding | Usual fix |
|---|---|
| A library or interpreter from an undeclared package | Add it to the recipe's `depends` |
| `FAIL <package>: <need>: only <provider> provides it, and the image drops it` | Add the provider to `depends =` or `runtime =`, or to `ports/base` |
| A link, icon or program that is not there | Correct the recipe that installs the entry |
| A manual or translation nobody owns | Make the build install it inside its package |
| An account nobody declares | Stop the upstream install from making it, with a patch if it has no option |
| Missing firmware | Add the firmware port to `ports/base`, or the file to `testing/firmware.allow` with a reason |
| No `N:` line | Rebuild the named ports |

Then rebuild the port in the phase that lists it, and run the image phase again:

```bash
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

A rebuild does not remove an account that is already in `build/fs`. Delete it there as root, which
also removes the group of the same name:

```bash
userdel -R "$PWD/build/fs" <account>
```

## Running the checks by hand

You can run the checks over `build/fs` without a build. It belongs to root, so run them as root or
in a container.

```bash
make unowned
make linkcheck
make entrycheck
python3 testing/accountcheck.py --root build/fs
python3 testing/firmwarecheck.py --root build/fs
python3 script/lib/imageset.py --root build/fs --verify
```

`build/fs` holds every package, so these check the whole tree and not the base. Only the step itself
sees the stage. When packages have no record, save the output of
`kpkg needs --scan --root build/fs <package>` for each one as `<dir>/<package>`, and add
`--needs <dir>`, which is read instead of the records. What each finding means is in
[The other harnesses](../../kdos/05-developer/testing.md#the-other-harnesses).

## See also

- [The other harnesses](../../kdos/05-developer/testing.md#the-other-harnesses): every tree check and how to read it
- [The package lint](../../kdos/03-architecture/packaging.md#the-package-lint): the checks made on each package
- [A build that failed](../../kdos/05-developer/build-troubleshooting.md): reading a failed step

<!-- book-nav -->
---

*Part XV. The image, chapter 380.* Previous: [379. The software catalogue](086-swcatalog.md) · [Contents](../README.md) · Next: [381. The image ledger](088-ledger.md)
