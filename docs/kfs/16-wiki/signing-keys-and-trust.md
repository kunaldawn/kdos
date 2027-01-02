# Signing keys and trust

KDOS checks the signature of what it takes from elsewhere: prebuilt packages and system images,
application [packs](../17-appendices/glossary.md#pack), and the ports tree. It trusts the public keys in
three directories, called [keyrings]{.idx term="keyring"}. This page shows how to make a key, sign with
it, and decide which keys a machine trusts.

What each key vouches for is in
[Signing and trust](../../kdos/03-architecture/security-model.md#signing-and-trust).

## Installation

The tools are on every image:

| To sign or check | Use | From |
|---|---|---|
| Packages and the ports tree | `kpkg` | [kdos-kpkg](#port-kdos-kpkg) |
| Packs | `kdos-pack` | [kdos-pack](#port-kdos-pack) |
| Certificates for HTTPS | [`update-ca-certificates`]{.idx} | [ca-certificates](#port-ca-certificates) |

## Configuration

### The three keyrings

| Directory | Trusted for | Ships with |
|---|---|---|
| [`/etc/kdos/keys/`]{.idx term="/etc/kdos/keys"} | The release index, prebuilt packages and system images | `kdos-binhost.pub`, `kdos-release.pub` |
| [`/etc/kdos/keys/packs/`]{.idx term="/etc/kdos/keys/packs"} | Application packs | `kdos-packs.pub` |
| [`/etc/kdos/keys/tree/`]{.idx term="/etc/kdos/keys/tree"} | The ports tree `kdos update fetch` takes | `kdos-release.pub` |

Each `.pub` file is one trusted key, and a directory holds at most sixteen. The first and the third
have the keys of whoever built the image. An image built without keys ships them empty, and then takes
no published update until you copy keys in. Nothing KDOS builds is signed with `kdos-packs.pub`.

**Put a key only in the directory for its purpose.** A pack key in `/etc/kdos/keys/` could also sign
packages for your system.

### Environment variables

| Variable | Does |
|---|---|
| `KPKG_REQUIRE_SIG=1` | `kpkg` refuses a package with no valid signature |
| `KPKG_KEYRING` | Another directory in place of `/etc/kdos/keys`, for `kpkg` |
| `KDOS_REQUIRE_SIG=1` | `kdos-pack verify`, and `kdos-packd` when it is set for the daemon, refuse an unsigned pack |
| `KDOS_KEYS` | Another directory in place of `/etc/kdos/keys/packs`, for `kdos-pack` |
| `KDOS_TREE_KEYS` | Another directory in place of `/etc/kdos/keys/tree`, for `kdos update fetch` |

`sudo` drops variables, so write `sudo env KPKG_REQUIRE_SIG=1 kpkgadd …`.

## Usage

### Listing what this machine trusts

```bash
ls /etc/kdos/keys /etc/kdos/keys/packs /etc/kdos/keys/tree
```

A key's 16-character id, which the tools print, only helps you tell keys apart. It proves nothing.

### Trusting a binary host

On the machine that builds, make a key once, then index and sign the directory of packages:

```bash
kpkg keygen builder
kpkg index /repo --sign builder.key
```

`builder.key` is the secret half. Keep it on that machine, readable by you alone: `kpkg` and
`kdos-pack` refuse one that others can read, and never overwrite one. Sign again after every change to the directory.

On each machine that installs, trust the public half and check the index:

```bash
sudo cp builder.pub /etc/kdos/keys/
kpkg verify-index /repo
```

Installing from it is in [Using a binary host](kpkg.md#using-a-binary-host). A KDOS build signs its own
binary host and puts the key beside it; see [The binary host](../15-image/010-binhost.md).

### Signing one package

```bash
kpkg sign <package>.tar.xz builder.key    # writes <package>.tar.xz.sig
kpkg verify-pkg <package>.tar.xz
```

`verify-pkg` prints `signature good`, or `NO trusted signature` and exits 1. `kpkgadd` refuses a
package whose signature is bad. **It installs one that has no signature**, and any package when the
keyring is empty, unless `KPKG_REQUIRE_SIG=1` is set.

### Signing packs with your own key

```bash
kdos-pack keygen mypacks                         # mypacks.key and mypacks.pub
kdos-pack sign app.kpack mypacks.key             # one pack
kdos-pack index ./packs --sign mypacks.key       # a directory of packs
```

To sign a set as you export it, name the key in `KDOS_PACK_KEY`; see
[Exporting a set of applications](packs.md#exporting-a-set-of-applications).

On each machine that should accept your packs:

```bash
sudo cp mypacks.pub /etc/kdos/keys/packs/
kdos-pack verify app.kpack
```

To trust only your own, also delete `/etc/kdos/keys/packs/kdos-packs.pub`.

| `verify` prints | Means |
|---|---|
| `signed by <key id>`, `unsigned` | The pack passes. Exit 0 |
| `bad signature` | The pack was changed, or its key is not in the keyring. Exit 2 |
| `signed, but this machine has no key to check it with` | The keyring is empty. Exit 2 |

`--keys DIR` checks against another directory.

### Refusing unsigned packs

`kdos-packd` accepts a pack with no signature. To refuse them:

1. In `/etc/init.d/59_packd.sh`, add `export KDOS_REQUIRE_SIG=1` on the line before
   `supervise "$NAME" "$DAEMON"`.
2. Run `sudo service restart packd`.

A pack used straight from an installation medium is not covered.

### Following a ports tree you publish

Sign the archive of the tree with a `kpkg` key. It must hold the tree's `TREE` stamp, `core/` and
`sources.idx`:

```bash
kpkg keygen mytree
kpkg sign kdos-ports.tar.xz mytree.key
```

On each machine, put your key in place of KDOS's, and fetch:

```bash
sudo rm /etc/kdos/keys/tree/*.pub
sudo cp mytree.pub /etc/kdos/keys/tree/
sudo kdos update fetch --from /media/stick/release
```

Set `tree =` in `/etc/kdos/update.conf` to make that the usual place. `ports/publish --release <tag>`
signs a whole release for you, with `--key`, `$KDOS_RELEASE_KEY` or `build/keys/kdos-release.key`.

### Trusting a local certificate authority

The certificates for HTTPS are apart from the keys above. Copy your authority's root certificate in,
and write the combined file again:

```bash
sudo cp root.crt /etc/ca-certificates/trust-source/anchors/
sudo update-ca-certificates
```

The file must be PEM, the text form. Convert a binary one first:
`openssl x509 -in root.der -inform der -out root.crt`. Firefox, LibreWolf and Thunderbird keep their own
list, so add the certificate in their settings too.

### Removing trust

Delete the key's `.pub` file. It counts from the next check on. There is no revocation list.

## Tips

- Keep every `.key` file off the machines that only check.
- A KDOS build keeps its keys in `build/keys/` and `build/binhost-key/`, and `make clean` leaves both.
  **Back up `build/keys/kdos-release.key`.** If you lose it, the images you have given out can never take
  a tree from you again.
- If you delete `build/binhost-key/`, the next build makes a new key, and every machine refuses the new
  index until it has the new `kdos-binhost.pub`.

## Troubleshooting

`no trusted keys in /etc/kdos/keys`
: The keyring is empty. Copy the builder's `.pub` file in.

`no trusted signature — refusing to use it`
: The index was changed after it was signed, or its key is not trusted. Sign the directory again on the
  build machine, or copy the key in.

`kpkg binhost` says `build from source`
: This is not about trust. The package does not match this machine; the message says how. See
  [Using a binary host](kpkg.md#using-a-binary-host).

`kdos update check` reports `no-key`
: The image was built without keys. Copy the release's in; see
  [Updating](updating.md#troubleshooting).

A pack import is refused
: Run `kdos-pack verify <pack>`, and read `/run/kdos-svc.kdos-packd.log`.

`curl` accepts your certificate authority and another program does not, or the reverse
: GnuTLS programs read the anchors directory at once. OpenSSL programs, `curl` among them, read
  `/etc/ssl/cert.pem`, which `update-ca-certificates` writes. Run it again, and look for
  `holds no PEM certificate, skipped`.

## Known gaps

- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [Security](../../kdos/06-reference/known-gaps.md#security): unsigned packs, and module signatures that are
  not enforced

## See also

- [Signing](../../kdos/03-architecture/packaging.md#signing): how packages are signed
- [How an application is verified](../../kdos/03-architecture/security-model.md#how-an-application-is-verified)
- [TLS trust anchors](../../kdos/03-architecture/security-model.md#tls-trust-anchors): which program reads which file
- [The recipe tree and the source offer](../15-image/105-ports.md), [kpkg](kpkg.md), [Packs](packs.md),
  [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 418.* Previous: [417. SSH server](ssh-server.md) · [Contents](../README.md) · Next: [419. NetworkManager](networkmanager.md)
