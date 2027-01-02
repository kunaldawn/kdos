/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — an Entry as Discover's AbstractResource
 *
 * LAUNCHING NEVER GOES THROUGH A SHELL. A boxed application is started from
 * the launcher kdos-appbox genlaunchers wrote for its box, through KIO's
 * launcher job; a box with no application opens Konsole on `kdos-box enter`;
 * a host program is started from its own desktop entry. Each is a program and
 * an argument list.
 * ---------------------------------
 */

#include "KdosResource.h"
#include "KdosBackend.h"

#include <appstream/AppStreamUtils.h>

#include <KConfigGroup>
#include <KDesktopFile>
#include <KFormat>
#include <KIO/ApplicationLauncherJob>
#include <KLocalizedString>
#include <KService>
#include <KShell>

#include <QDir>
#include <QSet>
#include <QFileInfo>
#include <QIcon>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Kdos
{

static QString laneName(Lane lane)
{
    switch (lane) {
    case Lane::Catalogue:
        return u"catalogue"_s;
    case Lane::Set:
        return u"set"_s;
    case Lane::Debian:
        return u"debian"_s;
    case Lane::AppImage:
        return u"appimage"_s;
    case Lane::Pack:
        return u"pack"_s;
    case Lane::Box:
        return u"box"_s;
    case Lane::Port:
        return u"port"_s;
    case Lane::PortSource:
        return u"port-source"_s;
    case Lane::Archive:
        return u"archive"_s;
    case Lane::PackFile:
        return u"packfile"_s;
    }
    return {};
}

QString KdosResource::keyOf(const Entry &e)
{
    const bool isFile = e.lane == Lane::Archive || e.lane == Lane::PackFile;
    return laneName(e.lane) + u'/' + (isFile ? e.path : e.id);
}

KdosResource::KdosResource(const Entry &entry, KdosBackend *backend)
    : AbstractResource(backend)
    , m_entry(entry)
{
}

KdosBackend *KdosResource::kdosBackend() const
{
    return static_cast<KdosBackend *>(backend());
}

void KdosResource::setEntry(const Entry &e)
{
    const Entry old = std::exchange(m_entry, e);
    QVector<QByteArray> moved;
    if (old.state != e.state) {
        Q_EMIT stateChanged();
        moved << "state" << "status" << "canUpgrade" << "isInstalled";
    }
    if (old.installedVersion != e.installedVersion || old.availableVersion != e.availableVersion) {
        Q_EMIT versionsChanged();
        moved << "installedVersion" << "availableVersion";
    }
    if (old.size != e.size || old.sizeIsEstimate != e.sizeIsEstimate) {
        Q_EMIT sizeChanged();
        moved << "size" << "sizeDescription";
    }
    if (old.icon != e.icon)
        Q_EMIT iconChanged();
    if (old.description != e.description)
        Q_EMIT longDescriptionChanged();
    if (old.license != e.license)
        Q_EMIT licensesChanged();
    Q_EMIT entryChanged();
    if (!moved.isEmpty())
        Q_EMIT backend()->resourcesChanged(this, moved);
}

QString KdosResource::packageName() const
{
    return m_entry.lane == Lane::Archive || m_entry.lane == Lane::PackFile ? m_entry.path : m_entry.id;
}

QString KdosResource::name() const
{
    return m_entry.name.isEmpty() ? m_entry.id : m_entry.name;
}

QString KdosResource::comment()
{
    return m_entry.summary;
}

QVariant KdosResource::icon() const
{
    if (QDir::isAbsolutePath(m_entry.icon) && QFileInfo::exists(m_entry.icon))
        return QIcon(m_entry.icon);
    if (!m_entry.icon.isEmpty() && QIcon::hasThemeIcon(m_entry.icon))
        return m_entry.icon;
    return u"application-x-executable"_s;
}

AbstractResource::State KdosResource::state()
{
    // A file that is no set or no pack has nothing to install: Broken is the
    // state Discover's Install button is disabled on, which the page's
    // error notice explains.
    if ((m_entry.lane == Lane::PackFile || m_entry.lane == Lane::Archive) && m_entry.signature == "refused"_L1)
        return Broken;
    switch (m_entry.state) {
    case EntryState::None:
        return None;
    case EntryState::Installed:
        return Installed;
    case EntryState::Upgradeable:
        return Upgradeable;
    }
    return Broken;
}

// The kdos-method markers are the entry's method, for an application only:
// a "By how it installs" page lists what a person installs to use, never
// the runtimes, libraries and add-ons the same lanes carry. A Debian
// application carries one only while its box exists: the lane's thousands
// are found by search, and the resources earlier searches left behind
// would make the page a different list each time.
bool KdosResource::hasCategory(const QString &category) const
{
    if (isMethodMarker(category)) {
        if (m_entry.lane == Lane::Debian && m_entry.state == EntryState::None)
            return false;
        return type() == Application && methodMarkers(methodOf(m_entry)).contains(category);
    }
    return m_entry.categories.contains(category);
}

QUrl KdosResource::homepage()
{
    return QUrl(m_entry.homepage);
}

AbstractResource::Type KdosResource::type() const
{
    switch (m_entry.lane) {
    case Lane::Catalogue:
    case Lane::Pack:
        return m_entry.kind.isEmpty() || m_entry.kind == "app"_L1 ? Application : ApplicationSupport;
    case Lane::Port:
    case Lane::PortSource:
        // The AppStream kind of the component the port is listed by: an
        // add-on is listed with the add-ons, a console program or anything
        // else no desktop application under Application Support.
        if (m_entry.kind == "addon"_L1)
            return Addon;
        return m_entry.kind.isEmpty() || m_entry.kind == "desktop-application"_L1 ? Application : ApplicationSupport;
    case Lane::Set:
    case Lane::Debian:
    case Lane::AppImage:
    case Lane::Box:
    case Lane::Archive:
    case Lane::PackFile:
        return Application;
    }
    return Application;
}

quint64 KdosResource::size()
{
    return m_entry.size;
}

// An empty description hides the page's size row: Discover spins a busy
// indicator for ever beside a size of 0 that has a description, and prints
// the description under every row of a list. The page's notice says when a
// size is an estimate, so the estimate itself stays short enough for the
// size column.
QString KdosResource::sizeDescription()
{
    if (m_entry.size == 0)
        return {};
    const QString bytes = KFormat().formatByteSize(double(m_entry.size));
    return m_entry.sizeIsEstimate ? i18nc("@info an estimated size", "About %1", bytes) : bytes;
}

QJsonArray KdosResource::licenses()
{
    return m_entry.license.isEmpty() ? QJsonArray() : AppStreamUtils::licenses(m_entry.license);
}

QString KdosResource::installedVersion() const
{
    return m_entry.installedVersion;
}

QString KdosResource::availableVersion() const
{
    return m_entry.availableVersion;
}

QString KdosResource::longDescription()
{
    if (m_entry.descriptionIsMarkup)
        return m_entry.description;
    QString text = m_entry.description.toHtmlEscaped();
    text.replace(u"\n\n"_s, u"</p><p>"_s);
    text.replace(u'\n', u"<br/>"_s);
    return text.isEmpty() ? QString() : u"<p>"_s + text + u"</p>"_s;
}

QString KdosResource::origin() const
{
    return originOf(m_entry.lane, m_entry.packOrigin);
}

// What Discover shows as where a resource comes from is how it installs:
// the label in every list row, beside the Install button and in the source
// picker of an application offered more than one way. The origin itself
// stays the lane's, which the filters and the twins are keyed by; a `deb` or
// `repo` row is built in a box like any store-lane row and keeps that origin,
// and its publisher is its author, on the page's byline.
QString KdosResource::displayOrigin() const
{
    return methodLabel(methodOf(m_entry));
}

QString KdosResource::section()
{
    for (const QString &c : m_entry.categories) {
        if (!c.startsWith("kdos-"_L1))
            return c;
    }
    return {};
}

QString KdosResource::author() const
{
    return m_entry.author;
}

QStringList KdosResource::mimetypes() const
{
    return m_entry.mimetypes;
}

QList<PackageState> KdosResource::addonsInformation()
{
    return {};
}

// Discover's lists drop every resource whose appstreamId another one in the
// same list already has, so a resource with no AppStream id of its own gets
// one made from its key. The io.kdos. prefix is KDOS's own reverse-DNS name,
// which no Debian or host component carries; url() and the appstream://
// lookup read the entry's real id, never this one.
QString KdosResource::appstreamId() const
{
    if (!m_entry.appstreamId.isEmpty())
        return m_entry.appstreamId;
    const bool isFile = m_entry.lane == Lane::Archive || m_entry.lane == Lane::PackFile;
    return u"io.kdos."_s + laneName(m_entry.lane) + u'.' + (isFile ? m_entry.path : m_entry.id);
}

QUrl KdosResource::url() const
{
    if (m_entry.lane == Lane::Archive || m_entry.lane == Lane::PackFile)
        return QUrl::fromLocalFile(m_entry.path);
    if (!m_entry.appstreamId.isEmpty())
        return QUrl(u"appstream://"_s + m_entry.appstreamId);
    QUrl u;
    u.setScheme(backend()->name());
    u.setHost(laneName(m_entry.lane));
    u.setPath(u'/' + m_entry.id);
    return u;
}

QString KdosResource::sourceIcon() const
{
    switch (methodOf(m_entry)) {
    case Method::Prebuilt:
        return u"start-here-kdos"_s;
    case Method::Source:
        return u"run-build"_s;
    case Method::Box:
    case Method::BoxProprietary:
        if (m_entry.lane == Lane::AppImage)
            return u"application-x-executable"_s;
        return m_entry.lane == Lane::Box ? u"utilities-terminal"_s : u"application-vnd.debian.binary-package"_s;
    case Method::Pack:
        if (m_entry.packOrigin == "medium"_L1)
            return u"media-optical"_s;
        return m_entry.lane == Lane::Archive || m_entry.lane == Lane::PackFile ? u"document-open"_s : u"package-x-generic"_s;
    }
    return u"package-x-generic"_s;
}

QDate KdosResource::releaseDate() const
{
    return {};
}

// A host port is removable only when it was installed on request and nothing
// installed needs it (`kdos update removable`); every other port is part of
// the system and leaves with the system version. Both twins of an installed
// port answer the same, since they are one package.
bool KdosResource::isRemovable() const
{
    switch (m_entry.lane) {
    case Lane::Port:
    case Lane::PortSource:
        return m_entry.state != EntryState::None && m_entry.removable;
    case Lane::Archive:
    case Lane::PackFile:
        return false;
    default:
        return true;
    }
}

// A box's own launcher is `kdos app launch`'s choice: the one whose launcher
// id is the box id (a pack's only one), or whose name is the id less `app.`,
// compared without `-` and `_`. Without it the first in name order opens, and
// app.sonicpi's is Pure Data's, not Sonic Pi's (`sonic-pi`).
static bool ownLauncher(const QString &box, const QString &file)
{
    const QString id = file.chopped(8); // ".desktop"
    if (id == box)
        return true;
    if (!id.startsWith(box + u'.'))
        return false;
    QString name = id.mid(box.size() + 1);
    QString want = box.startsWith(u"app."_s) ? box.mid(4) : box;
    name.remove(u'-').remove(u'_');
    want.remove(u'-').remove(u'_');
    return name == want;
}

QHash<QString, BoxLauncher> boxLaunchers()
{
    QHash<QString, BoxLauncher> out;
    QSet<QString> own;
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation));
    const QStringList files = dir.entryList({u"*.desktop"_s}, QDir::Files, QDir::Name);
    for (const QString &f : files) {
        const QString path = dir.filePath(f);
        KDesktopFile df(path);
        const KConfigGroup g = df.desktopGroup();
        if (!g.readEntry("X-KDOS-Alien", false) || df.noDisplay())
            continue;
        const QStringList args = KShell::splitArgs(g.readEntry("Exec"));
        if (args.size() < 3 || args[0] != "kdos-appbox"_L1 || args[1] != "-b"_L1 || own.contains(args[2]))
            continue;
        if (ownLauncher(args[2], f)) {
            own.insert(args[2]);
            out.insert(args[2], BoxLauncher{path, df.readIcon()});
        } else if (!out.contains(args[2])) {
            out.insert(args[2], BoxLauncher{path, df.readIcon()});
        }
    }
    return out;
}

