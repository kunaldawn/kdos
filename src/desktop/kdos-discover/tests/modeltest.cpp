/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — the readers, the plans and the meter, on fixtures
 *
 * Every fixture is a tool's output in the shape that tool prints it; a
 * change to a tool's format that breaks a reader fails here before it fails
 * on a machine.
 * ---------------------------------
 */

#include "KdosMeter.h"
#include "KdosParse.h"
#include "KdosPlan.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Kdos;

static QByteArray fixture(const char *name)
{
    QFile f(QFINDTESTDATA(QString::fromLatin1("fixtures/") + QString::fromLatin1(name)));
    if (!f.open(QIODevice::ReadOnly))
        qFatal("missing fixture %s", name);
    return f.readAll();
}

class ModelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void catalogueFile();
    void catalogueChains();
    void catalogueListing();
    void groupListing();
    void nativeGroups();
    void methods();
    void chainListing();
    void updateListing();
    void packd();
    void meta();
    void boxesJson();
    void boxesTable();
    void boxProfile();
    void kpkg();
    void selectionAndIndex();
    void cve();
    void trayRules();
    void smallRules();
    void installPreview();
    void installRoute();
    void binhostLocality();
    void plansInstall();
    void plansRemove();
    void plansRefuseUnsafeNames();
    void meter();
};

void ModelTest::catalogueFile()
{
    const Catalogue cat = parseCatalogue(fixture("catalogue"));
    QCOMPARE(cat.offered,
             (QStringList{u"app.kcalc"_s, u"app.maxima"_s, u"app.early"_s, u"app.loop"_s, u"app.scribus"_s, u"app.ocr"_s, u"app.tool"_s, u"data.tess"_s}));
    // `cmd` rows, read wherever they stand, each command once.
    QCOMPARE(cat.rows.value(u"app.kcalc"_s).commands, QStringList{u"kcalc"_s});
    QCOMPARE(cat.rows.value(u"app.tool"_s).commands, (QStringList{u"toolx"_s, u"tooly"_s}));
    QVERIFY(cat.rows.value(u"app.scribus"_s).commands.isEmpty());
    QVERIFY(cat.rows.contains(u"rt-kde"_s));
    QCOMPARE(cat.rows.value(u"base"_s).parent, QString());
    QCOMPARE(cat.rows.value(u"alpine"_s).packages, QStringList());
    QCOMPARE(cat.rows.value(u"app.maxima"_s).packages, (QStringList{u"maxima"_s, u"wxmaxima"_s}));

    const CatalogueRow kcalc = cat.rows.value(u"app.kcalc"_s);
    QCOMPARE(kcalc.name, u"KCalc"_s);
    QCOMPARE(kcalc.category, u"Utility"_s);
    QCOMPARE(kcalc.bytes, quint64(4200000));
    QCOMPARE(kcalc.tagline, u"Scientific calculator # a hash in a tagline"_s);
    QCOMPARE(cat.rows.value(u"app.scribus"_s).tagline, u"Page layout|with a pipe"_s);
    // A meta line above its row describes nothing.
    QCOMPARE(cat.rows.value(u"app.early"_s).name, QString());

    // `deb` and `about` rows apply wherever they stand: the shipped file puts
    // `deb` above its pack row, and an `about` may come before or after it.
    const CatalogueRow maxima = cat.rows.value(u"app.maxima"_s);
    QVERIFY(maxima.vendorDeb);
    QVERIFY(!maxima.vendorRepo);
    // A `repo` row is its publisher's own package too, from an apt
    // repository.
    QVERIFY(cat.rows.value(u"app.tool"_s).vendorDeb);
    QVERIFY(cat.rows.value(u"app.tool"_s).vendorRepo);
    QCOMPARE(maxima.license, u"MIT"_s);
    QCOMPARE(maxima.author, u"Maxima Team"_s);
    QCOMPARE(maxima.homepage, u"https://maxima.example/"_s);
    QCOMPARE(maxima.description, u"A computer algebra system|with a pipe"_s);
    const CatalogueRow early = cat.rows.value(u"app.early"_s);
    QVERIFY(!early.vendorDeb);
    QCOMPARE(early.license, u"GPL-2.0-or-later"_s);
    QCOMPARE(early.author, u"Early Ltd"_s);
    QCOMPARE(early.description, u"kept: an about row may stand above its row"_s);
    QVERIFY(!kcalc.vendorDeb);
    QCOMPARE(kcalc.license, u"GPL-2.0-or-later"_s);
    const CatalogueRow scribus = cat.rows.value(u"app.scribus"_s);
    QVERIFY(scribus.license.isEmpty() && scribus.description.isEmpty());

    QCOMPARE(cat.groups.size(), 2);
    const CatalogueGroup *office = cat.group(u"office"_s);
    QVERIFY(office);
    QCOMPARE(office->description, u"Documents, spreadsheets and reading"_s);
    QCOMPARE(office->members, (QStringList{u"app.scribus"_s, u"app.kcalc"_s, u"data.tess"_s}));
    QVERIFY(cat.group(u"games"_s)->members.isEmpty());
    QVERIFY(!cat.group(u"nope"_s));

    // kdos-appbox's rule: a first row that names members lists them, and the
    // first row that names none is the description, wherever it stands.
    const Catalogue late = parseCatalogue("base base -\napp app.a base a\ngroup g app.a\ngroup g Described late\ngroup g Not this one\n");
    QCOMPARE(late.group(u"g"_s)->members, QStringList{u"app.a"_s});
    QCOMPARE(late.group(u"g"_s)->description, u"Described late"_s);

    // A `bin` row is its publisher's archive; a .deb is a `deb` row's.
    const Catalogue bins = parseCatalogue(
        "base base -\napp app.d base -\napp app.t base -\n"
        "deb app.d url https://x.example/d.deb\n"
        "bin app.t tar github x/t t-{version}.tar.gz\n"
        "bin app.none tar https://x.example/n.tar.gz\n");
    QVERIFY(bins.rows.value(u"app.d"_s).vendorDeb);
    QVERIFY(!bins.rows.value(u"app.d"_s).vendorDownload);
    QVERIFY(bins.rows.value(u"app.t"_s).vendorDownload);
    QVERIFY(!bins.rows.value(u"app.t"_s).vendorDeb);
    QVERIFY(!bins.rows.contains(u"app.none"_s));
}

void ModelTest::catalogueChains()
{
    const Catalogue cat = parseCatalogue(fixture("catalogue"));
    QCOMPARE(cat.chainLength(u"app.kcalc"_s), 4); // base, rt-qt, rt-kde, app
    QCOMPARE(cat.chainLength(u"app.scribus"_s), 3);
    QCOMPARE(cat.chainLength(u"data.tess"_s), 2);
    QCOMPARE(cat.chainLength(u"app.maxima"_s), 0); // rt-sci is missing
    QCOMPARE(cat.chainLength(u"app.loop"_s), 0); // its own parent
    QCOMPARE(cat.chainLength(u"absent"_s), 0);
}

void ModelTest::catalogueListing()
{
    const QList<CatalogueListing> l = parseCatalogueListing(fixture("catalogue.tsv"));
    QCOMPARE(l.size(), 5);
    QCOMPARE(l[0].id, u"app.kcalc"_s);
    QVERIFY(l[0].installed);
    QCOMPARE(l[0].parent, u"rt-kde"_s);
    QCOMPARE(l[1].tagline, u"Page layout\twith a tab"_s);
    QVERIFY(!l[1].installed);
    QCOMPARE(l[2].bytes, quint64(30000000));
    // The method is the last field: `proprietary` marks the row, `box` and
    // a row of seven fields do not, and a tagline with a tab keeps it.
    QVERIFY(l[1].proprietary);
    QVERIFY(!l[0].proprietary);
    QVERIFY(!l[2].proprietary);
    QVERIFY(!l[3].proprietary);
    QCOMPARE(l[3].tagline, u"Text recognition"_s);
}

