/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 */

#include "boxesapp.h"

#include "accentmodel.h"
#include "boxlistmodel.h"
#include "boxtool.h"
#include "launch.h"

#include <KFormat>
#include <KLocalizedString>

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>
#include <QTextDocument>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{
/* A long install prints megabytes; the end is what says how it went. */
constexpr qsizetype InstallLogChars = 200000;

QStringList packageNames(const QString &text)
{
    static const QRegularExpression blank(u"[\\s,]+"_s);
    return text.split(blank, Qt::SkipEmptyParts);
}
}

BoxSections::BoxSections(BoxListModel *list, QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setSourceModel(list);
    setDynamicSortFilter(true);
    sort(0);
    connect(this, &QAbstractItemModel::rowsInserted, this, &BoxSections::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &BoxSections::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &BoxSections::countChanged);
}

QVariant BoxSections::data(const QModelIndex &index, int role) const
{
    if (role == SectionRole) {
        return QSortFilterProxyModel::data(index, BoxListModel::AppBoxRole).toBool() ? i18nc("@title:group boxes made by installing an application", "Application Boxes")
                                                                                     : i18nc("@title:group boxes the person made", "Your Boxes");
    }
    return QSortFilterProxyModel::data(index, role);
}

QHash<int, QByteArray> BoxSections::roleNames() const
{
    QHash<int, QByteArray> names = QSortFilterProxyModel::roleNames();
    names.insert(SectionRole, "section");
    return names;
}

int BoxSections::count() const
{
    return rowCount();
}

QString BoxSections::search() const
{
    return m_search;
}

void BoxSections::setSearch(const QString &text)
{
    const QString t = text.trimmed();
    if (t == m_search) {
        return;
    }
    beginFilterChange();
    m_search = t;
    endFilterChange(Direction::Rows);
    Q_EMIT searchChanged();
    Q_EMIT countChanged();
}

bool BoxSections::lessThan(const QModelIndex &a, const QModelIndex &b) const
{
    const bool appA = a.data(BoxListModel::AppBoxRole).toBool();
    const bool appB = b.data(BoxListModel::AppBoxRole).toBool();
    if (appA != appB) {
        return appB;
    }
    /* The listing is in the order of its names already. */
    return a.row() < b.row();
}

bool BoxSections::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    const QModelIndex i = sourceModel()->index(row, 0, parent);
    return m_search.isEmpty() || i.data(Qt::DisplayRole).toString().contains(m_search, Qt::CaseInsensitive)
        || i.data(BoxListModel::NameRole).toString().contains(m_search, Qt::CaseInsensitive);
}

BoxesApp::BoxesApp(QObject *parent)
    : QObject(parent)
    , m_tool(new BoxTool(this))
    , m_listing(new BoxListModel(m_tool, this))
    , m_sections(new BoxSections(m_listing, this))
    , m_newBox(new NewBox(m_listing, this))
    , m_accents(new AccentModel(this))
    , m_apps(new BoxAppsModel(this))
{
    /* Until a window that can be seen says otherwise. */
    m_listing->setActive(false);
    connect(m_listing, &BoxListModel::refreshed, this, [this] {
        refreshCurrent();
        Q_EMIT listChanged();
    });
    connect(m_listing, &BoxListModel::activeChanged, this, &BoxesApp::watchingChanged);
    connect(m_tool, &BoxTool::output, this, [this](const QString &text) {
        if (!m_installing) {
            return;
        }
        m_installLog += text;
        if (m_installLog.size() > InstallLogChars) {
            m_installLog.remove(0, m_installLog.indexOf(u'\n', m_installLog.size() - InstallLogChars) + 1);
        }
        Q_EMIT installChanged();
    });
    connect(m_newBox->job(), &CreateJob::finished, this, [this](bool ok) {
        const CreateJob *job = m_newBox->job();
        if (ok) {
            Q_EMIT workEnded(u"boxReady"_s, i18nc("@title:window notification", "Box Ready"), i18nc("@info %1 box", "%1 is ready to use.", job->box()), job->box());
        } else if (job->errorCode() != "cancelled"_L1) {
            Q_EMIT workEnded(u"boxFailed"_s,
                             job->errorTitle(),
                             i18nc("@info %1 box, %2 why", "%1: %2", job->box(), job->errorText()),
                             QString());
        }
    });
}

BoxSections *BoxesApp::list() const
{
    return m_sections;
}