bool KdosResource::canExecute() const
{
    if (m_entry.state == EntryState::None)
        return false;
    if (m_entry.lane == Lane::Box)
        return !QStandardPaths::findExecutable(u"konsole"_s).isEmpty();
    if (m_entry.lane == Lane::Port || m_entry.lane == Lane::PortSource)
        return !m_entry.desktopId.isEmpty();
    // A row whose box gives the host only commands has no window to launch.
    if (m_entry.launcher.isEmpty() && !m_entry.commands.isEmpty())
        return false;
    return !m_entry.box.isEmpty() && m_entry.kind != "data"_L1;
}

void KdosResource::invokeApplication() const
{
    if (m_entry.lane == Lane::Box) {
        // `enter` would open a terminal window of its own when it finds one;
        // KDOS_BOX_NOTERM makes it run in the Konsole started here.
        QProcess p;
        p.setProgram(u"konsole"_s);
        p.setArguments({u"-e"_s, u"kdos-box"_s, u"enter"_s, m_entry.id});
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(u"KDOS_BOX_NOTERM"_s, u"1"_s);
        p.setProcessEnvironment(env);
        p.startDetached();
        return;
    }

    KService::Ptr service;
    if (m_entry.lane == Lane::Port || m_entry.lane == Lane::PortSource) {
        // The entry chosen when the listing was read may not have been
        // installed then; the first of the component's entries installed
        // now is the one launched.
        QStringList ids = m_entry.desktopIds;
        ids.prepend(m_entry.desktopId);
        for (QString id : std::as_const(ids)) {
            if (id.endsWith(".desktop"_L1))
                id.chop(8);
            if (!id.isEmpty() && (service = KService::serviceByDesktopName(id)))
                break;
        }
    } else {
        // The launcher the last refresh saw, else one written since.
        QString path = m_entry.launcher;
        if (path.isEmpty() || !QFileInfo::exists(path))
            path = boxLaunchers().value(m_entry.box).path;
        if (!path.isEmpty())
            service = KService::Ptr(new KService(path));
    }
    if (!service) {
        Q_EMIT backend()->passiveMessage(i18n("%1 has no launcher yet. Run “kdos-appbox genlaunchers --packs --user” and try again.", name()));
        return;
    }
    auto *job = new KIO::ApplicationLauncherJob(service);
    job->start();
}