void ModelTest::nativeGroups()
{
    const QList<NativeGroup> g = parseNativeGroups(
        "# a comment\n"
        "group kde-games KDE games\n"
        "kde-gear-games\n"
        "\n"
        "group graphics Graphics, photos and 3D   # a trailing comment\n"
        "gimp krita\n"
        "inkscape gimp\n"
        "group bare\n"
        "group -bad Not an id\n"
        "stray\n");
    QCOMPARE(g.size(), 3);
    QCOMPARE(g[0].id, u"kde-games"_s);
    QCOMPARE(g[0].title, u"KDE games"_s);
    QCOMPARE(g[0].members, QStringList{u"kde-gear-games"_s});
    QCOMPARE(g[1].title, u"Graphics, photos and 3D"_s);
    QCOMPARE(g[1].members, (QStringList{u"gimp"_s, u"krita"_s, u"inkscape"_s}));
    // A group with no title is called by its id; one whose id is no id
    // takes its members with it.
    QCOMPARE(g[2].title, u"bare"_s);
    QVERIFY(g[2].members.isEmpty());

    // A meta port is a recipe with no `source =` and no build.sh command: it
    // installs its depends.
    QCOMPARE(metaPortMembers("name = kde-gear-games\nversion = 1\ndepends = kpat  kmines\n"), (QStringList{u"kpat"_s, u"kmines"_s}));
    QVERIFY(metaPortMembers("name = gimp\nsource = gimp.tar.xz\ndepends = gtk3\n").isEmpty());
    QVERIFY(metaPortMembers("# depends = x\nname = y\n").isEmpty());
    QVERIFY(metaPortMembers(QByteArray()).isEmpty());
    // A recipe with no source whose build.sh runs a command installs files
    // of its own (noto-cjk-prefer-zh) and is no meta port; a build.sh that
    // is the banner alone keeps one.
    const QByteArray prefer = "name = noto-cjk-prefer-zh\ndepends = noto-cjk\n";
    QVERIFY(metaPortMembers(prefer, "#!/bin/bash\n# banner\n\ninstall -dm755 $PKG/etc/fonts/conf.d\n").isEmpty());
    QCOMPARE(metaPortMembers(prefer, "#!/bin/bash\n# banner\n\n"), (QStringList{u"noto-cjk"_s}));
}

// Every lane has its label, the plan's five words, and its explanation.
void ModelTest::methods()
{
    const QList<std::pair<Lane, Method>> lanes{
        {Lane::Port, Method::Prebuilt},
        {Lane::PortSource, Method::Source},
        {Lane::Catalogue, Method::Box},
        {Lane::Set, Method::Box},
        {Lane::Debian, Method::Box},
        {Lane::Box, Method::Box},
        {Lane::AppImage, Method::Box},
        {Lane::Pack, Method::Pack},
        {Lane::Archive, Method::Pack},
        {Lane::PackFile, Method::Pack},
    };
    for (const auto &[lane, method] : lanes) {
        Entry e;
        e.lane = lane;
        QCOMPARE(methodOf(e), method);
        QVERIFY(!methodExplanation(method).isEmpty());
    }
    Entry e;
    e.lane = Lane::Catalogue;
    e.proprietary = true;
    QCOMPARE(methodOf(e), Method::BoxProprietary);
    e.lane = Lane::Set;
    QCOMPARE(methodOf(e), Method::BoxProprietary);
    // A catalogue row whose pack is here installs from the pack, whatever
    // its licence.
    e.lane = Lane::Catalogue;
    e.packOrigin = u"medium"_s;
    QCOMPARE(methodOf(e), Method::Pack);
    e.packOrigin = u"store"_s;
    QCOMPARE(methodOf(e), Method::Pack);

    QCOMPARE(methodLabel(Method::Prebuilt), u"Prebuilt"_s);
    QCOMPARE(methodLabel(Method::Source), u"Built from source"_s);
    QCOMPARE(methodLabel(Method::Box), u"Box app"_s);
    QCOMPARE(methodLabel(Method::BoxProprietary), u"Box app · Proprietary"_s);
    QCOMPARE(methodLabel(Method::Pack), u"Pack"_s);

    QCOMPARE(methodMarkers(Method::BoxProprietary), (QStringList{u"kdos-method:box"_s, u"kdos-method:proprietary"_s}));
    QCOMPARE(methodMarkers(Method::Source), QStringList{u"kdos-method:source"_s});
    QVERIFY(isMethodMarker(u"kdos-method:pack"_s));
    QVERIFY(!isMethodMarker(u"kdos-set:office"_s));
}

void ModelTest::groupListing()
{
    const QList<CatalogueGroup> g = parseGroupListing(fixture("groups.tsv"));
    QCOMPARE(g.size(), 2);
    QCOMPARE(g[0].members, (QStringList{u"app.scribus"_s, u"app.kcalc"_s, u"data.tess"_s}));
    QVERIFY(g[1].members.isEmpty());
}

void ModelTest::chainListing()
{
    const QHash<QString, ChainRow> c = parseChainListing(
        "base\t200000000\t-\tbuilt\n"
        "rt-qt\t60000000\tbase\tabsent\n"
        "rt-kde\t150000000\trt-qt\tabsent\n"
        "bad id\t1\t-\tabsent\n"
        "short\t1\n");
    QCOMPARE(c.size(), 3);
    QVERIFY(c.value(u"base"_s).built);
    QCOMPARE(c.value(u"rt-kde"_s).parent, u"rt-qt"_s);
    // An application on rt-kde with the base built pays for both runtimes.
    QCOMPARE(unbuiltChainBytes(c, u"rt-kde"_s), quint64(210000000));
    QCOMPARE(unbuiltChainBytes(c, u"base"_s), quint64(0));
    QCOMPARE(unbuiltChainBytes(c, u"rt-unknown"_s), quint64(0));
    QCOMPARE(unbuiltChainBytes(c, QString()), quint64(0));
}

void ModelTest::updateListing()
{
    const QString d = u"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"_s;
    const QHash<QString, CatalogueUpdate> u = parseUpdateListing(
        "app.kcalc\t-\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "app.scribus\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\tfedcba9876543210fedcba9876543210fedcba9876543210fedcba9876543210\n"
        "deb:gimp\t-\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "appimage:org.example.tidy\t-\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "appimage:../x\t-\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "app.short\t0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "app.bad\t-\tnot-a-digest\n");
    QCOMPARE(u.size(), 3);
    QVERIFY(u.contains(u"appimage:org.example.tidy"_s));
    // An image with no digest has none to show.
    QVERIFY(u.value(u"app.kcalc"_s).built.isEmpty());
    QCOMPARE(u.value(u"app.kcalc"_s).wanted, d);
    QCOMPARE(u.value(u"app.scribus"_s).built, d);
    QCOMPARE(u.value(u"app.scribus"_s).wanted, u"fedcba9876543210fedcba9876543210fedcba9876543210fedcba9876543210"_s);
}

