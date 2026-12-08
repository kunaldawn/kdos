# Signing keys and trust

A KDOS machine accepts three kinds of thing from elsewhere: prebuilt host packages, which are
packages for the system itself; application [packs](../17-appendices/glossary.md#pack); and the
ports tree, the directory of build recipes that `kdos update fetch` installs. Each can carry a
signature. A signature is made with a secret key and checked with the matching public key, so the
machine decides whom to believe by the public keys it holds. It keeps them in directories, one
directory for each of the three kinds. Such a directory is called a [keyring]{.idx}, or a ring
for short.

TLS, the encryption behind HTTPS, has its own separate store of certificate authorities, the
organisations that vouch for a server's certificate.

Read this page when you want to install packages or packs that you or someone else built, or when
a program refuses a file because of its signature. The page covers:

- where each ring is and what the image puts in it;
- how to make a key and sign with it;
- how to trust a key, and how to stop trusting one;
- how to read a refusal.

## Installation

There is nothing to install. The keys are files, and the programs that read and write them are on
every image:

| Program | Provided by | Uses |
|:--|:--|:--|
| `kpkg keygen`, `sign`, `index --sign`, `verify-index`, `verify-pkg`, `binhost` | kpkg, compiled by `10_bootstrap`; see [kpkg](../03-bootstrap/120-kpkg.md) | [`/etc/kdos/keys`]{.idx} |
| `kdos-pack keygen`, `sign`, `index --sign`, `verify` | [kdos-pack](#port-kdos-pack) | [`/etc/kdos/keys/packs`]{.idx} |
| [`kdos-packd`]{.idx}, which checks a pack before it is installed | [kdos-packd](#port-kdos-packd) | `/etc/kdos/keys/packs` |
| `kdos update fetch` | [kdos-tools](#port-kdos-tools) | [`/etc/kdos/keys/tree`]{.idx} |
| [`update-ca-certificates`]{.idx}, the p11-kit trust module | [ca-certificates](#port-ca-certificates), [p11-kit](#port-p11-kit) | [`/etc/ca-certificates/trust-source/anchors`]{.idx} |

Signatures are Ed25519, a public-key signature algorithm. KDOS's own `libksig` makes and checks
them; see [Signing](../../kdos/03-architecture/packaging.md#signing).

The image ships these keys in each ring:

| Ring | Shipped key | From |
|:--|:--|:--|
| `/etc/kdos/keys` | `kdos-binhost.pub` and `kdos-release.pub`, the image's own build's, when the build found them; otherwise none | `70_image`'s `105_ports.sh`; `fs/etc/kdos/keys/` holds only the `README` |
| `/etc/kdos/keys/packs` | `kdos-packs.pub` | `fs/etc/kdos/keys/packs/` |
| `/etc/kdos/keys/tree` | `kdos-release.pub`, when the build had a release key; otherwise none | `70_image`'s `105_ports.sh` |

The live medium and an installed system carry the same rings, because the installer copies them
with the rest of the root filesystem.

## Configuration

Each ring is a directory under `/etc/kdos/keys`. To change what the machine trusts, you add or
remove files there. A few environment variables point a program at another directory or make it
stricter.

### /etc/kdos/keys/

This is the host ring. It holds the keys trusted for host packages: for the index of a
[binary host]{.idx}, which is a directory of prebuilt packages (see
[binhost](../17-appendices/glossary.md#binhost)), and for a package's own `.sig` file. The policy
is stated in the ring's `README`, which comes from `fs/etc/kdos/keys/README`:

<!-- kfs:include fs/etc/kdos/keys/README -->

One step of the image build fills this ring. It removes any keys already there, then installs each
of the build's two public keys that it finds. The step is in
`script/phases/70_image/105_ports.sh`:

<!-- kfs:include script/phases/70_image/105_ports.sh lines=195-203 pin=d1eaf4c2d7e4 -->

A program loads a ring like this:

- Every `*.pub` directly in the directory is trusted. The loader does not descend into `packs/` or
  `tree/`, and that is what keeps the three rings apart.
- `KPKG_KEYRING` names another directory for one [`kpkg`]{.idx} command.
- Every ring, this one and the two below, is read in name order and holds at most sixteen keys.
  Each `.pub` past the sixteenth is not trusted, and the loader names it on stderr, the error
  output (`DIR: a keyring holds at most 16 keys; NAME.pub is not trusted`).

### /etc/kdos/keys/packs/

This is the pack ring. `kdos-packd` and `kdos-pack verify` check application packs and pack indexes
against it.

You can point [`kdos-pack`]{.idx} at another directory with `kdos-pack verify --keys DIR` or with
`KDOS_KEYS`. `kdos-packd` checks against this directory only.

The shipped key comes from `fs/etc/kdos/keys/packs/kdos-packs.pub`:

<!-- kfs:include fs/etc/kdos/keys/packs/kdos-packs.pub -->

A public key file is one line: `kdos-pubkey-1`, the key in hex, and a name. What this key asserts
is in [Signing and trust](../../kdos/03-architecture/security-model.md#signing-and-trust).

### /etc/kdos/keys/tree/

This is the tree ring. A published ports tree comes with a signature file,
`kdos-ports.tar.xz.sig`, and `kdos update fetch` checks that file against this ring. The ring's
`README` comes from `fs/etc/kdos/keys/tree/README`:

<!-- kfs:include fs/etc/kdos/keys/tree/README -->

The image step that fills the ring is in `script/phases/70_image/105_ports.sh`:

<!-- kfs:include script/phases/70_image/105_ports.sh lines=185-194 pin=68e72034c604 -->

`fetch` learns where to look for the tree from [`/etc/kdos/update.conf`]{.idx}. That file is not
shipped; see [/etc/kdos/update.conf](../../kdos/06-reference/configuration.md#etckdosupdateconf).

### Environment variables

These variables change which ring a program reads, or make it refuse unsigned files:

| Variable | Read by | Does |
|:--|:--|:--|
| `KPKG_REQUIRE_SIG=1` | `kpkg` ([`kpkgadd`]{.idx}) | Refuses to install a package with no valid `.sig` beside it |
| `KPKG_KEYRING` | `kpkg` | Replaces `/etc/kdos/keys` |
| `KDOS_REQUIRE_SIG` | `kdos-pack verify`, from the caller; `kdos-packd`, from its own environment | Treats an unsigned pack as a failure |
| `KDOS_KEYS` | `kdos-pack` | Replaces `/etc/kdos/keys/packs`. `kdos-packd` reads it only for its status listing; its checks before a mount or an install always use `/etc/kdos/keys/packs` |
| `KDOS_TREE_KEYS` | `kdos update fetch` | Replaces `/etc/kdos/keys/tree` |

`kdos-packd` takes its variables from the script that starts it,
[`/etc/init.d/59_packd.sh`]{.idx}. That script sets no variable before its `supervise` line:

<!-- kfs:include fs/etc/init.d/59_packd.sh lines=25-26 pin=fca9ddd565f3 -->

### TLS trust anchors

Certificate authorities for TLS are not in any of these rings. They live in three places:

- The Mozilla bundle is `/usr/share/ca-certificates/mozilla.pem`.
- Your own roots go in `/etc/ca-certificates/trust-source/anchors/`.
- `update-ca-certificates` writes the combined [`/etc/ssl/cert.pem`]{.idx}.

Which library reads which file is in
[TLS trust anchors](../../kdos/03-architecture/security-model.md#tls-trust-anchors).

## Usage

Some commands below are run with `sudo`, because only root may write to the ring directories or
install a package.

### Listing what this machine trusts

The first command lists what is in each of the three ring directories. The second prints the pack
ring's keys:

```bash
ls /etc/kdos/keys /etc/kdos/keys/packs /etc/kdos/keys/tree
cat /etc/kdos/keys/packs/*.pub
```

Each `.pub` is one trusted key. `kpkg` and `kdos-pack` print a key's 16-character id when they make
a key or verify with it. The id is a name that lets a person tell keys apart. It grants nothing.

### Trusting a binary host

A binary host is a directory of prebuilt packages with an index, the file `PACKAGES` that lists
them. To make your machines trust one, you sign it on the machine that builds and give the public
key to the machines that install.

On the machine that builds:

1. Make a key pair. You do this once:

   ```bash
   kpkg keygen builder
   ```

   The command writes two files and prints the key's id (`==> Key <id>`). `builder.key` is the
   secret half, with mode 0600, and `builder.pub` is the public half. An existing `builder.key` is
   never overwritten: a second `keygen builder` ends
   `ERROR: cannot write builder.key (it must not already exist)`.

2. Index and sign a directory of packages:

   ```bash
   kpkg index /repo --sign builder.key
   ```

   The command writes `PACKAGES`, `PACKAGES.sig`, and a `.sig` beside every package. It reports
   `Indexed N package(s) and M delta(s) into /repo/PACKAGES`, `Signed with key <id>` and
   `Wrote N package signature(s)`. It refuses a secret key that group or others can read:
   `ERROR: builder.key is readable by other users — refusing to sign with it`.

On every machine that should use it:

3. Copy the public half into the host ring:

   ```bash
   sudo cp builder.pub /etc/kdos/keys/
   ```

4. Check the index, then install from it. The second command installs `zlib` from the binary host
   in `/repo`:

   ```bash
   kpkg verify-index /repo
   sudo kpkg binhost /repo zlib
   ```

   `verify-index` prints `signature good (key <id>)`. The id is that of the key that verified,
   which may differ from the id the signature names. `binhost` makes three tests before it uses a
   package; they are in [The binary host](../../kdos/03-architecture/packaging.md#the-binary-host).
   Building a binary host with the image is on [The binary host](../15-image/010-binhost.md).

### Signing one package

A package can travel on its own, without an index. In that case you sign the package file itself,
and the other machine checks it with `verify-pkg`:

```bash
kpkg sign <package>.tar.xz builder.key    # writes <package>.tar.xz.sig
kpkg verify-pkg <package>.tar.xz
```

`verify-pkg` prints `signature good (key <id>)` when the signature verifies. Otherwise it prints
`ERROR: <package>.tar.xz: NO trusted signature` and exits with status 1. That happens for:

- a file changed after it was signed;
- a key that is not in the ring;
- an empty ring;
- no `.sig` at all.

`kpkgadd`, which installs a package file, is more lenient unless you tell it otherwise:

- When it finds a `.sig` and `/etc/kdos/keys` holds a key, it checks the signature and refuses the
  package when it does not verify.
- A package with no `.sig` is installed.
- A package with a `.sig` is also installed on a machine whose ring is empty, which is how an
  image built without the keys ships it.
- `KPKG_REQUIRE_SIG=1` refuses both of those.

### Signing packs with your own key

Packs have their own key and their own ring, and `kdos-pack` is the tool for both.

1. Make a pack key, on the machine that makes packs:

   ```bash
   kdos-pack keygen mypacks
   ```

   The command writes `mypacks.key` (0600) and `mypacks.pub`, and prints the key's id beside the
   public file's name (`mypacks.pub  <id>`).

2. Sign a pack, or a directory of packs and its index:

   ```bash
   kdos-pack sign app.kpack mypacks.key
   kdos-pack index ./packs --sign mypacks.key
   ```

   `sign` prints `app.kpack signed`, and `index` prints `./packs/PACKAGES  N entries, signed`.
   Both refuse a secret key that group or others can read:
   `kdos-pack: mypacks.key is readable by other users — refusing to sign with it`.

3. On every machine that should accept your packs, put the public half in the pack ring. To trust
   only your packs, remove the shipped key as well. No pack the build makes is signed with the
   shipped key, including the optional KDOS base pack on the medium, so removing it refuses
   nothing the image carries:

   ```bash
   sudo cp mypacks.pub /etc/kdos/keys/packs/
   sudo rm /etc/kdos/keys/packs/kdos-packs.pub
   ```

4. Check a pack against the ring:

   ```bash
   kdos-pack verify app.kpack
   ```

   The command prints one of three things: `<pack id>: signed by <key id>`, `<pack id>: unsigned`,
   or the reason the signature failed. The failures are:

   - A signature by a key that is not in the ring reads `bad signature`, the same as a pack
     changed after it was signed, and exits 2. `--keys DIR` or `KDOS_KEYS` names a directory to
     try instead.
   - With an empty ring a signed pack reads
     `signed, but this machine has no key to check it with` and exits 2.
   - With `KDOS_REQUIRE_SIG=1` an unsigned pack reads `unsigned, and KDOS_REQUIRE_SIG is set` and
     exits 2.

How packs are built and composed is in
[Building a pack](../../kdos/03-architecture/packs-and-boxes.md#building-a-pack).

### Refusing unsigned packs

`kdos-packd` is the daemon, a program that runs in the background, that installs packs. It accepts
an unsigned pack unless `KDOS_REQUIRE_SIG` is set in its environment. To set it:

1. As root, edit `/etc/init.d/59_packd.sh` and add `export KDOS_REQUIRE_SIG=1` on the line before
   `supervise "$NAME" "$DAEMON"`.
2. Restart the daemon: `sudo service restart packd`.
3. From then on `kdos-packd` refuses an unsigned pack at install. A pack mounted straight from a
   medium is not covered; see
   [How an application is verified](../../kdos/03-architecture/security-model.md#how-an-application-is-verified).

To see what the daemon would decide about a pack before you import it, run
`KDOS_REQUIRE_SIG=1 kdos-pack verify <pack>`, which makes the same check.

### Following a ports tree you publish

`kdos update fetch` installs a ports tree from a signed archive. If you publish your own tree,
your machines need your key in the tree ring.

A tree is signed with a `kpkg` key. Make one with `kpkg keygen mytree`, and sign the archive with
`kpkg sign kdos-ports.tar.xz mytree.key`.

`ports/publish --release <tag>`, which publishes a whole system release, signs the tree it uploads
itself:

- It signs the tree with the key `--key` names, else `$KDOS_RELEASE_KEY`, else
  `build/keys/kdos-release.key`.
- It signs the release index `kdos-update.idx` with the same key and with
  `build/binhost-key/kdos-binhost.key` as well. A machine whose `/etc/kdos/keys/` holds either
  `.pub` can therefore read the index, and the index is how it finds its binhost and slot image.

The archive must hold the tree's `TREE` stamp, `core/` and `sources.idx`, or `fetch` refuses it
after the signature has verified.

On each machine that should follow your tree:

1. Replace the tree ring's key with the public half of the key you sign trees with:

   ```bash
   sudo rm /etc/kdos/keys/tree/*.pub
   sudo cp mytree.pub /etc/kdos/keys/tree/
   ```

2. Point `fetch` at where you publish. Either set `tree =` in `/etc/kdos/update.conf`, or name the
   place once on the command line:

   ```bash
   sudo kdos update fetch --from /media/stick/release
   ```

   A directory or URL must hold `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig`.

No published, signed tree has been followed this way yet. If you meet a refusal, the fault may be
in this procedure as well as in the tree.

### Trusting a local certificate authority

A local certificate authority is one you run yourself, for example to sign the certificates of
servers on your own network. Copy its root certificate into the anchors directory, then run
`update-ca-certificates` to write the combined file again:

```bash
sudo cp root.crt /etc/ca-certificates/trust-source/anchors/   # PEM only
sudo update-ca-certificates
```

Firefox, LibreWolf and Thunderbird keep their own store, so they need the root added in their own
settings.

### Removing trust

Delete the key's `.pub` from its ring. There is no revocation list and no cache. Every
verification reads the ring afresh, so the next one does not try the deleted key.

## Tips

- Keep every `.key` file off the machines that only verify. A secret key is needed only where you
  sign.
- A build keeps its release key, `kdos-release.key`, and the kernel's module-signing key in
  `build/keys/`, and the binary host's key in `build/binhost-key/`. `make clean` and
  `make cleanbuild` leave both directories in place.
- Look after the release key. If you lose it, images already written keep trusting a key nobody
  can sign trees with.
- The binary host's key is made only when it is missing, so deleting `build/binhost-key/` by hand
  is what makes a new one. The next `KDOS_MAKE_BINHOST=1` build signs with the new key, and every
  machine holding the old `kdos-binhost.pub` refuses the new index until it is given the new one.
- A key placed in the wrong ring is trusted only for that ring's kind of file. A pack key copied
  into `/etc/kdos/keys` would make its holder a trusted source of host packages.
- `kdos explain libksig` prints the design note on why a key id is not a key; see
  [kdos explain](../../kdos/04-programs/kdos-command.md#kdos-why-and-kdos-explain).

## Troubleshooting

**`kpkg verify-index` or `kpkg binhost` prints `no trusted keys in /etc/kdos/keys`.**
The ring is empty: the image was built without its build's keys, or they were deleted. Copy the
builder's `.pub` in. `kpkg binhost` exits 2 for this, for a missing index, and for a failed
verification.

**`kpkg binhost` prints `no trusted signature — refusing to use it`.**
There are two possible causes. `PACKAGES.sig` was made by a key that is not in `/etc/kdos/keys`, or
the index changed after it was signed. `binhost` exits 2. Run `kpkg verify-index <dir>` to see
which. After you change anything in the directory, re-index with `--sign` on the build machine.

**`kpkg binhost` exits 1 and says `build from source`.**
This is a match failure, not a trust failure. The binhost has no such package, or its
architecture, build configuration or recipe hash differs from this machine's; the message says
which. `binhost` installs nothing, so build the port with `kpkg install`.

The build configuration is read from `CC` and its version, `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and
`KDOS_TARGET`. A message of `different build config` therefore usually means the client's
environment is not the one the index was written under; see
[The binary host](../../kdos/03-architecture/packaging.md#the-binary-host).

**`kdos update check` reports `no-key` or `fetch-failed`.**
Run `sudo kdos update fetch` to see the reason. `fetch` works in this order:

- It reads the ring first. An image built without a release key has an empty
  `/etc/kdos/keys/tree`, and `fetch` stops there, before any download, with
  `no trusted tree key in /etc/kdos/keys/tree` and the state `no-key`.
- With a key, and no `/etc/kdos/update.conf`, it downloads from the project's latest release. A
  release that carries no tree ends
  `kdos update: https://github.com/kunaldawn/kdos/releases/latest/download/kdos-ports.tar.xz could not be downloaded`,
  after curl's `The requested URL returned error: 404`.
- A tree whose signature does not verify, or whose `TREE` stamp is older than the installed one,
  is refused.

The states are in [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update).

**A pack import is refused.**
Read the daemon's log, `/run/kdos-svc.kdos-packd.log`. The daemon refuses a bad payload hash, a
bad signature, or a signature by a key that is not in `/etc/kdos/keys/packs`.
`kdos-pack verify <pack>` reports the same state without installing.

**`curl` accepts a local root and a GnuTLS program does not, or the reverse.**
The two sides read different files:

- `update-ca-certificates` updates OpenSSL's `/etc/ssl/cert.pem` and reports
  `/etc/ssl/cert.pem: the Mozilla bundle and N local anchor file(s)`.
- GnuTLS reads the anchors directory through p11-kit at once, so `trust list` shows a new root
  before `update-ca-certificates` has run.

`update-ca-certificates` accepts only PEM, the text form of a certificate. It skips a file in DER,
the binary form, and says `<file> holds no PEM certificate, skipped`. Convert the file with
`openssl x509 -in root.der -inform der -out root.crt`.

## Known gaps

- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported):
  the boot loader is unsigned
- Unsigned packs and unenforced module signatures, among the points in
  [Security](../../kdos/06-reference/known-gaps.md#security)

## See also

- [Signing and trust](../../kdos/03-architecture/security-model.md#signing-and-trust): the three
  rings and what each key asserts
- [Signing](../../kdos/03-architecture/packaging.md#signing) and
  [The binary host](../../kdos/03-architecture/packaging.md#the-binary-host): the package side
- [How an application is verified](../../kdos/03-architecture/security-model.md#how-an-application-is-verified):
  the checks `kdos-packd` makes
- [Module signing](../../kdos/03-architecture/security-model.md#module-signing): the kernel's own key
- [/etc/kdos/keys/](../../kdos/06-reference/configuration.md#etckdoskeys): the reference
- [The binary host](../15-image/010-binhost.md), [The recipe tree and the source offer](../15-image/105-ports.md),
  [kpkg](kpkg.md), [Packs](packs.md), [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 412.* Previous: [411. SSH server](ssh-server.md) · [Contents](../README.md) · Next: [413. NetworkManager](networkmanager.md)