QString KdosResource::executeLabel() const
{
    if (m_entry.lane == Lane::Box)
        return i18nc("@action:button", "Open Terminal");
    return AbstractResource::executeLabel();
}

QStringList KdosResource::topObjects() const
{
    return {u"qrc:/kdos/KdosNotice.qml"_s};
}

QStringList KdosResource::bottomObjects() const
{
    return {u"qrc:/kdos/KdosBox.qml"_s, u"qrc:/kdos/KdosMembers.qml"_s};
}

// The badge beside the author on the application page: a pack whose
// signature verified, and every resource that runs in a box, named.
static bool signatureVerified(const Entry &e)
{
    return e.lane == Lane::PackFile && !e.signature.isEmpty() && e.signature != "unsigned"_L1 && e.signature != "refused"_L1;
}

QString KdosResource::verifiedMessage() const
{
    QStringList said;
    if (signatureVerified(m_entry))
        said << i18n("Signed by %1, verified on this computer.", m_entry.signature);
    if (!m_entry.box.isEmpty())
        said << i18n("Runs in the box “%1”, apart from the rest of the system.", m_entry.box);
    return said.join(u' ');
}

QString KdosResource::verifiedIconName() const
{
    return signatureVerified(m_entry) ? u"security-high"_s : u"security-medium"_s;
}