void ModelTest::packd()
{
    const QByteArray list = fixture("packd-list");
    QVERIFY(replyOk(list));
    const QList<PackRow> rows = parsePackList(list);
    QCOMPARE(rows.size(), 4);
    QCOMPARE(rows[1].origin, u"medium"_s);
    QCOMPARE(rows[1].version, u"1740000000-1"_s);
    QCOMPARE(rows[2].kind, u"runtime"_s);
    QCOMPARE(rows[2].state, u"mounted"_s);
    QCOMPARE(rows[0].size, quint64(91234567));

    QString why;
    QVERIFY(!replyOk("err not permitted\n", &why));
    QCOMPARE(why, u"not permitted"_s);
    QVERIFY(!replyOk("app.x\t1\tapp\tinstalled\t1\tstore\n", &why)); // cut short
    QVERIFY(parsePackList("app.x\t1\tapp\tinstalled\t1\tstore\n").isEmpty());
    QVERIFY(replyOk("ok app.x 1-1\n"));
    QVERIFY(!replyOk("", &why));
    QCOMPARE(why, u"no answer"_s);
}

void ModelTest::meta()
{
    const Meta m = parseMeta(fixture("packd-info"));
    QCOMPARE(metaValue(m, u"id"_s), u"box.work"_s);
    QCOMPARE(metaValue(m, u"name"_s), u"My work box"_s);
    QCOMPARE(m.value(u"description"_s), (QStringList{u"First line."_s, u"Second line."_s}));
    QCOMPARE(m.value(u"mime"_s), (QStringList{u"text/plain"_s, u"text/x-c"_s}));
    QCOMPARE(metaValue(m, u"origin"_s), u"store"_s);
    QCOMPARE(firstCategory(metaValue(m, u"category"_s)), u"Development"_s);
    QCOMPARE(metaValue(m, u"absent"_s), QString());
}

void ModelTest::boxesJson()
{
    const QList<BoxRow> b = parseBoxList(fixture("box-list.json"));
    QCOMPARE(b.size(), 3);
    QCOMPARE(b[0].name, u"app.kcalc"_s);
    QCOMPARE(b[0].state, u"running"_s);
    QCOMPARE(b[1].base, u"pack:box.work"_s);
    QCOMPARE(b[1].disk, quint64(1048576));
    QCOMPARE(b[1].accent, u"amber"_s);
    QCOMPARE(b[2].state, u"not created"_s);
    QCOMPARE(b[2].base, u"-"_s); // the document's "" for no recorded base
    QCOMPARE(b[2].disk, quint64(0));
}

void ModelTest::boxesTable()
{
    const QList<BoxRow> b = parseBoxList(fixture("box-list.txt"));
    QCOMPARE(b.size(), 3);
    QCOMPARE(b[0].state, u"running"_s);
    QCOMPARE(b[1].disk, quint64(1048576));
    QCOMPARE(b[2].name, u"deb.gimp"_s);
    QCOMPARE(b[2].state, u"not created"_s);
    QCOMPARE(b[2].persistence, u"persistent"_s);
    QCOMPARE(b[2].disk, quint64(0));
    QCOMPARE(b[2].accent, u"session"_s);
}

void ModelTest::boxProfile()
{
    const BoxGrants g = parseBoxProfile(fixture("box-profile.txt"));
    QCOMPARE(g.values.value(u"network"_s), u"private"_s);
    QCOMPARE(g.values.value(u"home"_s), u"shared"_s);
    QCOMPARE(g.values.value(u"wayland"_s), u"yes"_s);
    QCOMPARE(g.values.value(u"x11"_s), u"yes"_s);
    QCOMPARE(g.values.value(u"memory"_s), u"unlimited"_s);
    QCOMPARE(g.values.value(u"grant"_s), u"screencast, mystery"_s);
    // A grant's explanation line is not a key of its own.
    QVERIFY(!g.values.contains(u"screencast"_s));
    QCOMPARE(g.warnings.size(), 1);
    QVERIFY(g.warnings.first().startsWith(u"grant 'mystery'"_s));

    const BoxGrants none = parseBoxProfile("grant       = none        KWin denies its windows the desktop-wide globals\n");
    QCOMPARE(none.values.value(u"grant"_s), u"none"_s);
}

void ModelTest::kpkg()
{
    const QHash<QString, QString> p = parseKpkgList(fixture("kpkg-list.json"));
    QCOMPARE(p.size(), 2);
    QCOMPARE(p.value(u"konsole"_s), u"26.08.2-2"_s);
    QVERIFY(parseKpkgList("not json").isEmpty());
}

void ModelTest::selectionAndIndex()
{
    const Selection s = parseSelection(fixture("SELECTION"));
    QCOMPARE(s.groups, QStringList{u"office"_s});
    // Each id once, and a line that would read as an option is no id.
    QCOMPARE(s.ids, (QStringList{u"app.scribus"_s, u"app.kcalc"_s}));

    const QList<IndexRow> idx = parsePackIndex(fixture("PACKAGES"));
    QCOMPARE(idx.size(), 2);
    QCOMPARE(idx[0].name, u"Scribus"_s);
    QCOMPARE(idx[0].size, quint64(91234567));
    QCOMPARE(idx[1].id, u"app.kcalc"_s);
    QCOMPARE(idx[1].file, u"app.kcalc.kpack"_s);
}

void ModelTest::cve()
{
    QCOMPARE(countCveFindings(fixture("cve.json")), 2);
    QCOMPARE(countCveFindings("{\"findings\": []}"), 0);
    QCOMPARE(countCveFindings("kdos: no security database"), -1);
}