BoxListModel *BoxesApp::listing() const
{
    return m_listing;
}

bool BoxesApp::isLoaded() const
{
    return m_listing->isLoaded();
}

QString BoxesApp::listError() const
{
    return m_listing->error();
}

int BoxesApp::total() const
{
    return m_listing->rowCount();
}

bool BoxesApp::isWatching() const
{
    return m_listing->isActive();
}

void BoxesApp::setWatching(bool watching)
{
    m_listing->setActive(watching);
}

NewBox *BoxesApp::newBox() const
{
    return m_newBox;
}

QObject *BoxesApp::accents() const
{
    return m_accents;
}

QString BoxesApp::currentBox() const
{
    return m_current;
}

QVariantMap BoxesApp::current() const
{
    return m_row;
}

bool BoxesApp::isBusy() const
{
    return !m_progress.isEmpty();
}

QString BoxesApp::progressText() const
{
    return m_progress;
}

QString BoxesApp::message() const
{
    return m_message;
}

int BoxesApp::messageType() const
{
    return m_messageType;
}

bool BoxesApp::isWorking() const
{
    return isBusy() || m_newBox->job()->isActive();
}

void BoxesApp::say(const QString &text, MessageType type)
{
    m_message = text;
    m_messageType = type;
    Q_EMIT messageChanged();
}

void BoxesApp::sayFailure(const QString &what, const QString &reason)
{
    say(reason.isEmpty() ? what : i18nc("@info %1 what failed, a sentence, %2 the reason", "%1 %2", what, reason), Error);
}

QString BoxesApp::asText(const QString &text)
{
    return Qt::mightBeRichText(text) || text.contains("&lt;"_L1) ? u"<qt>"_s + text.toHtmlEscaped() + u"</qt>"_s : text;
}

void BoxesApp::dismissMessage()
{
    if (!m_message.isEmpty()) {
        say(QString(), Information);
    }
}

void BoxesApp::refresh()
{
    m_listing->refresh();
}

QString BoxesApp::shown() const
{
    return m_row.value(u"displayName"_s).toString();
}

bool BoxesApp::openBox(const QString &name)
{
    if (!BoxTool::isValidBoxName(name)) {
        say(i18nc("@info %1 name", "“%1” is not a box name.", name), Error);
        return false;
    }
    if (name != m_current) {
        m_current = name;
        forgetPages();
        dismissMessage();
    }
    refreshCurrent();
    return true;
}

void BoxesApp::closeBox()
{
    m_current.clear();
    forgetPages();
    refreshCurrent();
}

void BoxesApp::forgetPages()
{
    ++m_appsSerial;
    ++m_snapshotsSerial;
    m_apps->setApps({});
    m_apps->setSearch(QString());
    m_appsLoad = m_snapshotsLoad = NotAsked;
    m_appsError.clear();
    m_snapshotsError.clear();
    m_snapshots.clear();
    if (!m_installing) {
        m_installLog.clear();
    }
    Q_EMIT appsChanged();
    Q_EMIT snapshotsChanged();
    Q_EMIT installChanged();
}

void BoxesApp::refreshCurrent()
{
    m_row = m_current.isEmpty() ? QVariantMap() : m_listing->describe(m_current);
    Q_EMIT currentChanged();
}

bool BoxesApp::ready()
{
    if (m_current.isEmpty()) {
        return false;
    }
    if (isBusy()) {
        say(i18nc("@info", "Another command is still running."), Warning);
        return false;
    }
    return true;
}

void BoxesApp::act(const QList<QStringList> &steps, const QString &working, const Done &done)
{
    dismissMessage();
    m_progress = working;
    Q_EMIT busyChanged();
    QList<std::pair<QString, QStringList>> run;
    for (const QStringList &args : steps) {
        run.append({u"kdos-box"_s, args});
    }
    m_tool->runSequence(run, [this, done](const BoxTool::Result &r) {
        m_progress.clear();
        done(r.exitCode, r.lastLine);
        /* After `done`: what waits for the work to end may end the
         * program. */
        Q_EMIT busyChanged();
        m_listing->refresh();
    });
}

void BoxesApp::startBox()
{
    if (!ready()) {
        return;
    }
    const QString name = shown();
    act({{u"start"_s, m_current}}, i18nc("@info:progress", "Starting %1…", name), [this, name](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info %1 box", "%1 is running.", name), Positive);
        } else {
            sayFailure(i18nc("@info %1 box", "%1 did not start.", name), last);
        }
    });
}