void KdosResource::setFailure(const QString &said)
{
    if (m_failure == said)
        return;
    m_failure = said;
    Q_EMIT entryChanged();
}

QString KdosResource::kdosNotice() const
{
    if (!m_failure.isEmpty())
        return m_failure;
    const Entry &e = m_entry;
    // Before an install the notice opens with the method's one line, the
    // label's meaning; what follows is this resource's own case.
    const QString lead = methodExplanation(methodOf(e)) + u' ';
    switch (e.lane) {
    case Lane::Catalogue:
        // An update is said before how the application is reached: it is
        // what the Update button on the page does.
        if (e.state == EntryState::Upgradeable && e.packOrigin.isEmpty())
            return i18n("The catalogue builds %1 differently now. Updating builds it again on this computer, which needs a network connection, then makes its box again over the new build; the box's settings and the files it wrote are kept. A running %1 is closed first.", e.name);
        if (e.state != EntryState::None && e.launcher.isEmpty() && !e.commands.isEmpty() && !e.box.isEmpty())
            return e.commands.size() == 1
                ? i18n("%1 is a command, not a window: type %2 in a terminal and it runs in the box “%3”.", e.name, e.commands.first(), e.box)
                : i18n("%1 gives commands, not a window: type %2 in a terminal and each runs in the box “%3”.",
                       e.name,
                       e.commands.join(i18nc("@info separator of command names", ", ")),
                       e.box);
        if (e.state != EntryState::None)
            return {};
        if (e.packOrigin == "store"_L1)
            return lead + i18n("It installs from the pack already in the pack store; no network connection is needed.");
        if (e.packOrigin == "medium"_L1)
            return lead + i18n("It installs from the pack on the KDOS medium; no network connection is needed.");
        // A proprietary row says, before Install, whose licence it comes
        // under and that KDOS does not host it; the publisher is its
        // `about` row's author, or else the application's name.
        if (e.proprietary) {
            const QString vendor = e.author.isEmpty() ? e.name : e.author;
            return lead + i18n("It is downloaded from %1 onto this computer under %1's licence, which installing accepts; KDOS does not host or redistribute it. It is built here in a box of its own, with the Debian packages it needs; this needs a network connection, and the size is an estimate.", vendor);
        }
        if (e.vendorRepo)
            return lead + i18n("It is built from its publisher's apt repository, checked against the publisher's signing key, and the Debian packages it needs, which needs a network connection. The size is an estimate, and counts the shared base and runtime when this computer has not built them yet.");
        if (e.vendorDeb)
            return lead + i18n("It is built from its publisher's .deb release and the Debian packages it needs, which needs a network connection. The size is an estimate, and counts the shared base and runtime when this computer has not built them yet.");
        if (e.vendorDownload)
            return lead + i18n("It is built from its publisher's own download and the Debian packages it needs, which needs a network connection. The size is an estimate, and counts the shared base and runtime when this computer has not built them yet.");
        return lead + i18n("It is built from Debian packages, which needs a network connection. The size is an estimate, and counts the shared base and runtime when this computer has not built them yet.");
    case Lane::Debian:
        if (e.state != EntryState::None)
            return {};
        return lead + i18n("It is built from the Debian package %1, which needs a network connection.", e.packages.value(0));
    case Lane::AppImage:
        if (e.state == EntryState::Upgradeable)
            return i18n("The parts that AppImages share have changed. Updating builds %1 again over the new ones, from the copy its box holds; its settings and files are kept. This needs a network connection, and a running %1 is closed first.", e.name);
        return i18n("This AppImage was installed from a file that nobody checked, and KDOS gets no updates for it. To update it, download the newer file and open it: it replaces this one and keeps its settings and files. Removing it keeps the files it wrote under ~/.local/share/kdos/boxes/%1.", e.box);
    case Lane::Set:
        if (e.vendorDeb || e.vendorDownload)
            return i18np("Builds one application of the KDOS catalogue on this computer, in a box of its own, from Debian packages and its publisher's own package. This needs a network connection.",
                         "Builds %1 applications of the KDOS catalogue on this computer, one after another, each in a box of its own, from Debian packages and, for some, their publisher's own package. This needs a network connection.",
                         int(e.members.size()));
        return i18np("Builds one application of the KDOS catalogue on this computer, in a box of its own, from Debian packages. This needs a network connection.",
                     "Builds %1 applications of the KDOS catalogue on this computer, one after another, each in a box of its own, from Debian packages. This needs a network connection.",
                     int(e.members.size()));
    case Lane::Pack:
        if (e.packOrigin == "medium"_L1)
            return lead + i18n("It is on the KDOS medium; installing copies it into the pack store, where kdos-packd checks it.");
        if (e.state == EntryState::Upgradeable)
            return i18n("The KDOS medium carries a newer version, %1.", e.availableVersion);
        return {};
    case Lane::Box:
        return i18n("Removing a box keeps its profile and the files it wrote under ~/.local/share/kdos/boxes/%1.", e.id);
    case Lane::PortSource:
        if (e.state == EntryState::None && kdosBackend()->planContext().live)
            return lead + i18n("%1 is built from its recipe into this live session, which runs from memory and is gone when the machine restarts; install KDOS to keep it. Its sources are downloaded, and so is each dependency this system lacks unless the setting says to build those too. A build can take minutes or hours. Before it asks for the administrator password, which it does each time, it says how many packages it builds and how many it downloads.", e.name);
        if (e.state == EntryState::None)
            return lead + i18n("%1 is built from its recipe into this version of the system, and the next system update builds it again. Its sources are downloaded, and so is each dependency this system lacks unless the setting says to build those too. A build can take minutes or hours. Before it asks for the administrator password, which it does each time, it says how many packages it builds and how many it downloads.", e.name);
        [[fallthrough]];
    case Lane::Port:
        if (e.state == EntryState::None && kdosBackend()->planContext().live)
            return lead + i18n("It comes from the KDOS binary host into this live session, which runs from memory and is gone when the machine restarts; install KDOS to keep it. It downloads only what the binary host cache does not already hold; nothing is built. Before it asks for the administrator password it says how many packages it installs and how much of that it downloads.");
        if (e.state == EntryState::None)
            return lead + i18n("It comes from the KDOS binary host into this version of the system, and the next system update keeps it. It downloads only what the binary host cache does not already hold; nothing is built. Before it asks for the administrator password it says how many packages it installs and how much of that it downloads.");
        if (e.removable)
            return i18n("Installed on request. Removing it also takes out what it brought that nothing else installed needs.");
        if (!e.neededBy.isEmpty())
            return i18n("Needed by %1, which is installed, so it is not removed on its own.", e.neededBy);
        return i18n("Part of the KDOS system: it is updated with the system and is not removed on its own.");
    case Lane::Archive:
        if (e.signature == "refused"_L1)
            return i18n("This file holds no list of applications to import: it is not a set made by “kdos-appbox export”, and there is nothing in it to install.");
        if (e.signature == "signed-index"_L1)
            return i18n("The set's index is signed; kdos-packd checks every pack against it before installing.");
        return i18n("The set's index is not signed. Its packs install as unsigned, and a computer set to require signatures refuses them.");
    case Lane::PackFile:
        if (e.signature == "unsigned"_L1)
            return i18n("This pack is not signed. It installs as unsigned, and a computer set to require signatures refuses it.");
        if (e.signature == "refused"_L1)
            return i18n("kdos-pack refused this file: it is not a KDOS pack, or its payload or its signature does not verify.");
        return {};
    }
    return {};
}