void ModelTest::trayRules()
{
    QString v;
    QVERIFY(updateOffer(fixture("update-offer.json"), &v));
    QCOMPARE(v, u"0.2.14"_s);
    QVERIFY(!updateOffer(fixture("update-none.json")));
    QVERIFY(!updateOffer(""));

    // `dropped`: the names a package may have, each once, in order.
    QCOMPARE(droppedPackages(R"({"dropped":["gone-app","x; y","gone-app",".hidden","libsigc++3"]})"),
             (QStringList{u"gone-app"_s, u"libsigc++3"_s}));
    QVERIFY(droppedPackages(fixture("update-offer.json")).isEmpty());
    QVERIFY(droppedPackages("").isEmpty());

    const auto armed = QJsonDocument::fromJson(fixture("bootctl-armed.json")).object().toVariantMap();
    const auto trial = QJsonDocument::fromJson(fixture("bootctl-trial.json")).object().toVariantMap();
    QVERIFY(slotArmed(armed));
    QVERIFY(!slotArmed(trial)); // booted into the trial: nothing to restart for
    QVERIFY(!slotArmed({}));
    QVERIFY(!slotArmed(QVariantMap{{u"configured"_s, false}}));

    // bootctl's document carries no offer: the tray falls back to update.json.
    const SlotsState fromBootctl = readSlotsState(armed);
    QVERIFY(!fromBootctl.offerKnown);
    QVERIFY(fromBootctl.rebootRequired);

    // ...under kdos-sysupdated's CheckNew rules. The fixture's document was
    // made on 0.2.13 and offers 0.2.14.
    QVariantMap boot = armed;
    boot.insert(u"trying"_s, QVariant());
    boot.insert(u"slots"_s, QVariantMap{{u"a"_s, QVariantMap{{u"version"_s, u"0.2.13"_s}}}, {u"b"_s, QVariantMap{{u"version"_s, u"0.2.12"_s}}}});
    QVERIFY(updateOffer(fixture("update-offer.json"), readSlotsState(boot), &v));
    QCOMPARE(v, u"0.2.14"_s);
    QVariantMap otherRoot = boot;
    otherRoot.insert(u"slots"_s, QVariantMap{{u"a"_s, QVariantMap{{u"version"_s, u"0.2.14"_s}}}});
    QVERIFY(!updateOffer(fixture("update-offer.json"), readSlotsState(otherRoot))); // not this root's document
    QVERIFY(!updateOffer(fixture("update-offer.json"), readSlotsState(trial))); // a trial boot
    QVariantMap armedWithOffer = armed;
    armedWithOffer.insert(u"slots"_s, QVariantMap{{u"a"_s, QVariantMap{{u"version"_s, u"0.2.13"_s}}}, {u"b"_s, QVariantMap{{u"version"_s, u"0.2.14"_s}}}});
    QVERIFY(!updateOffer(fixture("update-offer.json"), readSlotsState(armedWithOffer))); // armed with it already
    QVERIFY(updateOffer(fixture("update-offer.json"), readSlotsState({}))); // no boot state: the document alone

    // io.kdos.Slots1's State: its own keys win over the bootctl-shaped ones.
    const auto stateArmed = QJsonDocument::fromJson(fixture("slots-state-armed.json")).object().toVariantMap();
    const SlotsState s = readSlotsState(stateArmed);
    QVERIFY(s.offerKnown);
    QVERIFY(s.offer.isEmpty()); // the armed slot already holds the offer
    QVERIFY(s.rebootRequired);
    QVERIFY(s.job.isEmpty());
    QVariantMap contradicts = stateArmed;
    contradicts.insert(u"rebootRequired"_s, false);
    QVERIFY(!readSlotsState(contradicts).rebootRequired);

    // Discover's restart is for a staged update alone: the armed slot holds a
    // version newer than the running one. State's `version` names the armed
    // slot's; the running one is ListSlots', and bootctl's `slots` carry both.
    QCOMPARE(armedVersion(s), u"0.2.14"_s);
    QVERIFY(!stagedUpdate(s)); // the running version is not known yet
    SlotsState listed = s;
    readSlotList({QVariantMap{{u"id"_s, u"a"_s}, {u"running"_s, true}, {u"version"_s, u"0.2.13"_s}},
                  QVariantMap{{u"id"_s, u"b"_s}, {u"running"_s, false}, {u"version"_s, u"0.2.14"_s}}},
                 &listed);
    QCOMPARE(listed.runningVersion, u"0.2.13"_s);
    QCOMPARE(listed.otherVersion, u"0.2.14"_s);
    QVERIFY(stagedUpdate(listed));
    SlotsState sameVersion = listed;
    sameVersion.phaseVersion = u"0.2.13"_s; // a switch to a slot of the running version
    QVERIFY(!stagedUpdate(sameVersion));
    SlotsState older = listed;
    older.phaseVersion = u"0.2.9"_s; // back to an older version
    QVERIFY(!stagedUpdate(older));
    SlotsState newerByVercmp = listed;
    newerByVercmp.runningVersion = u"0.2.9"_s;
    newerByVercmp.phaseVersion = u"0.2.10"_s; // 0.2.10 is newer than 0.2.9
    QVERIFY(stagedUpdate(newerByVercmp));
    SlotsState unlisted = listed;
    readSlotList({QVariantMap{{u"id"_s, u"a"_s}, {u"version"_s, u"9"_s}}}, &unlisted); // no running slot: kept
    QCOMPARE(unlisted.runningVersion, u"0.2.13"_s);
    QVERIFY(stagedUpdate(readSlotsState(armed))); // bootctl: b 0.2.15 armed over a 0.2.13
    QVERIFY(!stagedUpdate(readSlotsState(trial))); // booted into the trial
    QVariantMap switchOnly = armed;
    switchOnly.insert(u"slots"_s, QVariantMap{{u"a"_s, QVariantMap{{u"version"_s, u"0.2.13"_s}}}, {u"b"_s, QVariantMap{{u"version"_s, u"0.2.13"_s}}}});
    QVERIFY(!stagedUpdate(readSlotsState(switchOnly)));
    QVERIFY(!stagedUpdate(readSlotsState(contradicts))); // nothing armed

    const SlotsState acquiring = readSlotsState(QJsonDocument::fromJson(fixture("slots-state-acquiring.json")).object().toVariantMap());
    QCOMPARE(acquiring.offer, u"0.2.14"_s);
    QCOMPARE(acquiring.job, u"acquire"_s);
    QCOMPARE(acquiring.jobDone, quint64(12));
    QCOMPARE(acquiring.jobTotal, quint64(40));
    QVERIFY(!acquiring.rebootRequired);

    // curl 8.10.1 closes curl's finding (fixed in 8.10.0); expat goes to
    // 2.6.2 and its fix is 2.6.3, so that hole stays open and is no fix.
    QCOMPARE(securityFixes(fixture("update-offer.json"), fixture("cve.json")), 1);
    QCOMPARE(securityFixes(fixture("update-none.json"), fixture("cve.json")), 0);
    QCOMPARE(securityFixes(fixture("update-offer.json"), "{\"findings\": []}"), 0);
    QCOMPARE(securityFixes(fixture("update-offer.json"), "kdos: no security database"), -1);
    QCOMPARE(securityFixes("", fixture("cve.json")), -1);
    const QByteArray noFixVersion = R"({"findings": [{"port": "zlib", "version": "1.3", "fixed_in": "", "cves": "CVE-2026-0003"}]})";
    QCOMPARE(securityFixes(fixture("update-offer.json"), noFixVersion), 1);
}

