## About

akonadi-search finds text in the data of [akonadi](#port-akonadi). An agent indexes mail, contacts
and calendars with [xapian-core](#port-xapian-core). KMail, KAddressBook and Merkuro search the
index, and a KRunner plugin finds contacts.

## Flags

- `-D AKONADISEARCH_ENABLE_KRUNNER_RUNNER=ON` — the default, pinned so that the contacts plugin
  cannot drop out.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — without [corrosion](#port-corrosion) HTML mail is
  silently converted by Qt, not by the Rust parser that upstream calls safe.
- `CARGO_HOME="$SRC_ROOT/.cargo"` — keep cargo's files in the work directory.

## Notes

Unpack the vendor bundle into `agent/rs/htmlparser`, where cargo looks for its configuration. A
version bump needs a new bundle; see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
