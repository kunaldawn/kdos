/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — readers for what the KDOS tools print
 *
 * EVERY ANSWER COMES FROM THE TOOL THAT OWNS IT. Whether an application is
 * installed is `kdos-appbox catalogue`'s answer, what a box is made of is
 * `kdos-box list`'s, what the pack store holds is kdos-packd's and what the
 * host has is kpkg's. These functions only read those outputs; a second
 * derivation of any of them here would be a second answer that drifts.
 *
 * The one file read directly is the catalogue itself, for what no command
 * prints: each row's parent chain (how many images an install builds, which is
 * the install's progress), its Debian packages (which AppStream component
 * describes it), and for an application no component describes, its `deb`
 * and `about` rows.
 * ---------------------------------
 */

#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace Kdos
{

// ── the catalogue file ──────────────────────────────────────────────────

struct CatalogueRow {
    QString kind; // base, runtime, app or data
    QString id;
    QString parent; // empty for a base
    QStringList packages;
    QString name;
    QString category;
    QString tagline;
    quint64 bytes = 0;
    // A `deb` or `repo` row names this id: the application is its
    // publisher's own package, which no Debian component describes; a `repo`
    // row's comes from the publisher's apt repository.
    bool vendorDeb = false;
    bool vendorRepo = false;
    // A `bin` row names this id: the application is its publisher's own
    // archive, unpacked into its box.
    bool vendorDownload = false;
    // An `about` row's fields, for a row no Debian component describes; a
    // component fills only what these leave empty.
    QString license;
    QString author;
    QString homepage;
    QString description; // plain text
    // The `cmd` rows naming this id: the commands its box gives the host,
    // each a shim and no launcher.
    QStringList commands;
};

struct CatalogueGroup {
    QString id;
    QString description;
    QStringList members;
};

struct Catalogue {
    QHash<QString, CatalogueRow> rows;
    QStringList offered; // app and data rows, in file order
    QList<CatalogueGroup> groups;

    // The rows an install of `id` builds, from the base up; 0 when a parent
    // is missing or the chain runs past 16 rows, where kdos-appbox refuses it.
    int chainLength(const QString &id) const;
    const CatalogueGroup *group(const QString &id) const;
};

Catalogue parseCatalogue(const QByteArray &text);

// ── kdos-appbox catalogue [--groups] ────────────────────────────────────

struct CatalogueListing {
    QString id;
    QString name;
    QString category;
    QString parent;
    QString tagline;
    quint64 bytes = 0;
    bool installed = false;
    // The row's last field, `proprietary` for a row under its vendor's
    // licence; `box`, or no such field, is a plain box application.
    bool proprietary = false;
};

QList<CatalogueListing> parseCatalogueListing(const QByteArray &out);
QList<CatalogueGroup> parseGroupListing(const QByteArray &out);

// ── /ports/groups ───────────────────────────────────────────────────────

// The native groups: `group <id> <title>`, then member ports up to the next
// group line; `#` starts a comment. A group whose id is the id of a
// catalogue group is the same group, its native half.
struct NativeGroup {
    QString id;
    QString title;
    QStringList members;
};

QList<NativeGroup> parseNativeGroups(const QByteArray &text);

// What a member installs when it is a meta port, a recipe with no `source =`
// line whose build.sh runs no command, which installs nothing of its own and
// pulls in its `depends` (kde-gear-games): those names. Empty for any other
// recipe, a port with no source whose build.sh writes files
// (noto-cjk-prefer-zh) among them. The rule is kinstall's (probe.c).
QStringList metaPortMembers(const QByteArray &kpkgbuild, const QByteArray &buildSh = {});

// ── kdos-appbox catalogue --chain ───────────────────────────────────────

// A base or runtime row: its measured size and whether its image is built.
struct ChainRow {
    QString id;
    QString parent; // empty for a base
    quint64 bytes = 0;
    bool built = false;
};

QHash<QString, ChainRow> parseChainListing(const QByteArray &out);

// ── kdos-appbox catalogue --updates ─────────────────────────────────────

// A store box whose image is not the digest the catalogue gives its chain
// now: `kdos-appbox update` builds it again. `built` is empty for an image
// that carries no digest.
struct CatalogueUpdate {
    QString id;
    QString built;
    QString wanted;
};

QHash<QString, CatalogueUpdate> parseUpdateListing(const QByteArray &out);

// What a store-lane build of an application on `parent` adds to its own
// size: the bytes of every row up its chain whose image is not built yet.
// A row the listing does not name adds nothing, and the walk stops after 16
// rows, where kdos-appbox refuses a chain.
quint64 unbuiltChainBytes(const QHash<QString, ChainRow> &chain, const QString &parent);

// ── kdos-packd ──────────────────────────────────────────────────────────

struct PackRow {
    QString id;
    QString version;
    QString kind;
    QString state; // mounted, installed or available
    QString origin; // store or medium
    quint64 size = 0;
};

// A reply is its lines and a last line `ok` or `err <why>`. A reply that
// never reached `ok` is a failure, whatever came before it.
bool replyOk(const QByteArray &reply, QString *error = nullptr);
QList<PackRow> parsePackList(const QByteArray &reply);

// `key = value` lines: packd's `info`, `kdos-pack extract-meta`. A repeated key
// keeps every value, in order.
using Meta = QMap<QString, QStringList>;
Meta parseMeta(const QByteArray &text);
QString metaValue(const Meta &meta, const QString &key);

// ── kdos-box list ───────────────────────────────────────────────────────

struct BoxRow {
    QString name;
    QString base; // "-" when the profile records none
    QString state;
    QString persistence;
    QString accent;
    quint64 disk = 0;
};

// Reads `kdos-box list --json` and, from a kdos-box that does not know the
// flag, the column table it prints instead.
QList<BoxRow> parseBoxList(const QByteArray &out);

// ── kdos-appbox appimage list ───────────────────────────────────────────

// An installed AppImage, by its box: what its image's labels say of the file.
struct AppImageRow {
    QString box;
    QString name;
    QString version; // empty when the file named none
    QString sha256;
    QString source; // the file it was installed from, which may be gone
};

QHash<QString, AppImageRow> parseAppImages(const QByteArray &out);

// ── kdos-box profile <box> ──────────────────────────────────────────────

// What a box is allowed, as `kdos-box profile` reports it enforced: each
// `key = value  mechanism` line's first value word, and every `!` line, which
// names something asked for that cannot be delivered. `grant` keeps its whole
// list; a box with none says `none`.
struct BoxGrants {
    QMap<QString, QString> values;
    QStringList warnings;
};

BoxGrants parseBoxProfile(const QByteArray &out);

// ── kpkg list --json ────────────────────────────────────────────────────

// name -> version-release
QHash<QString, QString> parseKpkgList(const QByteArray &out);

// ── a .ktar ─────────────────────────────────────────────────────────────

struct Selection {
    QStringList groups;
    QStringList ids;
};

Selection parseSelection(const QByteArray &text);

struct IndexRow {
    QString id; // P:
    QString version; // V:
    QString kind; // K:
    QString name; // N:
    QString summary; // T:
    QString category; // G:
    QString file; // F:
    quint64 size = 0; // S:
};

QList<IndexRow> parsePackIndex(const QByteArray &text);

// ── kdos cve --json ─────────────────────────────────────────────────────

// The findings in `kdos cve --json`; -1 when the output is not its document.
int countCveFindings(const QByteArray &out);

// ── kdos update install --dry-run ───────────────────────────────────────

// What an install of one port will do, read from its dry run before the
// password is asked for: one `<pkg> prebuilt <file> <bytes>` or `<pkg> dev
// <file> <bytes>` line per package downloaded, one `<pkg> source
// <version>-<release>` or `<pkg> dev-source <version>-<release>` line per
// package built here, and `total <downloads> <bytes> <builds>`, which is
// what the counts are taken from. A group's dry run has a total per member,
// and they add up. `downloads` counts the `dev` lines too, which restore the
// development files of a package already installed, and `restores` counts
// them alone, so the prebuilt installs are the difference. `valid` is false
// when no total line came: the output is not a dry run's.
struct InstallPreview {
    bool valid = false;
    int downloads = 0;
    int restores = 0; // the `dev` lines, also in downloads
    quint64 bytes = 0;
    int builds = 0;
    QStringList built; // the packages built here, in the order printed
};
InstallPreview parseInstallPreview(const QByteArray &out);

// ── /etc/kdos/update.conf ───────────────────────────────────────────────

// The route `install =` names, as `kdos update install` reads it: the
// first `install` line that is not a comment, its first word. True for
// `source`; absent, `prebuilt` and anything else are false, the route
// Discover prefers when the file says nothing it can use.
bool installsFromSource(const QByteArray &updateConf);

// ── the binhost cache ───────────────────────────────────────────────────

// Whether every package the cached binhost index names is read from this
// computer: its ORIGIN (the place `kdos update fetch` took the release index
// from) and its INDEX, kdos-update.idx as relidx.c reads it. A `binhost/`
// line whose release is `-` is fetched beside the index, at ORIGIN; one
// naming a release is fetched under the `releases` URL. True only when there
// is at least one `binhost/` line and each of them resolves to a file://
// URL: the offline ISO, a stick with the release's application volumes or a
// directory `binhost =` names. A published release's index names GitHub releases, so it is false
// wherever it was copied to.
bool binhostIsLocal(const QByteArray &origin, const QByteArray &index);

// ── the update tray's rules ─────────────────────────────────────────────

// /var/lib/kdos/update.json offers an update when its `offer` is a version:
// `kdos update check` sets it only when a verified slot image (`lane`
// `image`) or the signed binhost (`lane` `binhost`, covering every package
// that is behind) can take this system there, which is what Discover's
// Updates page installs.
bool updateOffer(const QByteArray &updateJson, QString *version = nullptr);

struct SlotsState;

// The same offer with kdos-sysupdated's CheckNew rules (state_current_offer)
// applied against the boot state, for the tray when kdos-sysupdated does not
// answer: nothing while this boot is a trial (the update would go into the
// confirmed way back), nothing when the document is not this root's (its
// `installed` is not the running slot's version), and nothing when the armed
// slot already holds exactly the offered version.
bool updateOffer(const QByteArray &updateJson, const SlotsState &boot, QString *version = nullptr);

// update.json's `dropped`: the packages installed on purpose that the ports
// tree in place has no port for, which nothing updates and a slot image
// leaves out. Only names a package may have are kept; empty when there are
// none or the document is not the tool's.
QStringList droppedPackages(const QByteArray &updateJson);

// The findings of `kdos cve --json` the offered update closes: a finding
// whose port is one of update.json's `packages`, which the update takes to a
// `want` version at or past the finding's `fixed_in`. A finding the update
// leaves open is a known hole, not a security update. -1 when either
// document is not what its tool writes.
int securityFixes(const QByteArray &updateJson, const QByteArray &cveJson);

// What the tray reads from io.kdos.Slots1's State, or from `kdos-bootctl
// status --json` when kdos-sysupdated does not answer.
struct SlotsState {
    // State carries `offer`: what CheckNew answers, worked out from the
    // update document already on disk, so reading it fetches nothing.
    // bootctl's document has no such key and leaves this false.
    bool offerKnown = false;
    QString offer;
    // A slot armed by `kdos-bootctl try` that is not the one running.
    bool rebootRequired = false;
    // "", "acquire" or "install", and its items.
    QString job;
    quint64 jobDone = 0;
    quint64 jobTotal = 0;
    // The boot state: the slot running, the slot armed or on trial ("" for
    // none), and the version each holds ("" when not recorded).
    QString running;
    QString trying;
    QString runningVersion;
    QString otherVersion;
    // State's `phase` and the version it is about ("armed" and the armed
    // slot's version); bootctl's document has neither.
    QString phase;
    QString phaseVersion;
};

// State's own keys win (`rebootRequired`, `jobDone`, `jobTotal`); a document
// without them is bootctl's, read by `trying` against `running`, and its
// `slots` give the two versions. State names no running version: that is
// io.kdos.Slots1's ListSlots, read by readSlotList.
SlotsState readSlotsState(const QVariantMap &state);

// ListSlots' two dictionaries into `state`: the version of the slot whose
// `running` is true, and the other one's. A reply without a running slot
// leaves both as they were.
void readSlotList(const QList<QVariantMap> &slotList, SlotsState *state);

// The version the armed slot holds: State's `version` while its `phase` is
// "armed", else the slot that is not running; "" while nothing is armed or
// the version is not recorded.
QString armedVersion(const SlotsState &state);

// A restart that installs an update: a slot is armed, and the version it
// holds is newer than the running one by compareVersions. Arming a slot of
// the same or an older version is a switch between versions, which System
// Versions and kdos-notice's trial notice speak for; Discover's "Restart is
// required … for the updates to take effect" is for this alone. False when
// either version is unknown.
bool stagedUpdate(const SlotsState &state);

// A slot is armed and not booted: readSlotsState(state).rebootRequired.
bool slotArmed(const QVariantMap &state);

// ── small rules ─────────────────────────────────────────────────────────

// An id a KDOS tool accepts as an argument: a catalogue id, a group, a pack
// id, a box name. 1 to 63 bytes of [A-Za-z0-9._-], not starting with `.` or
// `-`, so a name read from a file can never be taken for an option.
bool isSafeId(const QString &id);

// A Debian package name: [a-z0-9][a-z0-9.+-]*, at most 63 bytes.
bool isDebianPackage(const QString &name);

// The box a pack is composed into: `box.<name>`, what kdos-box freeze writes,
// goes back to <name>; every other pack's box is named after the pack.
QString boxNameForPack(const QString &packId);

// The box the store lane builds for a Debian package outside the catalogue:
// `deb.<package>`, with each `+` spelled `_`.
QString boxNameForDebian(const QString &package);

// kpkg's version comparison (libkpkg's kp_vercmp): `1.10` is newer than `1.9`.
int compareVersions(const QString &a, const QString &b);

// What kb_human_size printed, back to bytes: "12M" -> 12582912, "-" -> 0.
quint64 parseHumanSize(const QString &text);

// `A;B;` shows as A, as every catalogue surface shows it.
QString firstCategory(const QString &categories);

}