void ModelTest::installPreview()
{
    // Prebuilt: every package downloaded, nothing built.
    InstallPreview p = parseInstallPreview(fixture("install-prebuilt.txt"));
    QVERIFY(p.valid);
    QCOMPARE(p.downloads, 3);
    QCOMPARE(p.bytes, quint64(52428800));
    QCOMPARE(p.builds, 0);
    QVERIFY(p.built.isEmpty());
    QString said = installPreviewText(p);
    QVERIFY(said.startsWith(u"Installs 3 packages; downloads 50"_s));
    QVERIFY(!said.contains(u"hours"_s));

    // Every package already in the binhost cache: the total counts it and
    // no bytes, and the text says so instead of "0 bytes".
    p = parseInstallPreview("librewolf prebuilt librewolf-158.0.1-1.tar.xz 92274688\ntotal 1 0 0\n");
    QVERIFY(p.valid);
    QCOMPARE(p.downloads, 1);
    QCOMPARE(p.bytes, quint64(0));
    QCOMPARE(installPreviewText(p), u"Installs 1 package, already downloaded."_s);

    // Some cached, some not: the size is only what is still to download.
    p = parseInstallPreview("a prebuilt a-1-1.tar.xz 2048\nb prebuilt b-1-1.tar.xz 1048576\ntotal 2 1048576 0\n");
    said = installPreviewText(p);
    QVERIFY(said.startsWith(u"Installs 2 packages; downloads 1"_s));
    QVERIFY(said.contains(u"&nbsp;"_s));
    QVERIFY(!said.contains(u"already"_s));

    // Built here: the builds and the restores counted, the builds named,
    // and the warning.
    p = parseInstallPreview(fixture("install-source.txt"));
    QVERIFY(p.valid);
    QCOMPARE(p.downloads, 2);
    QCOMPARE(p.bytes, quint64(1048576));
    QCOMPARE(p.builds, 2);
    QCOMPARE(p.restores, 1);
    QCOMPARE(p.built, (QStringList{u"libfoo"_s, u"bat"_s}));
    said = installPreviewText(p);
    QVERIFY(said.startsWith(u"Installs 1 prebuilt and builds 2 from source and restores the development files of 1 installed package, downloading 1"_s));
    QVERIFY(said.contains(u"building can take hours"_s));
    QVERIFY(said.contains(u"Built here: libfoo, bat"_s));

    // A build whose dependencies are installed but stripped: the `dev`
    // lines restore their development files and are said apart from the
    // prebuilt installs, with the size still the whole download, and a
    // `dev-source` line is a build.
    QByteArray restoring = "ktimer source 24.12.0-1\nqt6-tools prebuilt qt6-tools-6.8.1-1.tar.xz 1048576\n";
    for (int i = 0; i < 229; i++)
        restoring += "lib" + QByteArray::number(i) + " dev lib" + QByteArray::number(i) + "-1-1.tar.xz 1024\n";
    restoring += "total 230 1282048 1\n";
    p = parseInstallPreview(restoring);
    QVERIFY(p.valid);
    QCOMPARE(p.downloads, 230);
    QCOMPARE(p.restores, 229);
    QCOMPARE(p.builds, 1);
    QCOMPARE(p.built, QStringList{u"ktimer"_s});
    said = installPreviewText(p);
    QVERIFY(said.startsWith(u"Installs 1 prebuilt and builds 1 from source and restores the development files of 229 installed packages, downloading 1"_s));
    QVERIFY(!said.contains(u"230"_s));
    QVERIFY(said.contains(u"building can take hours"_s));
    QVERIFY(said.contains(u"Built here: ktimer"_s));
    restoring.replace("total 230 1282048 1\n", "a prebuilt a-1-1.tar.xz 1\nb prebuilt b-1-1.tar.xz 1\nc dev-source 2.0-1\ntotal 232 1282050 2\n");
    p = parseInstallPreview(restoring);
    QCOMPARE(p.restores, 229);
    QCOMPARE(p.builds, 2);
    QCOMPARE(p.built, (QStringList{u"ktimer"_s, u"c"_s}));
    QVERIFY(installPreviewText(p).startsWith(u"Installs 3 prebuilt and builds 2 from source and restores the development files of 229 installed packages, downloading"_s));
    // Restores alone, built and not, and from the cache.
    p = parseInstallPreview("d source 1.0-1\nz dev z-1-1.tar.xz 4096\ntotal 1 0 1\n");
    QCOMPARE(installPreviewText(p), u"Builds 1 package from source and restores the development files of 1 installed package, already downloaded; building can take hours.<br/>Built here: d"_s);
    p = parseInstallPreview("y dev y-1-1.tar.xz 4096\nz dev z-1-1.tar.xz 4096\ntotal 2 8192 0\n");
    QVERIFY(installPreviewText(p).startsWith(u"Restores the development files of 2 installed packages; downloads 8"_s));
    p = parseInstallPreview("x prebuilt x-1-1.tar.xz 4096\nz dev z-1-1.tar.xz 4096\ntotal 2 0 0\n");
    QCOMPARE(installPreviewText(p), u"Installs 1 package and restores the development files of 1 installed package, already downloaded."_s);

    // One per member of a group adds up; a name is escaped.
    p = parseInstallPreview("==> g: a (1 of 2)\na<b source 1.0-1\ntotal 0 0 1\n==> g: c (2 of 2)\ntotal 1 10 0\n");
    QVERIFY(p.valid);
    QCOMPARE(p.downloads, 1);
    QCOMPARE(p.builds, 1);
    QVERIFY(installPreviewText(p).contains(u"a&lt;b"_s));
    QVERIFY(!installPreviewText(p).contains(u"a<b"_s));
    QVERIFY(installPreviewText(p).startsWith(u"Installs 1 prebuilt and builds 1 from source, downloading 10"_s));

    // Built here beside a package already in the cache.
    p = parseInstallPreview("c prebuilt c-1-1.tar.xz 4096\nd source 1.0-1\ntotal 1 0 1\n");
    QVERIFY(installPreviewText(p).startsWith(u"Installs 1 prebuilt and builds 1 from source, already downloaded; building can take hours."_s));

    // Nothing to do, and no dry run at all.
    p = parseInstallPreview("total 0 0 0\nkate is already installed\n");
    QVERIFY(p.valid);
    QVERIFY(installPreviewText(p).contains(u"installed already"_s));
    QVERIFY(!parseInstallPreview("kdos update: no port or group named x in the tree\n").valid);
    QVERIFY(!parseInstallPreview("total x 0 0\n").valid);
}

void ModelTest::installRoute()
{
    QVERIFY(!installsFromSource(""));
    QVERIFY(!installsFromSource("install = prebuilt\n"));
    QVERIFY(installsFromSource("# install = prebuilt\nbuild-deps = source\ninstall = source\n"));
    QVERIFY(installsFromSource("  install=source   # here\n"));
    QVERIFY(!installsFromSource("installer = source\n"));
    QVERIFY(!installsFromSource("install = maybe\n"));
    // The first line that names a value decides, as for kdos update.
    QVERIFY(!installsFromSource("install = prebuilt\ninstall = source\n"));
    QVERIFY(installsFromSource("install =\ninstall = source\n"));
}

void ModelTest::binhostLocality()
{
    const QByteArray beside = "# kdos-update-index 1\nversion v0.3\n"
                              "aa 10 - PACKAGES binhost/PACKAGES\n"
                              "bb 20 - kate-26.12.0-1.tar.xz binhost/kate-26.12.0-1.tar.xz\n"
                              "cc 30 image-v0.3 kdos-image.manifest image/kdos-image.manifest\n";
    // The medium's own index: every binhost file beside it, on the medium.
    QVERIFY(binhostIsLocal("file:///mnt/iso/sources/binhost\n", beside));
    QVERIFY(!binhostIsLocal("https://github.com/kunaldawn/kdos/releases/download/v0.3", beside));
    // A set of application volumes on a stick: the build's own index.
    QVERIFY(binhostIsLocal("file:///run/media/kdos/MY STICK/kdos-apps/kdos-apps-v0.4\n", beside));
    // A published index names releases; copied to a stick it still sends
    // every package to them.
    const QByteArray published = "# kdos-update-index 1\nversion v0.3\n"
                                 "releases https://github.com/kunaldawn/kdos/releases/download\n"
                                 "aa 10 binhost-v0.3-01 PACKAGES binhost/PACKAGES\n";
    QVERIFY(!binhostIsLocal("file:///media/stick", published));
    QByteArray mirrored = published;
    mirrored.replace("https://github.com/kunaldawn/kdos/releases/download", "file:///srv/kdos");
    QVERIFY(binhostIsLocal("https://example.org", mirrored));
    // One remote package is enough to need the network; an index with no
    // binhost at all, or none in place, offers nothing local.
    QByteArray mixed = beside;
    mixed.replace("bb 20 -", "bb 20 binhost-v0.3-01");
    QVERIFY(!binhostIsLocal("file:///mnt/iso/sources/binhost", mixed));
    QVERIFY(!binhostIsLocal("file:///mnt/iso/sources/binhost", "version v0.3\ncc 30 - m image/kdos-image.manifest\n"));
    QVERIFY(!binhostIsLocal("", ""));
}