void BoxesApp::stopBox()
{
    if (!ready()) {
        return;
    }
    const QString name = shown();
    act({{u"stop"_s, m_current}}, i18nc("@info:progress", "Stopping %1…", name), [this, name](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info %1 box", "%1 is stopped.", name), Positive);
        } else {
            sayFailure(i18nc("@info %1 box", "%1 did not stop.", name), last);
        }
    });
}

void BoxesApp::deleteBox(bool data)
{
    if (!ready()) {
        return;
    }
    const QString name = shown();
    const QString box = m_current;
    /* Whose box it is, and so what may go with it, is the listing's to
     * say. */
    if (!m_row.value(u"listed"_s).toBool()) {
        say(i18nc("@info %1 box", "%1 is not in the list of boxes, so it was not deleted.", name), Warning);
        return;
    }
    if (m_row.value(u"settingsNeeded"_s).toBool()) {
        say(i18nc("@info %1 box", "The application of %1 is installed and needs these settings. To remove both, uninstall it in Discover.", name), Information);
        return;
    }
    /* An installed application's files are never this window's to erase,
     * whatever the listing said when the question was asked. */
    if (data && m_row.value(u"appBox"_s).toBool() && m_row.value(u"lane"_s).toString() == u"store"_s
        && (m_row.value(u"created"_s).toBool() || !m_row.value(u"appMissing"_s).toBool())) {
        say(i18nc("@info %1 box", "The application of %1 is installed, so its files were not deleted.", name), Warning);
        return;
    }
    /* An application's box comes back at the application's next launch, and
     * its settings wait for it; deleting them would also release the image
     * the application was installed as. */
    const bool comesBack = m_row.value(u"appBox"_s).toBool() && m_row.value(u"created"_s).toBool() && !data;
    QStringList args{u"remove"_s, box, u"--force"_s};
    if (!comesBack) {
        args << u"--purge"_s;
    }
    if (data) {
        args << u"--data"_s;
    }
    act({args}, i18nc("@info:progress", "Deleting %1…", name), [this, name, box, comesBack](int code, const QString &last) {
        if (code != 0) {
            sayFailure(i18nc("@info %1 box", "%1 was not deleted completely.", name), last);
            return;
        }
        if (m_current == box) {
            closeBox();
        }
        say(comesBack ? i18nc("@info %1 box", "%1 was deleted. It is made again the next time its application starts.", name) : i18nc("@info %1 box", "%1 was deleted.", name),
            Positive);
    });
}

void BoxesApp::setBoxTitle(const QString &title)
{
    if (!ready()) {
        return;
    }
    const QString t = title.simplified();
    act({{u"profile"_s, m_current, u"title="_s + t}}, i18nc("@info:progress", "Renaming…"), [this](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info", "The shown name was changed."), Positive);
        } else {
            sayFailure(i18nc("@info", "The shown name was not changed."), last);
        }
    });
}

void BoxesApp::launch(const QString &program, const QStringList &args, const QString &desktopName)
{
    launchProgram(this, program, args, desktopName, [this, program](const QString &error) {
        if (!error.isEmpty()) {
            sayFailure(i18nc("@info %1 program name", "%1 did not start.", program), error);
        }
    });
}

void BoxesApp::openTerminal()
{
    if (!m_current.isEmpty()) {
        launch(u"kdos-box"_s, {u"enter"_s, m_current, u"--window"_s}, u"org.kde.konsole"_s);
    }
}

void BoxesApp::openPermissions()
{
    if (!m_current.isEmpty()) {
        launch(u"systemsettings"_s, {u"kcm_kdos_boxes"_s, u"--args"_s, m_current}, u"systemsettings"_s);
    }
}

void BoxesApp::openDiscover()
{
    launch(u"plasma-discover"_s, {}, u"org.kde.discover"_s);
}

BoxAppsModel *BoxesApp::apps() const
{
    return m_apps;
}

BoxesApp::Load BoxesApp::appsLoad() const
{
    return m_appsLoad;
}

QString BoxesApp::appsError() const
{
    return m_appsError;
}

