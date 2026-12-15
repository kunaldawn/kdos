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
wants to compile the whole system themselves, fix something, or add a program.

The release ISO (the disc image file you download and install from) is made by the same
`make build` anyone can run from a clone of [the repository]({{REPO}}). A clone is your own copy
of it.

## Building

Building turns the source code of every program in KDOS into one ISO you can boot. Before you
start, you need:

- a Linux machine with Docker or Podman. Both run containers, and a container is a small,
  separate Linux system that runs inside yours. Rootless works, which means the tool does not
  have to run as the administrator;
- `git`, `curl` and `xz`;
- about {{DEV_DISK}} of free disk;
- a day or more for the first build.

These are the commands, from the clone to a booted system:

```sh
git clone {{REPO}}
cd kdos
make fetch     # every source, about {{SOURCES_GB}}
make build     # the result is build/iso-build/kdos.iso
make run       # boot it in QEMU
```

Here is what each step does:

- `git clone` copies the repository to your machine, and `cd kdos` moves into the copy.
- `make fetch` downloads every upstream source, about {{SOURCES_GB}}, from KDOS's own source
  archive or from upstream. "Upstream" means the project that wrote a piece of software. Each
  download is checked against the SHA-256 checksum its recipe names. A recipe is KDOS's
  instructions for building one piece of software, and a checksum is a fingerprint of a file, so
  a damaged or altered download is caught.
- `make build` downloads its container image the first time. That image is the KDOS SDK: KDOS's
  own compilers from the release before, checked against the hash the repository pins. A
  compiler turns source code into a program that can run, and the pinned hash is a checksum
  written down in the repository. The build then compiles everything inside the image with no
  network at all.
- `make run` boots the finished ISO in QEMU, a program that runs a virtual machine, which is a
  computer imitated in software. It needs QEMU, OVMF firmware (UEFI firmware made for virtual
  machines) and `/dev/kvm`, the device through which Linux gives a virtual machine direct use of
  your processor. It gives the virtual machine an empty disk to install to.

To change one thing you do not rebuild everything. A single port (the recipe for one piece of
software), or one piece of KDOS's desktop code, can be rebuilt on its own.

These pages go further:

- [How KDOS is built](book:05-developer/how-kdos-is-built.md) follows a build from the clone to
  the ISO, phase by phase.
- [Developing](book:05-developer/developing.md#what-a-development-machine-needs) lists what a
  development machine needs, and [Rebuilding one thing](book:05-developer/developing.md#rebuilding-one-thing)
  the short loops.
- [*KDOS from Scratch*](kfs:) is the same build as a book, with an entry for every package.

## Help and contributing

Two commands on a KDOS machine tell you about the system itself:

- `kdos doctor` checks the system for the things that commonly break.
- `kdos version` says which release it runs.

Where to go for help depends on what you have. Read
[Known gaps](book:06-reference/known-gaps.md) first: what it lists is already known.

- **A bug.** Open an [issue on GitHub]({{ISSUES}}) with the bug form, which asks for the file
  `kdos report` writes.
- **A question.** Ask it in [GitHub Discussions]({{REPO}}/discussions).
- **A security problem.** Report it privately, as [the security policy](repo:SECURITY.md) says.

The easiest way to contribute is a port, a recipe for one piece of software. Three pages help:

- [Writing ports](book:05-developer/writing-ports.md) explains the format and walks through
  adding one.
- [Testing](book:05-developer/testing.md) explains the checks a change has to pass.
- [CONTRIBUTING.md](repo:CONTRIBUTING.md) gives the rules every change keeps and how one lands.

## Licence

A licence says what you may do with a piece of software. KDOS's own code is under the
[MIT licence](repo:LICENSE), except {{LICENCE_OTHER}}, which derive from other projects and keep
their licences. {{LICENCE_MIXED}} also include files from other projects, under those projects'
licences. Every other port is its upstream's code under its upstream's terms.

On a KDOS machine, `kpkg info <port>` names a package's licence and
`/usr/share/licenses/<port>/` holds the texts. A few components on the ISO are under licences that
limit selling it or passing it on modified; the spec sheet
[lists them](page:specs#components-with-redistribution-limits).

::: html
Headings, labels and all of Phosphor mode are set in Terminus, and code otherwise in JetBrains
Mono, both under the SIL Open Font License 1.1 ([Terminus](asset:fonts/LICENSE-Terminus.txt),
[JetBrains Mono](asset:fonts/LICENSE-JetBrainsMono.txt)).
:::