void ModelTest::smallRules()
{
    QVERIFY(isSafeId(u"app.hugin"_s));
    QVERIFY(isSafeId(u"rt-kde"_s));
    QVERIFY(isSafeId(u"_x"_s));
    QVERIFY(!isSafeId(u"-rf"_s));
    QVERIFY(!isSafeId(u".hidden"_s));
    QVERIFY(!isSafeId(u"a/b"_s));
    QVERIFY(!isSafeId(u"a b"_s));
    QVERIFY(!isSafeId(QString(64, u'a')));
    QVERIFY(isSafeId(QString(63, u'a')));

    QVERIFY(isDebianPackage(u"g++"_s));
    QVERIFY(isDebianPackage(u"libreoffice-writer"_s));
    QVERIFY(!isDebianPackage(u"Upper"_s));
    QVERIFY(!isDebianPackage(u"-x"_s));

    QCOMPARE(boxNameForPack(u"box.work"_s), u"work"_s);
    QCOMPARE(boxNameForPack(u"app.gimp"_s), u"app.gimp"_s);
    QCOMPARE(boxNameForPack(u"box."_s), u"box."_s);
    QCOMPARE(boxNameForDebian(u"g++"_s), u"deb.g__"_s);
    QVERIFY(isSafeId(boxNameForDebian(u"g++"_s)));

    QVERIFY(compareVersions(u"1.10"_s, u"1.9"_s) > 0);
    QVERIFY(compareVersions(u"1740000000-1"_s, u"1730000000-1"_s) > 0);
    QCOMPARE(compareVersions(u"2.0"_s, u"2.0"_s), 0);

    QCOMPARE(parseHumanSize(u"12M"_s), quint64(12582912));
    QCOMPARE(parseHumanSize(u"1.5K"_s), quint64(1536));
    QCOMPARE(parseHumanSize(u"512B"_s), quint64(512));
    QCOMPARE(parseHumanSize(u"-"_s), quint64(0));

    QCOMPARE(firstCategory(u"AudioVideo;Audio;"_s), u"AudioVideo"_s);
    QCOMPARE(firstCategory(QString()), u"Other"_s);
    QCOMPARE(originOf(Lane::Pack, u"medium"_s), u"medium"_s);
    QCOMPARE(originOf(Lane::Debian), u"kdos-store"_s);
    // A catalogue row is named by where its pack is, and with none by the
    // store lane that builds it.
    QCOMPARE(originOf(Lane::Catalogue, u"store"_s), u"kdos-packs"_s);
    QCOMPARE(originOf(Lane::Catalogue, u"medium"_s), u"medium"_s);
    QCOMPARE(originOf(Lane::Catalogue), u"kdos-store"_s);
    // A set is built by the store lane, member by member, whatever packs
    // its members have.
    QCOMPARE(originOf(Lane::Set), u"kdos-store"_s);
}

static PlanContext context(const Catalogue *cat)
{
    PlanContext ctx;
    ctx.catalogue = cat;
    ctx.mediumPacks = u"/mnt/iso/packs"_s;
    ctx.packs.insert(u"app.scribus"_s, PackRow{u"app.scribus"_s, u"1"_s, u"app"_s, u"installed"_s, u"store"_s, 1});
    ctx.packs.insert(u"data.tess"_s, PackRow{u"data.tess"_s, u"1"_s, u"data"_s, u"available"_s, u"medium"_s, 1});
    ctx.boxes.insert(u"app.kcalc"_s, BoxRow{u"app.kcalc"_s, u"image:kdos/app.kcalc"_s, u"running"_s, u"persistent"_s, u"session"_s, 0});
    ctx.boxes.insert(u"app.scribus"_s, BoxRow{u"app.scribus"_s, u"pack:app.scribus"_s, u"exited"_s, u"persistent"_s, u"session"_s, 0});
    ctx.boxes.insert(u"work"_s, BoxRow{u"work"_s, u"pack:box.work"_s, u"exited"_s, u"persistent"_s, u"amber"_s, 0});
    return ctx;
}

static QStringList argvOf(const Step &s)
{
    if (s.kind == Step::Kind::Packd)
        return {u"packd"_s, s.request};
    return QStringList{s.program} + s.arguments;
}