int KdosResource::kdosNoticeType() const
{
    if (!m_failure.isEmpty())
        return InlineMessage::Error;
    const Entry &e = m_entry;
    if ((e.lane == Lane::PackFile || e.lane == Lane::Archive) && e.signature == "refused"_L1)
        return InlineMessage::Error;
    if ((e.lane == Lane::PackFile && e.signature == "unsigned"_L1) || (e.lane == Lane::Archive && e.signature != "signed-index"_L1))
        return InlineMessage::Warning;
    if (e.lane == Lane::Archive || e.lane == Lane::PackFile)
        return InlineMessage::Positive;
    return InlineMessage::Information;
}

QStringList KdosResource::memberNames() const
{
    QStringList names;
    const PlanContext ctx = kdosBackend()->planContext();
    for (const QString &id : m_entry.members) {
        const QString shown = ctx.catalogue ? ctx.catalogue->rows.value(id).name : QString();
        names << (shown.isEmpty() ? id : shown);
    }
    return names;
}

// What `kdos-box list` reports, said for a person: base is pack:<id>,
// image:<ref> or "-"; state is podman's, or "not created" for a profile
// whose container the first start makes; accent is a KDOS accent's name or
// "session"; persistence is persistent, ephemeral or frozen.
QString KdosResource::boxBaseText() const
{
    const QString &base = m_entry.boxBase;
    if (base.isEmpty() || base == "-"_L1)
        return i18nc("@info what a box is made from", "Not recorded");
    if (base.startsWith("pack:"_L1)) {
        const QString id = base.mid(5);
        const PlanContext ctx = kdosBackend()->planContext();
        const QString shown = ctx.catalogue ? ctx.catalogue->rows.value(id).name : QString();
        return i18nc("@info what a box is made from", "The pack %1", shown.isEmpty() ? id : shown);
    }
    if (base.startsWith("image:kdos/"_L1))
        return i18nc("@info what a box is made from", "Debian packages, built on this computer");
    if (base.startsWith("image:"_L1))
        return i18nc("@info what a box is made from; %1 is a container image", "The image %1", base.mid(6));
    return base;
}