void BoxesApp::loadApps()
{
    if (m_current.isEmpty()) {
        return;
    }
    const int serial = ++m_appsSerial;
    if (m_appsLoad != Loaded) {
        m_appsLoad = Loading;
        Q_EMIT appsChanged();
    }
    m_tool->run(u"kdos-box"_s, {u"apps"_s, m_current, u"--json"_s}, [this, serial](const BoxTool::Result &r) {
        if (serial != m_appsSerial) {
            return;
        }
        bool ok = false;
        const QList<BoxApp> found = BoxAppsModel::parse(r.output, &ok);
        if (r.exitCode == 0 && ok) {
            m_appsLoad = Loaded;
            m_appsError.clear();
            m_apps->setApps(found);
        } else {
            m_appsLoad = LoadFailed;
            m_appsError = r.lastLine.isEmpty() ? i18nc("@info", "The box gave no answer.") : r.lastLine;
            m_apps->setApps({});
        }
        Q_EMIT appsChanged();
        Q_EMIT appsSettled();
        /* Asking a stopped box starts it. */
        m_listing->refresh();
    });
}

void BoxesApp::setInMenu(const QString &app, bool on)
{
    if (!ready()) {
        Q_EMIT appsSettled();
        return;
    }
    const QString box = m_current;
    act({{on ? u"export"_s : u"unexport"_s, m_current, app}},
        on ? i18nc("@info:progress", "Adding to the menu…") : i18nc("@info:progress", "Taking out of the menu…"),
        [this, on, box, app](int code, const QString &last) {
            if (code != 0) {
                sayFailure(on ? i18nc("@info", "The application was not added to the menu.") : i18nc("@info", "The application was not taken out of the menu."), last);
            }
            if (box == m_current) {
                if (code == 0) {
                    m_apps->setExported(app, on);
                }
                Q_EMIT appsSettled();
                loadApps();
            }
        });
}

bool BoxesApp::isInstalling() const
{
    return m_installing;
}

bool BoxesApp::isInstallingHere() const
{
    return m_installing && m_installBox == m_current;
}

QString BoxesApp::installLog() const
{
    return m_installBox == m_current ? m_installLog : QString();
}

QString BoxesApp::packagesNote() const
{
    if (m_row.value(u"lane"_s).toString() == "store"_L1) {
        return i18nc("@info", "This box belongs to an installed application. What is installed here is lost when the application is updated or removed.");
    }
    return QString();
}

QString BoxesApp::packagesProblem(const QString &text) const
{
    /* kdos-box's package_ok(): what a manager reads as a name, and never as
     * an option, a path or a removal. */
    static const QRegularExpression name(u"^[A-Za-z0-9][A-Za-z0-9+._:@=~-]*$"_s);
    for (const QString &p : packageNames(text)) {
        if (!name.match(p).hasMatch() || p.endsWith(u'-') || p.size() > 200) {
            return i18nc("@info %1 what was typed", "“%1” is not a package name.", p);
        }
    }
    return QString();
}

void BoxesApp::install(const QString &packages)
{
    const QStringList names = packageNames(packages);
    if (names.isEmpty() || !packagesProblem(packages).isEmpty() || !ready()) {
        return;
    }
    const QString name = shown();
    const QString box = m_current;
    m_installLog.clear();
    m_installBox = box;
    m_installing = true;
    Q_EMIT installChanged();
    act({QStringList{u"install"_s, box} + names}, i18nc("@info:progress", "Installing packages in %1…", name), [this, name, box](int code, const QString &last) {
        m_installing = false;
        Q_EMIT installChanged();
        if (code == 0) {
            const QString text = i18nc("@info %1 box", "The packages are installed in %1. Applications among them can be added to the menu.", name);
            say(text, Positive);
            Q_EMIT workEnded(u"packagesInstalled"_s, i18nc("@title:window notification", "Packages Installed"), text, box);
            if (box == m_current && m_appsLoad != NotAsked) {
                loadApps();
            }
            return;
        }
        const QString what = i18nc("@info %1 box", "The packages were not installed in %1.", name);
        sayFailure(what, last);
        Q_EMIT workEnded(u"packagesFailed"_s, i18nc("@title:window notification", "Packages Not Installed"), what + u' ' + last, box);
    });
}

QVariantList BoxesApp::snapshots() const
{
    return m_snapshots;
}

BoxesApp::Load BoxesApp::snapshotsLoad() const
{
    return m_snapshotsLoad;
}

QString BoxesApp::snapshotsError() const
{
    return m_snapshotsError;
}

QString BoxesApp::snapshotsNote() const
{
    if (m_row.isEmpty() || m_row.value(u"lane"_s).toString() == "pack"_L1) {
        return QString();
    }
    return i18nc("@info", "Only a box made from a pack has snapshots. What this box writes stays inside its container, where there is no separate layer to copy.");
}