void ModelTest::plansInstall()
{
    const Catalogue cat = parseCatalogue(fixture("catalogue"));
    const PlanContext ctx = context(&cat);

    Entry e;
    e.lane = Lane::Catalogue;
    e.id = u"app.scribus"_s;
    Plan p = installPlan(e, ctx);
    QVERIFY(p.isValid());
    QCOMPARE(p.steps.size(), 2);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"create"_s, u"app.scribus"_s, u"base=pack:app.scribus"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-appbox"_s, u"genlaunchers"_s, u"--packs"_s, u"--user"_s}));
    QVERIFY(!p.steps[0].downloads);

    // A data row whose pack is on the medium: copied into the store, then grafted.
    e.id = u"data.tess"_s;
    p = installPlan(e, ctx);
    QVERIFY(p.isValid());
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"import"_s, u"/mnt/iso/packs/data.tess.kpack"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"packd"_s, u"graft data.tess"_s}));

    // No pack anywhere: the store lane, metered by its chain.
    e.id = u"app.kcalc"_s;
    p = installPlan(e, ctx);
    QVERIFY(p.isValid());
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-appbox"_s, u"install"_s, u"app.kcalc"_s}));
    QCOMPARE(p.steps[0].meter, Meter::AppboxInstall);
    QCOMPARE(p.steps[0].units, 5);
    QVERIFY(p.steps[0].downloads);

    e.id = u"app.maxima"_s;
    QVERIFY(!installPlan(e, ctx).isValid()); // no chain

    // A proprietary row asks first, with its method and its licence, and
    // only then builds; a pack of one is composed, and asks nothing.
    e.id = u"app.kcalc"_s;
    e.name = u"Calc <Pro>"_s;
    e.proprietary = true;
    e.license = u"LicenseRef-proprietary=https://example.com/eula"_s;
    p = installPlan(e, ctx);
    QVERIFY(p.isValid());
    QCOMPARE(p.steps.size(), 2);
    QCOMPARE(p.steps[0].kind, Step::Kind::Ask);
    QVERIFY(p.steps[0].questionText.contains(u"Box app · Proprietary"_s));
    QVERIFY(p.steps[0].questionText.contains(u"LicenseRef-proprietary=https://example.com/eula"_s));
    QVERIFY(p.steps[0].questionText.contains(u"Calc &lt;Pro&gt;"_s));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-appbox"_s, u"install"_s, u"app.kcalc"_s}));
    e.id = u"app.scribus"_s;
    p = installPlan(e, ctx);
    QVERIFY(p.steps[0].kind != Step::Kind::Ask);
    e.proprietary = false;
    e.name.clear();
    e.license.clear();
    // An out-of-date box the store built: `kdos-appbox update`, metered by
    // its chain and the closing line.
    e.id = u"app.kcalc"_s;
    e.state = EntryState::Upgradeable;
    p = installPlan(e, ctx);
    QVERIFY(p.isValid());
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-appbox"_s, u"update"_s, u"app.kcalc"_s}));
    QCOMPARE(p.steps[0].meter, Meter::AppboxInstall);
    QCOMPARE(p.steps[0].units, 5);
    QVERIFY(p.steps[0].downloads);
    e.id = u"app.maxima"_s;
    QVERIFY(!installPlan(e, ctx).isValid()); // no chain to build again
    e.state = EntryState::None;

    Entry set;
    set.lane = Lane::Set;
    set.id = u"office"_s;
    set.members = {u"app.scribus"_s, u"app.kcalc"_s};
    p = installPlan(set, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-appbox"_s, u"install"_s, u"office"_s}));
    QCOMPARE(p.steps[0].units, 2);
    set.proprietary = true;
    p = installPlan(set, ctx);
    QCOMPARE(p.steps[0].kind, Step::Kind::Ask);
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-appbox"_s, u"install"_s, u"office"_s}));
    set.proprietary = false;
    set.members.clear();
    QVERIFY(!installPlan(set, ctx).isValid());

    Entry deb;
    deb.lane = Lane::Debian;
    deb.packages = {u"gimp"_s};
    p = installPlan(deb, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-appbox"_s, u"install"_s, u"deb:gimp"_s}));

    Entry pack;
    pack.lane = Lane::Pack;
    pack.id = u"box.work"_s;
    pack.kind = u"app"_s;
    pack.packOrigin = u"store"_s;
    p = installPlan(pack, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"create"_s, u"work"_s, u"base=pack:box.work"_s}));
    pack.packOrigin = u"medium"_s;
    p = installPlan(pack, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"import"_s, u"/mnt/iso/packs/box.work.kpack"_s, u"as"_s, u"work"_s}));
    pack.packOrigin = u"store"_s;
    pack.kind = u"runtime"_s;
    QVERIFY(!installPlan(pack, ctx).isValid()); // a stored runtime is already all it can be
    pack.state = EntryState::Upgradeable;
    p = installPlan(pack, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"import"_s, u"/mnt/iso/packs/box.work.kpack"_s}));

    Entry box;
    box.lane = Lane::Box;
    box.id = u"work"_s;
    QVERIFY(!installPlan(box, ctx).isValid());

    Entry port;
    port.lane = Lane::Port;
    port.id = u"kate"_s;
    // The dry run of the same install comes first, with no root, and only
    // what it prints asked about reaches pkexec.
    p = installPlan(port, ctx);
    QCOMPARE(p.steps.size(), 2);
    QCOMPARE(p.steps[0].kind, Step::Kind::Preview);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos"_s, u"update"_s, u"install"_s, u"--dry-run"_s, u"--prebuilt"_s, u"kate"_s}));
    QVERIFY(!p.steps[0].downloads);
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"pkexec"_s, u"/usr/libexec/kdos-discover/kdos-ports-helper"_s, u"install"_s, u"kate"_s}));
    QVERIFY(p.steps[1].downloads); // the binhost's packages are fetched for it
    // From a binhost on this computer, the medium's, it reaches no network,
    // so an offline machine runs it.
    PlanContext local = ctx;
    local.localBinhost = true;
    p = installPlan(port, local);
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"pkexec"_s, u"/usr/libexec/kdos-discover/kdos-ports-helper"_s, u"install"_s, u"kate"_s}));
    QVERIFY(!p.steps[1].downloads);

    // The same port built here goes through the builder, its own program
    // under its own polkit action, and downloads its sources.
    Entry built = port;
    built.lane = Lane::PortSource;
    QCOMPARE(originOf(Lane::PortSource), u"kdos-ports-source"_s);
    p = installPlan(built, ctx);
    QCOMPARE(p.steps[0].kind, Step::Kind::Preview);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos"_s, u"update"_s, u"install"_s, u"--dry-run"_s, u"--source"_s, u"kate"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"pkexec"_s, u"/usr/libexec/kdos-discover/kdos-ports-builder"_s, u"install"_s, u"kate"_s}));
    QVERIFY(p.steps[1].downloads);
    // Its sources are fetched whatever the binhost is.
    QVERIFY(installPlan(built, local).steps[1].downloads);

    QTemporaryDir dir;
    const QString ktar = dir.filePath(u"set.ktar"_s);
    QFile f(ktar);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
    f.close();
    Entry archive;
    archive.lane = Lane::Archive;
    archive.path = ktar;
    archive.members = {u"app.scribus"_s, u"app.kcalc"_s};
    p = installPlan(archive, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-appbox"_s, u"import"_s, ktar}));
    QCOMPARE(p.steps[0].meter, Meter::AppboxImport);
    archive.members.clear();
    p = installPlan(archive, ctx);
    QVERIFY(!p.isValid()); // no SELECTION: not a set
    QVERIFY(p.refusal.contains(u"not a KDOS set"_s));
    archive.members = {u"app.scribus"_s};
    archive.path = u"relative.ktar"_s;
    QVERIFY(!installPlan(archive, ctx).isValid());
    archive.path = dir.filePath(u"absent.ktar"_s);
    QVERIFY(!installPlan(archive, ctx).isValid());

    Entry file;
    file.lane = Lane::PackFile;
    file.path = ktar;
    file.id = u"data.tess"_s;
    file.kind = u"data"_s;
    p = installPlan(file, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"import"_s, ktar}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"packd"_s, u"graft data.tess"_s}));
    file.signature = u"refused"_s;
    p = installPlan(file, ctx);
    QVERIFY(!p.isValid());
    QVERIFY(p.refusal.contains(u"not a KDOS pack"_s));
}

