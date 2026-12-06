## About
Debian trixie's AppStream catalogue, the DEP-11 `Components-amd64.yml.gz` of its `main`
archive, installed as `/usr/share/swcatalog/yaml/debian-trixie-main.yml.gz`, with the 64×64 icons the
catalogue names under `/usr/share/swcatalog/icons/debian-trixie-main/64x64`. It describes every
Debian desktop application by name, summary, description, categories and package, and nothing
reads it but [kdos-discover](#port-kdos-discover): the catalogue's applications take their
descriptions from it, and Discover's Debian lane (origin `kdos-store`) searches it for the
applications no catalogue row names, which kdos-appbox builds into a box on request. Discover
reads it through libappstream's OS catalogue with no network.

## Notes
- **The source is a dated snapshot.** `deb.debian.org`'s file changes with every point release,
  so the URL names `snapshot.debian.org`'s copy of the archive as of the `version` date, which
  never changes and which the recipe's two sha256 lines pin. A newer catalogue is a new `version`
  date and the sha256 of both files, then `ports/publish debian-dep11`.
- **Its 64×64 icons are installed; its screenshots are not.** The archive's `icons-64x64.tar.gz`,
  from the same snapshot, holds one PNG per `cached` icon the catalogue names, about 2,100 files
  and 7.4 MB. libappstream finds a cached icon under `icons/<Origin>/<size>/` beside the
  catalogue, and the catalogue's `Origin` is `debian-trixie-main`, so that is the directory the
  icons are unpacked into; under any other name a Debian application shows its stock icon or a
  generic one. The tarball is flat, one file per icon with no wrapping directory: `kpkg` unpacks
  a later source into `$SRC_ROOT`, beside the source directory, where the icons would lie loose
  among whatever else is there, so `build.sh` unpacks it again from `$PORT_SRC` straight into the
  icon directory. Its members are marked executable, which `build.sh` takes off. Screenshots are named
  under `MediaBaseUrl`, on `appstream.debian.org`; kdos-discover shows only a picture that is a
  file on the machine, so a Debian application shows no screenshot rather than a download nobody
  asked for.
