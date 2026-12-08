## About

akonadi-search is full-text search over the data in [akonadi](#port-akonadi), the service that
stores mail, contacts and calendars for the KDE PIM (personal information management)
applications. It has several parts:

- The indexing agent, `akonadi_indexing_agent`, writes mail, contacts and calendars into
  [xapian-core](#port-xapian-core) databases as they change.
- The search plugin answers the Akonadi server's searches from those databases.
- The libraries let KMail, KAddressBook and Merkuro query them directly.
- A KRunner plugin finds contacts from the search field, and comes with its settings page.
- The port also carries the debug dialog that akonadiconsole opens.

## Flags

- `-D AKONADISEARCH_ENABLE_KRUNNER_RUNNER=ON` — builds the KRunner contacts plugin, which makes
  [krunner](#port-krunner) a requirement of the configure step. It is upstream's default on
  Linux. Passing it stops a change of default from dropping the plugin without notice.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — makes [corrosion](#port-corrosion) a
  requirement. Upstream looks for it as optional. Without it `akonadi_html_to_text`, which turns HTML
  mail into the text the indexer stores, falls back to `QTextDocument` instead of the
  `html2text` Rust crate upstream calls the safe parser.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — takes KMime, KDE's library for mail messages, from
  its Frameworks package. The configure step asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. With the flag `KF6Mime` is required, so the fallback can never be taken.
  [kmime](#port-kmime) installs `KF6Mime`.
- `CARGO_HOME="$SRC_ROOT/.cargo"` — keeps the registry and cache of cargo, Rust's build tool, in
  the work directory. The build then writes nothing to the builder's home and starts from the
  same empty state on every machine.
- `RUSTFLAGS="-C target-feature=-crt-static"` — links the Rust code against musl, the C library
  KDOS uses, dynamically. The musl target links statically unless told otherwise; see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
- `CARGO_NET_OFFLINE=true` — keeps cargo off the network. A crate (a Rust package) missing from
  the bundle then fails the build by name instead of being fetched.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The HTML parser is the `htmlparser` crate under `agent/rs/htmlparser`. It is a static library
that Corrosion builds with [rust](#port-rust) and links into `akonadi_html_to_text` through
`cxx`.

Its 63 dependency crates come from the port's vendor bundle,
`akonadi-search-vendor-<version>.tar.xz`, an archive that holds them so the build needs no
network. `ports/fetch` makes the bundle from the crate's `Cargo.lock` with
`vendordir = agent/rs/htmlparser`. `build.sh` unpacks it into the same directory, where cargo
finds the bundle's `.cargo/config.toml` (see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).
A version bump means a new bundle, its own `sha256 =` line and `ports/publish akonadi-search`.

KRunner and the Plasma search field load the KRunner plugin in the session; nothing in this port
starts it. `KF6TextUtils` comes from [ktextaddons](#port-ktextaddons).