QString KdosResource::boxStateText() const
{
    const QString &st = m_entry.boxState;
    if (st == "running"_L1)
        return i18nc("@info a box's state", "Running");
    if (st == "paused"_L1)
        return i18nc("@info a box's state", "Paused");
    if (st == "not created"_L1)
        return i18nc("@info a box's state", "Made at its first start");
    if (st == "exited"_L1 || st == "stopped"_L1 || st == "created"_L1 || st == "configured"_L1)
        return i18nc("@info a box's state", "Stopped");
    return st;
}

QString KdosResource::boxAccentText() const
{
    const QString &accent = m_entry.boxAccent;
    // `session` is kdos-box's token for no accent: the title bar takes the
    // neutral KDOSBox scheme, not the session's accent.
    if (accent.isEmpty() || accent == "session"_L1)
        return i18nc("@info a box's accent colour", "Neutral");
    return accent.left(1).toUpper() + accent.mid(1);
}

QString KdosResource::boxPersistenceText() const
{
    const QString &p = m_entry.boxPersistence;
    if (p == "ephemeral"_L1)
        return i18nc("@info whether a box keeps its files", "No: it starts afresh every time");
    if (p == "frozen"_L1)
        return i18nc("@info whether a box keeps its files", "No: what it writes is dropped when it stops");
    if (p.isEmpty() || p == "persistent"_L1)
        return i18nc("@info whether a box keeps its files", "Yes");
    return p;
}

