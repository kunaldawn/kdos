# The recipe tree and the source offer

Every KDOS image carries the tree it was built from, at `/ports`, as recipes only. A
[recipe](../17-appendices/glossary.md#recipe) is the small set of files that says how to build one
piece of software, and a [port](../17-appendices/glossary.md#port) is that software as the tree
describes it. A shipped machine updates by building from this tree. kpkg, the KDOS package
manager, fetches each source over the network when a port is built, so none of the fetched
tarballs (compressed archives of source files) has to be on the medium.

Read this chapter if you want to know:

- what `/ports` on a running KDOS holds;
- which keys the image trusts for its updates;
- where the source of everything on the image can be had.

The work is done by one script, `script/phases/70_image/105_ports.sh`. It does four things:

1. It stages the recipe tree, which means it builds a filtered copy of it.
2. It stamps the copy with the commit it came from.
3. It installs the keys that a newer tree, and the prebuilt packages, have to be signed with.
4. It writes [`/usr/share/kdos/SOURCES`]{.idx}, the image's [source offer]{.idx}: a short file
   that says where the source of everything on the image can be had.

## Staging the tree

The step starts by making an empty staging directory and copying the top-level files of `ports/`
into it.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=68-87 pin=367b4ecb8f9e -->

The build runs in the [chroot](../17-appendices/glossary.md#chroot): the root directory being
built, entered as if it were `/`. There, `/ports` is a bind mount of the repository's `ports/`
directory, which is the same directory made visible at a second path. That directory holds every
fetched tarball beside its recipe, and the first squash of the root leaves it out. The squash is
the pass in which `110_iso.sh` packs the root into `system.sfs`, a squashfs image, and that pass
names `ports` among the directories to skip. The directory cannot be filtered where it is. So the
step stages the tree as a copy in `build/image-ports/ports`, and `110_iso.sh` appends that copy to
`system.sfs` as `/ports`.

Two details of the opening lines:

- The staging directory is emptied first.
- `umask 022` keeps the group and other write bits off everything the step creates. The umask is
  the shell setting that says which permission bits a new file does not get.

Seven files at the top of `ports/` are copied. If one is missing, the phase stops.

| File | What it is |
|:--|:--|
| `ports/shelves` | the list of shelves a port can sit on |
| `ports/sources.idx` | the index of the source archive |
| `ports/groups` | the [groups]{.idx} of applications that `kdos update install <group>` and the installer offer; see [Installing software](../16-wiki/updating.md#installing-software) |
| `ports/RELEASE` | the release notes that `kdos update notes` prints and What's New shows |
| `ports/buildonly` | the build-only ports `kdos update` keeps out of a prebuilt plan |
| `ports/buildheaders` | the build-only ports a build on the machine installs prebuilt, because installed packages' headers include them |
| `ports/accounts` | every account name a port makes, with its number, which the installer refuses as a user name |

A `RELEASE` over 16 KiB stops the phase, because `kdos update notes` reads only the first 16 KiB
and would cut the rest off.

Next the step copies the ports themselves, one directory at a time.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=89-123 pin=02a6442a711c -->

A port lives at `/ports/core/<shelf>/<name>`, where the
[shelf](../17-appendices/glossary.md#shelf) is the subject directory it is filed under. For each
port, every file is copied except two kinds of source:

- A file the recipe hashes. A recipe names each of its sources in a `sha256 = <hash>  <file>`
  line, which gives the file's SHA-256 checksum and its name (see
  [Checksums](../../kdos/05-developer/writing-ports.md#checksums)).
- Any archive, by its extension, whether or not a recipe names it. This catches a tarball that an
  earlier version of the recipe named and the present one does not, which would otherwise ride
  along.

A hashed file that a bare `source =` entry names, with no URL, is kept unless it is an archive.
fastfetch's `config.jsonc` is one: it exists only beside the recipe, no upstream serves it, and the
archive holds only what `ports/publish` uploads, which is never a file git carries. kpkg uses a
source it finds in the port directory before it fetches, so with the file left out a machine could
not build fastfetch at all. A bare archive, such as gn's tarball or texlive's `tlpdb`, stays out:
the archive holds it.

A recipe file is never left out, even when a `sha256 =` line names it. `kpkgbuild`, `build.sh`,
`postinstall.sh` and every `.patch` are in the
[recipe hash](../../kdos/03-architecture/packaging.md#e--the-recipe-hash) whatever names them. The
recipe hash is a SHA-256 checksum that covers those files, and a prebuilt package is taken only
when the recipe hash it carries equals the one the machine computes from its own `/ports`. `libgd`
shows what is at stake: its recipe also checksums its `heif-stride.patch`. Without that patch, a
machine would compute a recipe hash that no [binhost](../17-appendices/glossary.md#binhost) package
carries, and would have no patch to build with.

Files and directories whose names begin with a dot are skipped. What is left is the recipe,
`build.sh`, patches, `postinstall.sh`, the port's `kfs.md` note and any other file the recipe
ships. If the step finds no recipe at all under `/ports/core`, the phase stops.

The step then copies KDOS's own programs, the two books and `fs/`.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=125-135 pin=d26224d96c32 -->

`src/` is copied whole to `/ports/src`, because the programs of KDOS's own are built from it and no
archive holds their sources. Its [areas](../17-appendices/glossary.md#area), the directories under
`src/` that hold ports, stay side by side for two reasons:

- a desktop program's `build.sh` reaches the libraries as `$PORT_SRC/../../libs`;
- `/etc/kpkg.conf` names the areas that hold ports in its `PORT_REPO`.

The two books are copied to the same relative places under `/ports`. They are `docs/kdos` with
`docs/screenshots`, and `docs/kfs` with its renderer `script/book`. Two ports need them: `kdos-doc`
and `kdos-kfs`, whose recipes are under `src/system`. Each reaches its book through links in its
port directory:

- `kdos-doc` through `kdos` and `screenshots` (`../../../docs/kdos`,
  `../../../docs/screenshots`);
- `kdos-kfs` through `docs` and `book` (`../../../docs/kfs`, `../../../script/book`).

The recipe hash follows those links, which is why the books have to be there. A link left
dangling would drop out of the hash. The tree on the machine would then hash the port differently
from the tree its package was built from, and kpkg would take the installed package for stale. A
missing directory stops the phase. `fs/` is there for the same reason: the
[kdos-base-files](#port-kdos-base-files) port reaches it through a link. It is copied whole, with the
files whose names begin with a dot. `kdos-kfs` builds only in a full checkout all the same, because
its renderer also reads `ports/core` and `script/phases`.

Dot-files and `__pycache__` directories are removed from the copies, and every mode is made
readable by all.

The last part of the staging is a check that no source slipped through.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=137-145 pin=2ae9719ff407 -->

A file over 16 MB under the copied `core/` is a source the filters above missed. It stops the
phase, and the message names up to five such files. The staging then logs the number of ports,
files and programs of our own, and the size of the staged tree.

## The stamp and the key

This part of the step records which commit the tree is, and tells the image whose signatures to
trust when it updates.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=182-215 pin=971c5de60f2f -->

### The stamp

`/ports/TREE` names the commit the tree is and that commit's time, in the format
`ports/publish --release` writes into a published tree. `kdos update fetch` uses it in two ways:

- it refuses a signed tree whose `TREE` time is older than the one in `/ports`;
- it takes a tree of the same commit for current.

An image without the stamp would take any signed tree, an older one included. Without
`KDOS_GIT_COMMIT` there is no stamp.

A fourth line, `version <tag>`, names the [release]{.idx term="release tag"} the image is. This is
the release whose signed `kdos-update.idx` the binhost is found through. Without the line, every
prebuilt install refuses unless `/etc/kdos/update.conf` names a `binhost =` or
`KDOS_UPDATE_BINHOST` is set.

The line is `KDOS_GIT_RELEASE`. `script/chroot/exec.sh` sets it to the Makefile's `KDOS_GIT_TAG`,
the one release tag (`v<digit>…`) on `HEAD`, only when the checkout is clean, untracked files
included. There are two reasons for those conditions:

- a dirty tree's packages are not the release's;
- an archive tag (`sources-N`, `src-*`, `packs-*`) names no release.

The step says which case it met, with one of these lines:

- `/ports/TREE names release <tag>`
- `the checkout has changes: /ports/TREE does not name release <tag>`
- `HEAD carries no tag:
  /ports/TREE names no release, and prebuilt installs need binhost = in update.conf`

A tag outside the alphabet `ports/publish --release` accepts stops the phase with `FATAL: tag '<t>' cannot name a
release: letters, digits and . _ + ~ - only, not first . or -, at most 40`. How a tag is chosen
and refused before the build starts is in
[The release tag](../../kdos/05-developer/build-system.md#the-release-tag).

### The keys

A signing key has two halves. The private half makes a signature, and the public half lets anyone
check it. This step installs public halves only, into two keyrings, which are directories of
`.pub` files.

[`/etc/kdos/keys/tree`]{.idx} is the keyring `kdos update fetch` checks a published tree against. The step
empties it of keys and installs the public half of the release key, `build/keys/kdos-release.pub`,
the key `ports/publish --release` signs with. The key lives in `build/keys/` on the machine that
builds, never in git. A build without it ships an empty ring, and that image refuses every fetched
tree rather than trusting an unsigned one.

[`/etc/kdos/keys`]{.idx} itself is the host ring. The step empties it of keys and installs the same
build's two:

- the binhost key's public half, `build/binhost-key/kdos-binhost.pub`, which
  [010_binhost.sh](010-binhost.md) signs the binhost with;
- the release key's public half. The release key signs the slot image and the release index.

The release index, the binhost index, every prebuilt package and the slot image's manifest are
verified against this ring. The image therefore takes its own release's updates and no other
builder's. A build with neither key ships the ring empty, and that image's
`kdos update install --prebuilt` and image lane refuse with `no-key`. The image lane is the update
route that writes the release's signed slot image into a slot.

## The source offer

The source offer tells whoever holds the image where to get the source of every package on it.
The step first works out which releases of the
[source archive](../17-appendices/glossary.md#source-archive) hold those sources.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=234-254 pin=959efcc4c4c7 -->

The step reads every installed package's recipe, under `/ports/core` or `/kdos/src`, and collects
the hash of every source it names. `/kdos` is the repository as the chroot sees it, so `/kdos/src`
is the repository's `src/`, the directory the staging copies to `/ports/src`.

`ports/sources.idx` says which `sources-<N>` release of the archive holds each hash. The releases
the image's sources are in are therefore those the index gives for any of the collected hashes.
The hashes the index does not hold are counted.

Then it writes the file.

<!-- kfs:include script/phases/70_image/105_ports.sh lines=256-282 pin=2ea75f8df3d3 -->

`SOURCES` names:

- the repository;
- the commit, with `-dirty` when the tree had unrecorded changes, or `unrecorded` without a
  commit;
- the commit's date;
- a `release` line for each archive release that holds a source of an installed package.

The recipes and the programs of our own are the tree at that commit, a copy of which is `/ports`.

A source the index does not hold is reported as a warning. It means `ports/publish` has not run
for it, and a machine fetching it goes to the upstream URL its recipe names. If no installed
package's source is in the index at all, the phase stops.

## KDOS's licence text

This step writes no licence. The licence is already in place when the step runs. The
repository's `LICENSE` is the MIT text of everything KDOS wrote. It is on the tree from
[000_file_system.sh](../03-bootstrap/000-file-system.md#kdoss-licence-text) on as
`/usr/share/licenses/kdos/LICENSE`.

kpkg builds each package of our own with its `/usr/share/licenses/<name>/LICENSE` as a link to
`../kdos/LICENSE`, owned by that package. A package of ours installed later from the binhost
therefore carries the link as the image's copy does; see
[What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh).

## What it leaves

On the image:

- `/etc/kdos/keys/tree/`, holding the release key, or empty;
- `/etc/kdos/keys/`, holding whichever of the release and binhost keys the build has;
- `/usr/share/kdos/SOURCES`.

On your machine, `build/image-ports/ports/`, which becomes `/ports` on the image when `110_iso.sh`
appends it to `system.sfs`:

```text
/ports/core/<shelf>/<name>/   each port's recipe files
/ports/shelves
/ports/sources.idx
/ports/groups
/ports/RELEASE                the release notes
/ports/buildonly
/ports/buildheaders
/ports/accounts               every account a port makes, by name and number
/ports/TREE                   the commit, and the release on a clean tagged build
/ports/src/                   the programs of KDOS's own
/ports/docs/kdos/  /ports/docs/screenshots/  /ports/docs/kfs/
/ports/script/book/
```

## See also

- [Packaging: 70_image](../../kdos/05-developer/how-kdos-is-built.md#packaging-70_image): where this step sits in the build overview
- [Updating a machine](../../kdos/03-architecture/packaging.md#updating-a-machine): how `/ports` is used and replaced
- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): the `fetch` and `apply` commands
- [Sources and the archive](../01-preparing/sources.md): `sources.idx` and the `sources-<N>` releases
- [The recipe hash](../../kdos/03-architecture/packaging.md#e--the-recipe-hash): what the links feed into

<!-- book-nav -->
---

*Part XV. The image, chapter 383.* Previous: [382. The pack store and the base pack](100-packs.md) · [Contents](../README.md) · Next: [384. The /etc release lists](108-etc-pristine.md)
