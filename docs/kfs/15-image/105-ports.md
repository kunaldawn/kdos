# The recipe tree and the source offer

Every KDOS image carries the tree it was built from at `/ports`: the
[recipes](../17-appendices/glossary.md#recipe), without the sources they fetch. A machine updates and
builds software from it. `script/phases/70_image/105_ports.sh` prepares that tree, records which commit
and release it is, installs the keys updates are checked with, and writes the [source offer]{.idx}.

**Reads:** `ports/`, `src/`, `fs/`, the two books, `build/keys/` and `build/binhost-key/`\
**Writes:** `build/image-ports/ports/`, which [110_iso.sh](110-iso.md#ports) adds to the image as
`/ports`; `/etc/kdos/keys/` and [`/usr/share/kdos/SOURCES`]{.idx} in the root

## Staging the tree

<!-- kfs:include script/phases/70_image/105_ports.sh lines=68-87 pin=367b4ecb8f9e -->

In the chroot `/ports` is the whole of the repository's `ports/`, with every fetched source, so the step
makes a filtered copy. These files at the top go along, and a missing one stops the phase:

| File | What it is |
|:--|:--|
| `ports/shelves` | The list of shelves |
| `ports/sources.idx` | The index of the source archive |
| `ports/groups` | The [groups]{.idx} `kdos update install <group>` offers |
| `ports/RELEASE` | The release notes, at most 16 KiB; a longer file stops the phase |
| `ports/buildonly` | Ports needed only for building, which a prebuilt install leaves out |
| `ports/buildheaders` | Build-only ports whose headers a build on the machine needs |
| `ports/accounts` | The accounts ports make; the installer refuses these as user names |

<!-- kfs:include script/phases/70_image/105_ports.sh lines=89-123 pin=02a6442a711c -->

From each port's directory everything is copied but dot-files, the files its `sha256 =` lines name, and
any archive. Two kinds of named file stay:

- **Recipe files:** `kpkgbuild`, `build.sh`, `postinstall.sh` and every `.patch`. They are part of the
  [recipe hash](../../kdos/03-architecture/packaging.md#e--the-recipe-hash). Without one of them the
  machine would compute another hash, and refuse every prebuilt package of that port.
- **A file named with no URL** that is not an archive, such as fastfetch's `config.jsonc`. Nowhere else
  serves it.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=125-135 pin=d26224d96c32 -->

`src/`, `fs/` and the two books go along because KDOS's own ports build from them, some through links
such as `../../../docs/kdos`. A link that led nowhere would change that port's recipe hash, and `kpkg`
would take the installed package for an old one. `kdos-kfs` still builds only in a full checkout.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=137-145 pin=2ae9719ff407 -->

A file over 16 MB is a source that got through, and stops the phase.

## The stamp and the key

<!-- kfs:include script/phases/70_image/105_ports.sh lines=182-215 pin=971c5de60f2f -->

### The stamp

`/ports/TREE` names the commit and its time. `kdos update fetch` refuses a signed tree that is older, so
an image without the stamp would accept an old one.

Its `version <tag>` line names the [release]{.idx term="release tag"}, which is how the machine finds
the release's prebuilt packages. It is written only for a clean checkout, untracked files included,
whose `HEAD` carries the [release tag](../../kdos/05-developer/build-system.md#the-release-tag). The log
says which case it was. On an image without the line every prebuilt install refuses, unless `binhost =`
in `/etc/kdos/update.conf` or `KDOS_UPDATE_BINHOST` names a place.

A tag may hold letters, digits and `. _ + ~ -`, up to 40 characters, and may not begin with `.` or `-`.
Any other stops the phase.

### The keys

Only public halves are installed. The private keys stay in `build/`, never in git.

| Keyring | Holds | Checks |
|:--|:--|:--|
| [`/etc/kdos/keys/tree`]{.idx} | `build/keys/kdos-release.pub` | A newer `/ports` tree |
| [`/etc/kdos/keys`]{.idx} | the same key, and `build/binhost-key/kdos-binhost.pub` | The release index, prebuilt packages and slot images |

An image therefore accepts updates from its own builder and nobody else. Without the keys the rings are
empty, and the image refuses every fetched tree, prebuilt package and slot image.

## The source offer

<!-- kfs:include script/phases/70_image/105_ports.sh lines=234-254 pin=959efcc4c4c7 -->

<!-- kfs:include script/phases/70_image/105_ports.sh lines=256-282 pin=2ea75f8df3d3 -->

`SOURCES` tells whoever holds the image where the source of every package on it is: the repository, the
commit (with `-dirty` when the checkout had changes), and each `sources-<N>` release of the
[source archive](../17-appendices/glossary.md#source-archive) that holds one.

A source missing from `ports/sources.idx` is a warning: upload it with `ports/publish <port>`. If none is in the
index, the phase stops.

KDOS's own licence text is not written here. [000_file_system.sh](../03-bootstrap/000-file-system.md#kdoss-licence-text)
installs it.

## See also

- [Updating a machine](../../kdos/03-architecture/packaging.md#updating-a-machine): how `/ports` is used and replaced
- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): the commands
- [Sources and the archive](../01-preparing/sources.md): `sources.idx` and the archive's releases

<!-- book-nav -->
---

*Part XV. The image, chapter 385.* Previous: [384. The pack store and the base pack](100-packs.md) · [Contents](../README.md) · Next: [386. The /etc release lists](108-etc-pristine.md)