void ModelTest::plansRemove()
{
    const Catalogue cat = parseCatalogue(fixture("catalogue"));
    const PlanContext ctx = context(&cat);

    Entry e;
    e.lane = Lane::Catalogue;
    e.id = u"app.scribus"_s;
    // Every box is stopped before it goes: kdos-box remove refuses a running one.
    Plan p = removePlan(e, ctx);
    QCOMPARE(p.steps.size(), 4);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"stop"_s, u"app.scribus"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-box"_s, u"remove"_s, u"app.scribus"_s, u"--purge"_s}));
    QCOMPARE(argvOf(p.steps[2]), (QStringList{u"packd"_s, u"remove app.scribus"_s}));
    QCOMPARE(argvOf(p.steps[3]), (QStringList{u"kdos-appbox"_s, u"genlaunchers"_s, u"--packs"_s, u"--user"_s}));

    e.id = u"app.kcalc"_s; // running
    p = removePlan(e, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"stop"_s, u"app.kcalc"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-appbox"_s, u"uninstall"_s, u"app.kcalc"_s}));

    e.id = u"data.tess"_s;
    QVERIFY(!removePlan(e, ctx).isValid()); // on the medium only: nothing installed

    Entry box;
    box.lane = Lane::Box;
    box.id = u"work"_s;
    // A box on its own is asked about first, with no program run for the
    // question: what goes, and for a pack box the directory that stays.
    p = removePlan(box, ctx);
    QCOMPARE(p.steps.size(), 3);
    QCOMPARE(p.steps[0].kind, Step::Kind::Ask);
    QVERIFY(p.steps[0].program.isEmpty());
    QCOMPARE(p.steps[0].question, u"Remove the box work?"_s);
    QVERIFY(p.steps[0].questionText.contains(u"every launcher exported from it"_s));
    QVERIFY(p.steps[0].questionText.contains(u"~/.local/share/kdos/boxes/work"_s));
    QCOMPARE(p.steps[1].kind, Step::Kind::Run);
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-box"_s, u"stop"_s, u"work"_s}));
    QCOMPARE(p.steps[2].kind, Step::Kind::Run);
    QCOMPARE(argvOf(p.steps[2]), (QStringList{u"kdos-box"_s, u"remove"_s, u"work"_s, u"--purge"_s}));
    Entry storeBox;
    storeBox.lane = Lane::Box;
    storeBox.id = u"scratch"_s;
    storeBox.boxBase = u"image:debian:trixie"_s;
    p = removePlan(storeBox, ctx);
    QCOMPARE(p.steps[0].kind, Step::Kind::Ask);
    QVERIFY(p.steps[0].questionText.contains(u"every package installed in it"_s));
    QVERIFY(!p.steps[0].questionText.contains(u"writable layer"_s));

    Entry pack;
    pack.lane = Lane::Pack;
    pack.id = u"box.work"_s;
    pack.kind = u"app"_s;
    pack.packOrigin = u"store"_s;
    p = removePlan(pack, ctx);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"stop"_s, u"work"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-box"_s, u"remove"_s, u"work"_s, u"--purge"_s}));
    QCOMPARE(argvOf(p.steps[2]), (QStringList{u"packd"_s, u"remove box.work"_s}));

    // A port of the system (no world line) is refused, and so is a world
    // port an installed package needs. One installed on request that nothing
    // needs is a dry run of the removal, asked about before the helper runs
    // under pkexec.
    Entry port;
    port.lane = Lane::Port;
    port.id = u"kate"_s;
    port.name = u"Kate"_s;
    port.state = EntryState::Installed;
    p = removePlan(port, ctx);
    QVERIFY(!p.isValid());
    QVERIFY(p.refusal.contains(u"part of the KDOS system"_s));
    port.neededBy = u"kdevelop"_s;
    p = removePlan(port, ctx);
    QVERIFY(!p.isValid());
    QVERIFY(p.refusal.contains(u"needed by kdevelop"_s));
    port.neededBy.clear();
    port.id = u"librewolf"_s;
    port.removable = true;
    p = removePlan(port, ctx);
    QCOMPARE(p.steps.size(), 2);
    QCOMPARE(p.steps[0].kind, Step::Kind::Preview);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos"_s, u"update"_s, u"remove"_s, u"--dry-run"_s, u"librewolf"_s}));
    QCOMPARE(p.steps[1].kind, Step::Kind::Run);
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"pkexec"_s, u"/usr/libexec/kdos-discover/kdos-ports-helper"_s, u"remove"_s, u"librewolf"_s}));
    QVERIFY(!p.steps[1].downloads);
    port.state = EntryState::None;
    QVERIFY(!removePlan(port, ctx).isValid());
    // The built-here twin of an installed port removes the same package by
    // the same steps; not installed, it has nothing to remove.
    port.state = EntryState::Installed;
    port.lane = Lane::PortSource;
    p = removePlan(port, ctx);
    QCOMPARE(p.steps.size(), 2);
    QCOMPARE(p.steps[0].kind, Step::Kind::Preview);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos"_s, u"update"_s, u"remove"_s, u"--dry-run"_s, u"librewolf"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"pkexec"_s, u"/usr/libexec/kdos-discover/kdos-ports-helper"_s, u"remove"_s, u"librewolf"_s}));
    port.removable = false;
    QVERIFY(removePlan(port, ctx).refusal.contains(u"part of the KDOS system"_s));
    port.removable = true;
    port.state = EntryState::None;
    QVERIFY(!removePlan(port, ctx).isValid());

    Entry deb;
    deb.lane = Lane::Debian;
    deb.packages = {u"gimp"_s};
    QCOMPARE(argvOf(removePlan(deb, ctx).steps[0]), (QStringList{u"kdos-appbox"_s, u"uninstall"_s, u"deb:gimp"_s}));
    PlanContext withBox = ctx;
    Entry image;
    image.lane = Lane::AppImage;
    image.id = u"org.example.tidy"_s;
    image.name = u"Tidy"_s;
    image.state = EntryState::Installed;
    const Plan gone = removePlan(image, ctx);
    QCOMPARE(argvOf(gone.steps[0]), (QStringList{u"kdos-box"_s, u"stop"_s, u"appimage.org.example.tidy"_s}));
    QCOMPARE(argvOf(gone.steps[1]), (QStringList{u"kdos-appbox"_s, u"uninstall"_s, u"appimage:org.example.tidy"_s}));
    // Only a rebuild over newer shared parts: the file is what installs one.
    QVERIFY(!installPlan(image, ctx).isValid());
    image.state = EntryState::Upgradeable;
    QCOMPARE(argvOf(installPlan(image, ctx).steps[0]), (QStringList{u"kdos-appbox"_s, u"update"_s, u"appimage:org.example.tidy"_s}));
    image.id = u"--force"_s;
    QVERIFY(!installPlan(image, ctx).isValid());
    QVERIFY(!removePlan(image, ctx).isValid());
    withBox.boxes.insert(u"deb.gimp"_s, BoxRow{u"deb.gimp"_s, u"image:kdos/deb.gimp"_s, u"running"_s, u"persistent"_s, u"session"_s, 0});
    p = removePlan(deb, withBox);
    QCOMPARE(argvOf(p.steps[0]), (QStringList{u"kdos-box"_s, u"stop"_s, u"deb.gimp"_s}));
    QCOMPARE(argvOf(p.steps[1]), (QStringList{u"kdos-appbox"_s, u"uninstall"_s, u"deb:gimp"_s}));
}

void ModelTest::plansRefuseUnsafeNames()
{
    const Catalogue cat = parseCatalogue(fixture("catalogue"));
    const PlanContext ctx = context(&cat);
    for (const Lane lane : {Lane::Catalogue, Lane::Set, Lane::Pack, Lane::Port, Lane::PortSource, Lane::Box}) {
        Entry e;
        e.lane = lane;
        e.id = u"--all"_s;
        e.members = {u"x"_s};
        QVERIFY2(!installPlan(e, ctx).isValid() || lane == Lane::Box, qPrintable(originOf(lane)));
        QVERIFY(!removePlan(e, ctx).isValid());
    }
    /* A box has no install here; the refusal says where one is made. */
    Entry box;
    box.lane = Lane::Box;
    box.id = u"dev"_s;
    QVERIFY(installPlan(box, ctx).refusal.contains(u"Boxes application"_s));
    Entry deb;
    deb.lane = Lane::Debian;
    deb.packages = {u"--force"_s};
    QVERIFY(!installPlan(deb, ctx).isValid());
    QVERIFY(!removePlan(deb, ctx).isValid());
}

void ModelTest::meter()
{
    StepMeter m(Meter::AppboxInstall, 5);
    QVERIFY(m.feed(u"==> building kdos/base"_s));
    QVERIFY(m.feed(u"    kdos/rt-qt is already here"_s));
    QVERIFY(!m.feed(u"STEP 1/2: FROM kdos/rt-qt"_s)); // podman's own chatter moves nothing
    QVERIFY(m.feed(u"==> building kdos/rt-kde"_s));
    QVERIFY(m.feed(u"==> building kdos/app.kcalc"_s));
    QCOMPARE(m.done(), 4);
    QVERIFY(!m.feed(u"==> building kdos/extra"_s)); // the last unit is the closing line's
    QVERIFY(!m.finished());
    QVERIFY(m.feed(u"==> app.kcalc installed"_s));
    QCOMPARE(m.done(), 5);
    QVERIFY(m.finished());

    // An update closes on `updated`, or on `is up to date` with nothing built.
    StepMeter up(Meter::AppboxInstall, 3);
    QVERIFY(up.feed(u"    kdos/base is already here"_s));
    QVERIFY(up.feed(u"==> building kdos/app.kcalc"_s));
    QVERIFY(up.feed(u"==> app.kcalc updated"_s));
    QVERIFY(up.finished());
    StepMeter current(Meter::AppboxInstall, 3);
    QVERIFY(current.feed(u"==> app.kcalc is up to date"_s));
    QVERIFY(current.finished());
    QCOMPARE(current.done(), 3);

    StepMeter set(Meter::AppboxSet, 2);
    QVERIFY(!set.feed(u"==> building kdos/base"_s));
    QVERIFY(set.feed(u"==> app.scribus installed"_s));
    QVERIFY(set.feed(u"==> app.kcalc installed"_s));
    QVERIFY(!set.feed(u"==> app.more installed"_s));
    QCOMPARE(set.done(), 2);

    StepMeter imp(Meter::AppboxImport, 2);
    QVERIFY(imp.feed(u"==> app.scribus"_s));
    QVERIFY(!imp.feed(u"  app.kcalc: not in this archive"_s));
    QVERIFY(imp.feed(u"==> 1 imported, 1 failed"_s));
    QVERIFY(imp.finished());
    QCOMPARE(imp.done(), 2);
}

QTEST_GUILESS_MAIN(ModelTest)

#include "modeltest.moc"