QVariantList BoxesApp::parseSnapshots(const QString &output, bool *ok)
{
    *ok = false;
    QVariantList out;
    for (const QString &line : output.split(u'\n', Qt::SkipEmptyParts)) {
        const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
        if (!doc.isArray()) {
            continue;
        }
        *ok = true;
        QList<QJsonObject> rows;
        for (const QJsonValue &v : doc.array()) {
            rows << v.toObject();
        }
        std::stable_sort(rows.begin(), rows.end(), [](const QJsonObject &a, const QJsonObject &b) {
            return a.value("time"_L1).toDouble() > b.value("time"_L1).toDouble();
        });
        for (const QJsonObject &o : std::as_const(rows)) {
            const qint64 time = qint64(o.value("time"_L1).toDouble());
            out << QVariantMap{{u"tag"_s, o.value("tag"_L1).toString()},
                               {u"when"_s, time > 0 ? QLocale().toString(QDateTime::fromSecsSinceEpoch(time), QLocale::ShortFormat) : QString()},
                               {u"size"_s, KFormat().formatByteSize(o.value("bytes"_L1).toDouble(), 1, KFormat::IECBinaryDialect)}};
        }
        break;
    }
    return out;
}

void BoxesApp::loadSnapshots()
{
    if (m_current.isEmpty() || !snapshotsNote().isEmpty()) {
        return;
    }
    const int serial = ++m_snapshotsSerial;
    if (m_snapshotsLoad != Loaded) {
        m_snapshotsLoad = Loading;
        Q_EMIT snapshotsChanged();
    }
    m_tool->run(u"kdos-box"_s, {u"snapshots"_s, m_current, u"--json"_s}, [this, serial](const BoxTool::Result &r) {
        if (serial != m_snapshotsSerial) {
            return;
        }
        bool ok = false;
        m_snapshots = parseSnapshots(r.output, &ok);
        ok = ok && r.exitCode == 0;
        m_snapshotsLoad = ok ? Loaded : LoadFailed;
        m_snapshotsError = ok ? QString() : r.lastLine;
        Q_EMIT snapshotsChanged();
    });
}

QString BoxesApp::tagProblem(const QString &tag) const
{
    /* A snapshot's tag follows the rule of a box's name. */
    return tag.isEmpty() || BoxTool::isValidBoxName(tag) ? QString()
                                                        : i18nc("@info", "Use 1 to 63 letters, digits, dots, dashes and underscores, starting with a letter or a digit.");
}

void BoxesApp::takeSnapshot(const QString &tag)
{
    if (!tagProblem(tag).isEmpty() || !ready()) {
        return;
    }
    QStringList args{u"snapshot"_s, m_current};
    if (!tag.isEmpty()) {
        args << tag;
    }
    act({args}, i18nc("@info:progress", "Taking a snapshot…"), [this](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info", "The snapshot was taken."), Positive);
        } else {
            sayFailure(i18nc("@info", "No snapshot was taken."), last);
        }
        loadSnapshots();
    });
}

void BoxesApp::rollBack(const QString &tag)
{
    if (!ready()) {
        return;
    }
    const QString name = shown();
    QList<QStringList> steps;
    if (m_row.value(u"running"_s).toBool()) {
        steps << QStringList{u"stop"_s, m_current};
    }
    steps << QStringList{u"rollback"_s, m_current, tag};
    act(steps, i18nc("@info:progress", "Rolling %1 back…", name), [this, name, tag](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info %1 box, %2 snapshot", "%1 is as it was in the snapshot %2, and stopped.", name, tag), Positive);
        } else {
            sayFailure(i18nc("@info %1 box", "%1 was not rolled back.", name), last);
        }
        loadSnapshots();
    });
}

void BoxesApp::deleteSnapshot(const QString &tag)
{
    if (!ready()) {
        return;
    }
    act({{u"snapshot-remove"_s, m_current, tag}}, i18nc("@info:progress", "Deleting the snapshot…"), [this, tag](int code, const QString &last) {
        if (code == 0) {
            say(i18nc("@info %1 snapshot", "The snapshot %1 was deleted.", tag), Positive);
        } else {
            sayFailure(i18nc("@info %1 snapshot", "The snapshot %1 was not deleted.", tag), last);
        }
        loadSnapshots();
    });
}

}
