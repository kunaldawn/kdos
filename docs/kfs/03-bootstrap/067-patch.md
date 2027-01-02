# Patch

A port can carry patches, and its `build.sh` applies them with GNU patch. From `20_selfhost` on that
happens inside `build/fs`, so the root needs the program.

**Source:** the [patch](#port-patch) port\
**Approximate build time:** 0.2 SBU

## Installation of patch

<!-- kfs:include script/phases/10_bootstrap/067_patch.sh lines=23-33 pin=af6bbf5a65e6 -->

The switches are the ones [every step shares](intro.md#the-shape-of-a-step). The attr library is not
in the root yet, so configure leaves out support for extended attributes.

## Contents of patch

**Installed program:** [`patch`]{.idx}

## Built again later

The [patch](#port-patch) port, in `30_foundation`, passes `--enable-xattr`, so `patch` keeps a file's
extended attributes when it rewrites the file. Its package takes over the file installed here.

## See also

- [Patches](../../kdos/05-developer/writing-ports.md#patches): how a port carries and applies one

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 21.* Previous: [20. Grep](066-grep.md) · [Contents](../README.md) · Next: [22. Sed](068-sed.md)
