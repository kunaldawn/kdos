# Status

This chapter says how mature each part of KDOS is, and what that judgement rests on. Read it to decide
whether to try KDOS, or where your help would count most. [Known gaps](known-gaps.md) lists what does not
work.

## Release line

The latest release is **v0.4**. This tree builds the next one, 0.5. The system reads its version from
`/etc/os-release`, and a build that is not a release calls itself `0.5+<commit>`. What a release carries
is in [Publishing a release](../03-architecture/packaging.md#publishing-a-release).

KDOS comes with no support commitment and no list of tested hardware. Whoever runs it looks after it
([Why KDOS](../01-philosophy/why-kdos.md#the-trade)). It is built for x86-64 only.

## Reading the verdicts

| Verdict | Means |
|---|---|
| Stable | Used daily, covered by tests, and changed only by additions |
| Beta | Complete and used under real conditions, but not across every case it must handle |
| In progress | Works, and is incomplete or untried in the places the row names |
| Experimental | Present, and not to be relied on |

"Tested" below means by the repository's own checks, on the machine that builds KDOS. They are described
in [Testing](../05-developer/testing.md).

## Overall maturity

**Building and packaging** is the most mature part. It produces everything else, and is the most
thoroughly checked.

**The desktop** is less proved. Plasma and its applications are upstream's. KDOS's own additions each
have tests, and the session has been run in virtual machines. This page knows of no test of it on real
hardware.

**The applications** are the least proved. Most have been started once from the menu, and nobody has
worked in them under test.

**Updates** work in virtual machines. No installed machine has been updated from a published release yet.

## Host and packaging

| Part | Status | What it rests on |
|---|---|---|
| The ports tree | Stable | 2,562 recipes, 2,511 of them upstream ports on 102 shelves, all in the [catalogue](ports-catalogue.md). Every recipe and dependency is checked |
| `kpkg` | Stable | It has built the whole tree, and its rules are tested on small ports |
| Reproducible packages | Stable | A small port built twice under different settings gives the same bytes. Four packages [never do](../03-architecture/packaging.md#reproducible-packages) |
| The build system | Stable | It builds the distribution |
| Snapshots and build plans | Beta | Used by every partial build. Layered snapshots are tested on small trees |
| The source archive | In progress | It holds every source the recipes name. The scripts and the index are checked; no test fetches the whole tree from it |
| The binary host | In progress | Each release since v0.2 has one. Installing from one is tested against a small copy, not against the published one |
| Updates | In progress | Applied in virtual machines from a local medium, and tested in parts. See [Known gaps](known-gaps.md#the-update-path-has-not-been-run-against-a-published-tree) |
| The pack format | Stable | Damaged, unsigned and wrongly signed packs are all refused in tests |
| The application catalogue | Stable | 91 applications. Nearly all have been installed in a box on a virtual machine, and those with a launcher started. None has been used beyond its first window |

Of the 2,562 recipes, 0 are absent from the build tree once every phase has run. Each is installed by a
phase, which `python3 testing/phaseclosure.py` proves.

## Boot and system

| Part | Status | What it rests on |
|---|---|---|
| Starting up | Stable | The live medium starts under QEMU, with BIOS and UEFI, from a disc and from a stick |
| The login | Experimental | Logging in, out, locking and switching consoles all pass in virtual machines. The login screen runs on a Wayland mode that SDDM itself calls experimental |
| Two root slots | In progress | Trying, confirming and rolling back a slot work in virtual machines. No physical machine has run a trial |
| Encrypted root | In progress | The two-slot layout starts in a virtual machine, with BIOS and UEFI. The one-slot encrypted layout and physical machines have not been tried |
| The installer | In progress | The text installer is tested by installing to disks. The graphical one uses the same back end and opens on the live image; it has tests of its own |

## The desktop

| Part | Status | What it rests on |
|---|---|---|
| Plasma, KWin and the KDE applications | Experimental | Plasma 6.8, Frameworks 6.32 and Gear 26.12, with a few KDOS patches. The session and its main programs start and draw in virtual machines |
| KDOS's settings pages | In progress | Each has a test suite, run against stand-ins for the daemons |
| The Plasma integration | In progress | The widgets, the runner, the notices and the KWin scripts have tests, and every KDOS default for a KDE program is read back |
| Discover and system updates | In progress | The KDOS backend is tested on sample catalogues. Discover runs on the live image |
| Phosphor mode | Experimental | It needs OpenGL from a graphics card. It has run on a virtual one |
| The `kdos` command | In progress | Most subcommands are tested against samples |
| The themes | Stable | Every accent is generated and checked for contrast at build time, and `kdos theme --audit` finds edited files |
| Accessibility | Experimental | The names a screen reader gets from a KDOS window can be compared with a record, and not every window has one yet. What the screen reader misses is in [Known gaps](known-gaps.md) |

## Applications and boxes

| Part | Status | What it rests on |
|---|---|---|
| `kdos-packd` | Beta | Its choices are tested, and `testing/packlane.sh` mounts a pack and builds a box on a running machine. Going back to an older pack is not tested |
| Boxes | Stable | Tests check that a box gets only what its profile names, and that `kdos-appbox` says which settings it cannot enforce |
| `kdos-appbox` | Stable | Every boxed application starts through it. Launchers, window names and opening files are tested |
| `kdos-boxsock` | In progress | Tested as a program. KWin's refusal of a box that asks for too much has not been seen on a running system |
| Flatpak | Experimental | `testing/flatpak-check.sh` installs and runs one on a booted image. No result of it stands behind this page |
| Native applications | Experimental | The phases that build them and what they need, `40_lang` to `44_apps`, name 2,292 recipes. The applications open; see [Overall maturity](#overall-maturity) |

## Daemons

| Daemon | Status | What it rests on |
|---|---|---|
| `kdos-powerd` | Beta | Tests check who may change the firewall, the accent and the splash, and who is asked for a password |
| `kdos-settingsd` | In progress | The host name, time, language and encrypted DNS settings are tested on sample files |
| `kdos-sysupdated` | In progress | It answers Discover's calls in tests, over sample slots |
| `kdos-energyd` | In progress | Tested on recorded machines. Its readings are relative: use them to compare programs |
| `kdos-mdnsd` | In progress | Tested with good and broken network packets |
| `kdos-oomd` | Beta | Its choice is tested on recorded machines, and it has ended a program in a virtual machine that ran out of memory. It has not been tried on a physical one |

## Libraries, tests and documentation

| Part | Status | What it rests on |
|---|---|---|
| The C libraries | Stable | Tested, also with the compiler's memory checkers |
| The tests | In progress | The checks that run without a desktop cover most of the tree. Those that need a running desktop cover little |
| The virtual test machine | Stable | It drives and photographs a real session |
| The documentation | In progress | Counts and commands are checked against the tree |

Four programs have no verdict, because no test runs them as they are used: `kdos-boxinit`, the boot
splash, the demo `kdos-bb` and the Welcome Center pages.

## Scale

Run a command at the top of a checkout to get the number for that tree.

| Measurement | Value | Command |
|---|---|---|
| Port recipes | 2,562 | `find ports/core src/system src/art src/desktop src/daemons -name kpkgbuild \| wc -l` |
| — in `ports/core` | 2,511 | `find ports/core -name kpkgbuild \| wc -l` |
| — in `src/system` | 11 | `find src/system -name kpkgbuild \| wc -l` |
| — in `src/art` | 8 | `find src/art -name kpkgbuild \| wc -l` |
| — in `src/desktop` | 25 | `find src/desktop -name kpkgbuild \| wc -l` |
| — in `src/daemons` | 7 | `find src/daemons -name kpkgbuild \| wc -l` |
| Shelves | 102 | `grep -cvE '^(#\|$)' ports/shelves` |
| Archived source files | 4,591 | `grep -cE '^[0-9a-f]{64} ' ports/sources.idx` |
| Native groups | 27 | `grep -c '^group ' ports/groups` |
| Catalogue applications | 91 | `grep -c '^app ' src/system/kdos-appbox/catalogue` |
| Catalogue datasets | 2 | `grep -c '^data ' src/system/kdos-appbox/catalogue` |
| Kernel | 7.4 | `grep '^version' ports/core/boot/linux/kpkgbuild` |
| C libraries written here | 9 | `ls -d src/libs/*/ \| wc -l` |
| KDOS settings pages | 5 | `ls -d src/desktop/kcm-kdos-*/ \| wc -l` |
| Accents | 8 | `KCOL_SCHEMES` in `src/libs/libkcolor/kcolor.h` |
| Build phases | 13 | `ls -d script/phases/*/ \| wc -l` |

## See also

- [Known gaps](known-gaps.md) — what does not work
- [Testing](../05-developer/testing.md) — what each test proves
- [Why KDOS](../01-philosophy/why-kdos.md) — what you take on by running it
- [The ports catalogue](ports-catalogue.md) — every recipe, by shelf

<!-- book-nav -->
---

*Part VI — Reference, chapter 44.* Previous: [43. Known gaps](known-gaps.md) · [Contents](../README.md) · Next: [45. Glossary](glossary.md)