void KdosResource::fetchBoxGrants()
{
    if (!m_entry.box.isEmpty())
        kdosBackend()->readBoxGrants(this);
}

// The permissions the page shows, in the order the Boxes settings page
// lists them, each said as what it means for the person rather than as
// the podman flag; a key kdos-box did not print is left out.
void KdosResource::setBoxGrants(const BoxGrants &g)
{
    auto said = [](const QString &key, const QString &v) -> QString {
        if (key == "network"_L1) {
            if (v == "host"_L1)
                return i18nc("@info a box's network", "The computer's own network");
            if (v == "private"_L1)
                return i18nc("@info a box's network", "A network of its own, out to the internet");
            if (v == "none"_L1)
                return i18nc("@info a box's network", "None");
        }
        if (key == "home"_L1) {
            if (v == "shared"_L1)
                return i18nc("@info a box's files", "Your whole home folder, and every USB stick or second disk while it is mounted");
            if (v == "private"_L1)
                return i18nc("@info a box's files", "A home folder of its own");
        }
        if (key == "devices"_L1) {
            if (v == "shared"_L1)
                return i18nc("@info a box's devices", "Every device of the computer");
            if (v == "private"_L1)
                return i18nc("@info a box's devices", "None beyond its own");
        }
        if (key == "grant"_L1 && v == "none"_L1)
            return i18nc("@info a box's desktop grants", "None");
        if (v == "yes"_L1)
            return i18nc("@info a permission is given", "Allowed");
        if (v == "no"_L1)
            return i18nc("@info a permission is not given", "Not allowed");
        if (v == "auto"_L1)
            return i18nc("@info a permission follows the application", "When the application asks for it");
        if (v == "unlimited"_L1 || v == "all"_L1)
            return i18nc("@info a resource has no limit", "No limit");
        return v;
    };
    const QList<std::pair<QString, QString>> shown{
        {u"network"_s, i18nc("@label a box's permission", "Network:")},
        {u"home"_s, i18nc("@label a box's permission", "Files:")},
        {u"devices"_s, i18nc("@label a box's permission", "Devices:")},
        {u"gpu"_s, i18nc("@label a box's permission", "Graphics acceleration:")},
        {u"wayland"_s, i18nc("@label a box's permission", "Windows on the desktop:")},
        {u"x11"_s, i18nc("@label a box's permission", "X11 windows:")},
        {u"audio"_s, i18nc("@label a box's permission", "Sound:")},
        {u"grant"_s, i18nc("@label a box's permission", "Desktop grants:")},
        {u"memory"_s, i18nc("@label a box's limit", "Memory:")},
        {u"cpus"_s, i18nc("@label a box's limit", "Processors:")},
    };
    QVariantList rows;
    for (const auto &[key, label] : shown) {
        const auto v = g.values.constFind(key);
        if (v == g.values.constEnd())
            continue;
        rows << QVariantMap{{u"label"_s, label}, {u"value"_s, said(key, *v)}};
    }
    m_grants = rows;
    m_grantWarnings = g.warnings;
    Q_EMIT boxGrantsChanged();
}

void KdosResource::fetchChangelog()
{
    Q_EMIT changelogFetched({});
}

void KdosResource::fetchScreenshots()
{
    Screenshots shots;
    for (const QString &path : m_entry.screenshots)
        shots << Screenshot(QUrl::fromLocalFile(path));
    Q_EMIT screenshotsFetched(shots);
}

}
