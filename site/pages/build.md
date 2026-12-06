---
title: Build it yourself · KDOS
description: Build the KDOS {{VERSION}} ISO from a clone with `make build`, get help through GitHub issues, contribute a port, and the licences KDOS is under.
icon: code
---

<!--
  Build it yourself, /build/: building, help and contributing, and the
  licence. The format is described at the top of script/site/mksite.py.
-->

# Build it yourself

You do not need to build KDOS to use it: every package comes prebuilt. This page is for anyone who
wants to compile the whole system themselves, fix something, or add a program. The release ISO is
made by the same `make build` anyone can run from a clone of [the repository]({{REPO}}).

## Building

You need a Linux machine with Docker or Podman (rootless works), `git`, `curl` and `xz`, about
{{DEV_DISK}} of free disk, and a day or more for the first build. `make fetch` downloads every
upstream source, about {{SOURCES_GB}}, from KDOS's own source archive or from upstream, and checks
each against the SHA-256 checksum its recipe names. `make build` downloads its container image the
first time, the KDOS SDK, KDOS's own compilers from the release before, checked against the hash
the repository pins, then compiles everything inside it with no network at all.

```sh
git clone {{REPO}}
cd kdos
make fetch     # every source, about {{SOURCES_GB}}
make build     # the result is build/iso-build/kdos.iso
make run       # boot it in QEMU
```

`make run` needs QEMU, OVMF firmware and `/dev/kvm`, and gives the virtual machine an empty disk
to install to. To change one thing you do not rebuild everything: a single port (the recipe for one
piece of software), or one piece of KDOS's desktop code, can be rebuilt on its own.

- [How KDOS is built](book:05-developer/how-kdos-is-built.md) follows a build from the clone to
  the ISO, phase by phase.
- [Developing](book:05-developer/developing.md#what-a-development-machine-needs) lists what a
  development machine needs, and [Rebuilding one thing](book:05-developer/developing.md#rebuilding-one-thing)
  the short loops.
- [*KDOS from Scratch*](kfs:) is the same build as a book, with an entry for every package.

## Help and contributing

On a KDOS machine, `kdos doctor` checks the system for the things that commonly break, and
`kdos version` says which release it runs. For a bug, open an [issue on GitHub]({{ISSUES}}) with
the bug form, which asks for the file `kdos report` writes; ask a question in
[GitHub Discussions]({{REPO}}/discussions). Read [Known gaps](book:06-reference/known-gaps.md)
first: what it lists is already known. A security problem is reported privately, as
[the security policy](repo:SECURITY.md) says.

The easiest way to contribute is a port, a recipe for one piece of software.
[Writing ports](book:05-developer/writing-ports.md) explains the format and walks through adding
one, [Testing](book:05-developer/testing.md) the checks a change has to pass, and
[CONTRIBUTING.md](repo:CONTRIBUTING.md) the rules every change keeps and how one lands.

## Licence

KDOS's own code is under the [MIT licence](repo:LICENSE), except {{LICENCE_OTHER}}, which derive
from other projects and keep their licences. {{LICENCE_MIXED}} also include files from other
projects, under those projects' licences. Every other port is its upstream's code under its
upstream's terms. On a KDOS machine, `kpkg info <port>` names a package's licence and
`/usr/share/licenses/<port>/` holds the texts.

::: html
Headings, labels and all of Phosphor mode are set in Terminus, and code otherwise in JetBrains
Mono, both under the SIL Open Font License 1.1 ([Terminus](asset:fonts/LICENSE-Terminus.txt),
[JetBrains Mono](asset:fonts/LICENSE-JetBrainsMono.txt)).
:::
