## About
tealdeer is a fast client for the tldr pages, the community's short, example-first help pages.
`tldr tar`, for example, shows the handful of `tar` command lines people actually need. The
program is `tldr`.

A plain tealdeer has no pages until `tldr --update` downloads them, so this port ships them. The
recipe's second source is the tldr-pages release archive, and the build installs its English pages
with the program. As a result `tldr` answers with no network.

## Notes
The pages are installed in the layout of a downloaded cache,
`/usr/share/tldr/tldr-pages/pages.en/`, because tealdeer looks pages up only under
`<cache_dir>/tldr-pages/`.

The configuration that points tealdeer there is `/etc/skel/.config/tealdeer/config.toml`. A new
account's home is copied from `/etc/skel`, so each new account starts with this file. It sets
three keys:

- `cache_dir = "/usr/share/tldr"` — use the shipped pages, instead of `~/.cache/tealdeer`.
- `auto_update = false` — tealdeer's own default, written out. An update would rewrite
  `/usr/share/tldr`, which an ordinary user cannot write.
- `warn_cache_age = "never"` — turn off the warning about old pages. tealdeer judges the cache's
  age by the modification time of its pages directory. A package's files carry the pinned
  timestamp packages are rolled with, so the warning would print on every lookup.

The file has to be in each home because tealdeer reads no system-wide configuration. It reads
only `~/.config/tealdeer/config.toml`, a `config.toml` in the directory `TEALDEER_CONFIG_DIR`
names, or the file `--config-path` names. An account whose home has no
`~/.config/tealdeer/config.toml` falls back to `~/.cache/tealdeer`, finds no pages there, and is
told to run `tldr --update`.

A new pages release changes two files. [kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg)
unpacks the pages archive into `$SRC_ROOT`, beside the program's source, and `build.sh` copies from
`$SRC_ROOT/tldr-<pages version>/pages` by its literal directory name. So the new version goes into
`build.sh` as well as the `source` line.

tealdeer itself is built from a
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`tealdeer-vendor-<version>.tar.xz`, an archive of the Rust crates it depends on. `ports/fetch`
makes it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
