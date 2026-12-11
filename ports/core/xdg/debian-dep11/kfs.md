## About
This port is data, not a program: Debian trixie's AppStream catalogue, which describes every
Debian desktop application by name, summary, description, categories and package. Debian
publishes it in its DEP-11 format as the file `Components-amd64.yml.gz` of its `main` archive.
The port installs two things:

- the catalogue, as `/usr/share/swcatalog/yaml/debian-trixie-main.yml.gz`;
- the 64×64 icons the catalogue names, under
  `/usr/share/swcatalog/icons/debian-trixie-main/64x64`.

Nothing reads it but [kdos-discover](#port-kdos-discover), which uses it in two ways. The
applications in kdos-appbox's catalogue take their descriptions from it. Discover's Debian lane
(origin `kdos-store`) also searches it for the applications no catalogue row names, and
kdos-appbox builds one of those into a box on request. Discover reads the file through
libappstream's OS catalogue with no network.

## Notes
- **The source is a dated snapshot.** The file on `deb.debian.org` changes with every point
  release. So the URL names `snapshot.debian.org`'s copy of the archive as of the `version` date.
  That copy never changes, and the recipe's two sha256 lines pin it. A sha256 line holds a
  checksum, a fingerprint that a changed file does not match. To take a newer catalogue, set a new
  `version` date and the sha256 of both files, then run `ports/publish debian-dep11`.
- **Its 64×64 icons are installed; its screenshots are not.** The archive's `icons-64x64.tar.gz`,
  from the same snapshot, holds one PNG per `cached` icon the catalogue names: about 2,100 files
  and 7.4 MB.

  libappstream looks for a cached icon under `icons/<Origin>/<size>/` beside the catalogue. The
  catalogue's `Origin` is `debian-trixie-main`, so that is the directory the icons are unpacked
  into. Under any other name a Debian application shows its stock icon or a generic one.

  The tarball is flat: one file per icon with no wrapping directory. `kpkg` unpacks a later
  source into `$SRC_ROOT`, beside the source directory, where the icons would lie loose among
  whatever else is there. So `build.sh` unpacks the tarball again from `$PORT_SRC`, straight into
  the icon directory. Its members are marked executable, and `build.sh` takes that mark off.

  Screenshots are named under `MediaBaseUrl`, on `appstream.debian.org`. kdos-discover shows only
  a picture that is a file on the machine, so a Debian application shows no screenshot rather
  than a download nobody asked for.
