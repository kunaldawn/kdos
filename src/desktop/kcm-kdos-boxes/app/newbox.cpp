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

#include "newbox.h"

#include "boxlistmodel.h"
#include "boxprofile.h"
#include "boxtool.h"

#include <KFormat>
#include <KLocalizedString>

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInformation>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStorageInfo>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{
QVariantList entries(const QVariantMap &bases, const QString &key)
{
    return bases.value(key).toList();
}

QString profilePath(const QString &box)
{
    return boxProfileDir() + u'/' + box + u".conf"_s;
}

/* Where kdos-box keeps what a box writes: profile_home() in box.c. */
QString dataPath(const QString &box)
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/kdos/boxes/"_s + box;
}

/* A distribution and another box's image share the session; a pack and a
 * store image have a runtime directory of their own. */
bool sharesSession(const QString &base)
{
    return base.startsWith("image:"_L1) && !base.startsWith("image:kdos/"_L1);
}

/* kdos-box's rule in the letters a name is made of. */
QString asName(const QString &text)
{
    static const QRegularExpression other(u"[^A-Za-z0-9._-]+"_s);
    static const QRegularExpression lead(u"^[._-]+"_s);
    QString s = text;
    s.replace(other, u"-"_s);
    s.remove(lead);
    s.truncate(56); /* room for a number after it */
    while (s.endsWith(u'-') || s.endsWith(u'.')) {
        s.chop(1);
    }
    return s;
}
}

NewBox::NewBox(BoxListModel *list, QObject *parent)
    : QObject(parent)
    , m_list(list)
    , m_tool(new BoxTool(this))
    , m_settings(new BoxProfile(this))
    , m_job(new CreateJob(this))
{
    /* Without a backend nothing is known of the network, and the download's
     * own error is the message. Any reachability but Online means no
     * registry: a network with no route out, or NetworkManager switched off,
     * which Qt reports as Unknown. */
    m_online = [] {
        const QNetworkInformation *net = QNetworkInformation::instance();
        return !net || net->reachability() == QNetworkInformation::Reachability::Online;
    };
    if (QNetworkInformation::loadDefaultBackend()) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged, this, &NewBox::retryOnline);
    }
    connect(m_settings->values(), &QQmlPropertyMap::valueChanged, this, [this] {
        forgetCheck();
        Q_EMIT settingsChanged();
    });
    connect(m_settings, &BoxProfile::loaded, this, &NewBox::settingsChanged);
    /* A box that appears or goes changes which names are free. */
    connect(m_list, &BoxListModel::refreshed, this, [this] {
        if (!m_nameTyped) {
            suggestName();
        }
        Q_EMIT nameChanged();
    });
    connect(m_job, &CreateJob::finished, this, [this] {
        m_list->refresh();
    });
}

void NewBox::begin()
{
    if (m_job->isActive()) {
        return;
    }
    m_job->reset();
    m_source = Distribution;
    m_distribution.clear();
    m_fromBox.clear();
    m_file.clear();
    m_image.clear();
    m_name.clear();
    m_title.clear();
    m_nameTyped = false;
    m_settingsFrom.clear();
    m_settings->startNew(QString());
    forgetCheck();
    Q_EMIT sourceChanged();
    Q_EMIT nameChanged();
    loadBases();
}

QVariantMap NewBox::parseBases(const QString &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json.toUtf8()).object();
    QVariantMap out;
    QVariantList distributions;
    for (const QJsonValue &v : o.value("distributions"_L1).toArray()) {
        const QJsonObject d = v.toObject();
        const QString base = d.value("base"_L1).toString();
        if (base.isEmpty()) {
            continue;
        }
        const qint64 bytes = qint64(d.value("bytes"_L1).toDouble());
        const bool present = d.value("present"_L1).toBool();
        distributions << QVariantMap{
            {u"id"_s, d.value("id"_L1).toString()},
            {u"title"_s, d.value("title"_L1).toString()},
            {u"base"_s, base},
            {u"present"_s, present},
            {u"size"_s,
             present         ? i18nc("@info a distribution's image", "Already downloaded")
                 : bytes > 0 ? i18nc("@info %1 a size", "%1 to download", KFormat().formatByteSize(double(bytes), 0, KFormat::IECBinaryDialect))
                             : QString()},
        };
    }
    QVariantList boxes;
    QVariantList whole;
    for (const QJsonValue &v : o.value("boxes"_L1).toArray()) {
        const QJsonObject b = v.toObject();
        const QString name = b.value("name"_L1).toString();
        if (!BoxTool::isValidBoxName(name)) {
            continue;
        }
        const QString title = b.value("title"_L1).toString().simplified();
        const QVariantMap entry{{u"name"_s, name},
                                {u"title"_s, title.isEmpty() ? name : i18nc("@item:inlistbox %1 shown name, %2 box name", "%1 (%2)", title, name)},
                                {u"base"_s, b.value("base"_L1).toString()}};
        boxes << entry;
        if (b.value("clone"_L1).toString() == "full"_L1) {
            whole << entry;
        }
    }
    out.insert(u"distributions"_s, distributions);
    out.insert(u"boxes"_s, boxes);
    out.insert(u"wholeBoxes"_s, whole);
    return out;
}

void NewBox::loadBases()
{
    m_tool->run(u"kdos-box"_s, {u"bases"_s, u"--json"_s}, [this](const BoxTool::Result &r) {
        /* The document is one line, whole even when podman failed; the
         * sentence about that is on stderr, merged around it. */
        QString document;
        QStringList said;
        for (const QString &line : r.output.split(u'\n', Qt::SkipEmptyParts)) {
            if (line.startsWith(u'{')) {
                document = line;
            } else {
                said << line.trimmed();
            }
        }
        m_bases = parseBases(document);
        m_loaded = true;
        m_basesError = r.exitCode == 0 ? QString()
            : said.isEmpty()           ? i18nc("@info", "kdos-box could not say what a box can be made from.")
                                       : said.last();
        if (m_source == Distribution && m_distribution.isEmpty() && !distributions().isEmpty()) {
            m_distribution = distributions().constFirst().toMap().value(u"id"_s).toString();
        }
        Q_EMIT basesChanged();
        sourceEdited();
    });
}

bool NewBox::isLoaded() const
{
    return m_loaded;
}

QString NewBox::basesError() const
{
    return m_basesError;
}

QVariantList NewBox::distributions() const
{
    return entries(m_bases, u"distributions"_s);
}

QVariantList NewBox::boxes() const
{
    return entries(m_bases, u"boxes"_s);
}

QVariantList NewBox::wholeBoxes() const
{
    return entries(m_bases, u"wholeBoxes"_s);
}

NewBox::Source NewBox::source() const
{
    return m_source;
}

void NewBox::setSource(Source source)
{
    if (source == m_source) {
        return;
    }
    m_source = source;
    /* A box that can be used for its software may have no whole copy. */
    const QVariantList offered = source == Clone ? wholeBoxes() : boxes();
    bool there = false;
    for (const QVariant &v : offered) {
        there = there || v.toMap().value(u"name"_s).toString() == m_fromBox;
    }
    if (!there) {
        m_fromBox = offered.isEmpty() ? QString() : offered.constFirst().toMap().value(u"name"_s).toString();
    }
    sourceEdited();
}

QString NewBox::distribution() const
{
    return m_distribution;
}

void NewBox::setDistribution(const QString &id)
{
    if (id != m_distribution) {
        m_distribution = id;
        sourceEdited();
    }
}

QString NewBox::fromBox() const
{
    return m_fromBox;
}

void NewBox::setFromBox(const QString &box)
{
    if (box != m_fromBox) {
        m_fromBox = box;
        sourceEdited();
    }
}

QString NewBox::file() const
{
    return m_file;
}

void NewBox::chooseFile(const QUrl &file)
{
    m_file = file.isLocalFile() ? file.toLocalFile() : QString();
    m_source = File;
    sourceEdited();
}

QString NewBox::image() const
{
    return m_image;
}

void NewBox::setImage(const QString &reference)
{
    const QString r = reference.trimmed();
    if (r != m_image) {
        m_image = r;
        sourceEdited();
    }
}

QString NewBox::baseOf(const QString &box) const
{
    for (const QVariant &v : boxes()) {
        if (v.toMap().value(u"name"_s).toString() == box) {
            return v.toMap().value(u"base"_s).toString();
        }
    }
    return QString();
}

void NewBox::sourceEdited()
{
    /* A copy starts at the settings of the box it copies; anything else at
     * a new box's. */
    const QString from = m_source == Clone ? m_fromBox : QString();
    if (from != m_settingsFrom) {
        m_settingsFrom = from;
        if (from.isEmpty()) {
            m_settings->startNew(QString());
        } else {
            m_settings->loadFile(from);
        }
    }
    if (!m_nameTyped) {
        suggestName();
    }
    forgetCheck();
    Q_EMIT sourceChanged();
    Q_EMIT nameChanged();
}

QString NewBox::imageProblem(const QString &reference)
{
    /* podman's own short names ask a terminal which registry is meant, and
     * there is none here. */
    static const QRegularExpression whole(u"^[a-z0-9]([a-z0-9.-]*[a-z0-9])?(:[0-9]+)?(/[a-z0-9]+([._-]+[a-z0-9]+)*)+(:[A-Za-z0-9_][A-Za-z0-9_.-]{0,127})?(@sha256:[0-9a-f]{64})?$"_s);
    if (reference.isEmpty()) {
        return QString();
    }
    const QString host = reference.section(u'/', 0, 0);
    if (!whole.match(reference).hasMatch() || !(host.contains(u'.') || host.contains(u':') || host == "localhost"_L1)) {
        return i18nc("@info", "Write the whole reference, with its registry, as in docker.io/library/debian:13.");
    }
    return QString();
}

bool NewBox::sourceReady() const
{
    switch (m_source) {
    case Distribution:
        return !m_distribution.isEmpty();
    case Software:
    case Clone:
        return !m_fromBox.isEmpty();
    case File:
        return !m_file.isEmpty() && sourceProblem().isEmpty();
    case Image:
        return !m_image.isEmpty() && sourceProblem().isEmpty();
    }
    return false;
}

QString NewBox::sourceProblem() const
{
    if (m_source == Image) {
        return imageProblem(m_image);
    }
    if (m_source == File && !m_file.isEmpty()) {
        const QFileInfo f(m_file);
        if (!f.isFile() || !f.isReadable()) {
            return i18nc("@info", "That file cannot be read.");
        }
        if (!m_file.endsWith(".kpack"_L1, Qt::CaseInsensitive)) {
            return i18nc("@info", "That is not a .kpack file.");
        }
    }
    return QString();
}

QString NewBox::sourceText() const
{
    switch (m_source) {
    case Distribution:
        for (const QVariant &v : distributions()) {
            if (v.toMap().value(u"id"_s).toString() == m_distribution) {
                return v.toMap().value(u"title"_s).toString();
            }
        }
        return m_distribution;
    case Software:
        return i18nc("@info %1 box", "The software of %1, with nothing written in it", m_fromBox);
    case Clone:
        return i18nc("@info %1 box", "A full copy of %1", m_fromBox);
    case File:
        return QFileInfo(m_file).fileName();
    case Image:
        return m_image;
    }
    return QString();
}

bool NewBox::isDevelopment() const
{
    switch (m_source) {
    case Distribution:
        return true;
    case Image:
        return !m_image.startsWith("localhost/kdos/"_L1);
    case Software:
    case Clone:
        return sharesSession(baseOf(m_fromBox));
    case File:
        return false;
    }
    return false;
}

void NewBox::suggestName()
{
    QString want;
    switch (m_source) {
    case Distribution:
        want = m_distribution;
        break;
    case Software:
    case Clone:
        want = m_fromBox.isEmpty() ? QString() : m_fromBox + u"-copy"_s;
        break;
    case File:
        want = QFileInfo(m_file).completeBaseName();
        break;
    case Image:
        want = m_image.section(u'/', -1).section(u'@', 0, 0).section(u':', 0, 0);
        break;
    }
    want = asName(want);
    if (want.isEmpty()) {
        m_name.clear();
        return;
    }
    QString name = want;
    for (int i = 2; i < 100 && (m_list->row(name) || QFileInfo::exists(profilePath(name)) || QFileInfo::exists(dataPath(name))); ++i) {
        name = want + u'-' + QString::number(i);
    }
    m_name = name;
}

QString NewBox::name() const
{
    return m_name;
}

void NewBox::setName(const QString &name)
{
    if (name == m_name) {
        return;
    }
    m_name = name;
    m_nameTyped = true;
    forgetCheck();
    Q_EMIT nameChanged();
}

QString NewBox::title() const
{
    return m_title;
}

void NewBox::setTitle(const QString &title)
{
    if (title == m_title) {
        return;
    }
    m_title = title;
    forgetCheck();
    Q_EMIT nameChanged();
}

QString NewBox::titleProblem() const
{
    /* kdos-box's rule: one line of at most 80 bytes. */
    return m_title.trimmed().toUtf8().size() > 80 ? i18nc("@info", "That is too long to show.") : QString();
}

bool NewBox::nameKept() const
{
    if (!BoxTool::isValidBoxName(m_name)) {
        return false;
    }
    const BoxRow *row = m_list->row(m_name);
    return !(row && row->hasContainer()) && QFileInfo::exists(profilePath(m_name));
}

bool NewBox::nameHasData() const
{
    return BoxTool::isValidBoxName(m_name) && !m_list->row(m_name) && !nameKept() && !QDir(dataPath(m_name)).isEmpty();
}

QString NewBox::nameProblem() const
{
    if (m_name.isEmpty()) {
        return QString();
    }
    if (!BoxTool::isValidBoxName(m_name)) {
        return i18nc("@info", "Use 1 to 63 letters, digits, dots, dashes and underscores, starting with a letter or a digit.");
    }
    const BoxRow *row = m_list->row(m_name);
    if (row && row->hasContainer()) {
        return i18nc("@info %1 box", "There is a box named %1 already.", m_name);
    }
    if (nameHasData() && m_source == Clone) {
        return i18nc("@info %1 box", "A deleted box named %1 left files behind, and a copy cannot be mixed with them. Choose another name.", m_name);
    }
    return QString();
}

bool NewBox::nameReady() const
{
    return !m_name.isEmpty() && nameProblem().isEmpty() && titleProblem().isEmpty() && !nameKept();
}

QQmlPropertyMap *NewBox::values() const
{
    return m_settings->values();
}

QObject *NewBox::settings() const
{
    return m_settings;
}

QStringList NewBox::reachText() const
{
    const QQmlPropertyMap *v = m_settings->values();
    const auto is = [v](const QString &key, QLatin1StringView value) {
        return v->value(key).toString() == value;
    };
    QStringList out;
    out << (is(u"home"_s, "private"_L1) ? i18nc("@info what a box may reach", "A home folder of its own, not yours")
                                        : i18nc("@info what a box may reach", "Your home folder, with every file in it"));
    out << (is(u"network"_s, "none"_L1)          ? i18nc("@info what a box may reach", "No network")
                : is(u"network"_s, "private"_L1) ? i18nc("@info what a box may reach", "The internet, through a network of its own")
                                                 : i18nc("@info what a box may reach", "The network, as this computer"));
    out << (is(u"devices"_s, "private"_L1) ? i18nc("@info what a box may reach", "None of this computer's devices")
                                           : i18nc("@info what a box may reach", "This computer's devices"));
    const bool gpu = is(u"gpu"_s, "yes"_L1);
    const bool audio = is(u"audio"_s, "yes"_L1);
    out << (gpu && audio ? i18nc("@info what a box may reach", "The graphics card and sound")
                : gpu    ? i18nc("@info what a box may reach", "The graphics card, and no sound")
                : audio  ? i18nc("@info what a box may reach", "Sound, and no graphics card")
                         : i18nc("@info what a box may reach", "No graphics card and no sound"));
    QStringList limits;
    if (const int mib = v->value(u"memory"_s).toInt(); mib > 0) {
        limits << i18nc("@info %1 a size", "%1 of memory", m_settings->formatMemory(mib));
    }
    if (const int cpus = v->value(u"cpus"_s).toInt(); cpus > 0) {
        limits << m_settings->formatCpus(cpus);
    }
    if (const int pids = v->value(u"pids"_s).toInt(); pids > 0) {
        limits << i18ncp("@info", "%1 process", "%1 processes", pids);
    }
    if (!limits.isEmpty()) {
        out << i18nc("@info %1 a list of limits", "At most %1", limits.join(u", "_s));
    }
    return out;
}

QStringList NewBox::words() const
{
    QStringList w;
    switch (m_source) {
    case Distribution: {
        QString base;
        for (const QVariant &v : distributions()) {
            if (v.toMap().value(u"id"_s).toString() == m_distribution) {
                base = v.toMap().value(u"base"_s).toString();
            }
        }
        w = {u"create"_s, m_name, u"base="_s + base};
        break;
    }
    case Software:
        w = {u"create"_s, m_name, u"base=box:"_s + m_fromBox};
        break;
    case Clone:
        w = {u"clone"_s, m_fromBox, m_name};
        break;
    case File:
        w = {u"import"_s, m_file, u"as"_s, m_name};
        break;
    case Image:
        w = {u"create"_s, m_name, u"base=image:"_s + m_image};
        break;
    }
    if (const QString t = m_title.simplified(); !t.isEmpty()) {
        w << u"title="_s + t;
    }
    return w + m_settings->changedArguments();
}

void NewBox::forgetCheck()
{
    ++m_checkSerial;
    m_checking = m_checked = m_pull = false;
    m_bytes = 0;
    m_checkProblem.clear();
    Q_EMIT checkChanged();
}

void NewBox::check()
{
    forgetCheck();
    if (!sourceReady() || !nameReady()) {
        return;
    }
    if (m_source == File) {
        m_checked = true;
        Q_EMIT checkChanged();
        return;
    }
    m_checking = true;
    Q_EMIT checkChanged();
    const int serial = m_checkSerial;
    const QString box = m_name;
    m_tool->run(u"kdos-box"_s, words() + QStringList{u"--dry-run"_s, u"--progress=json"_s}, [this, serial, box](const BoxTool::Result &r) {
        if (serial != m_checkSerial) {
            return;
        }
        m_checking = false;
        QString code = u"failed"_s;
        QString text = r.lastLine;
        for (const QString &line : r.output.split(u'\n', Qt::SkipEmptyParts)) {
            const QJsonObject o = QJsonDocument::fromJson(line.toUtf8()).object();
            if (o.value("stage"_L1).toString() == "checked"_L1) {
                m_checked = r.exitCode == 0;
                m_pull = o.value("pull"_L1).toBool();
                m_bytes = qint64(o.value("bytes"_L1).toDouble());
            } else if (o.contains("error"_L1)) {
                code = o.value("error"_L1).toString();
                text = o.value("text"_L1).toString();
            }
        }
        if (!m_checked) {
            const CreateProblem p = CreateJob::problemFor(code, box, false);
            m_checkProblem = {{u"title"_s, p.title}, {u"text"_s, p.text}, {u"detail"_s, text}, {u"action"_s, p.action}, {u"actionText"_s, p.actionText}};
        }
        Q_EMIT checkChanged();
    });
}

bool NewBox::isChecking() const
{
    return m_checking;
}

bool NewBox::isChecked() const
{
    return m_checked;
}

bool NewBox::pull() const
{
    return m_pull;
}

QString NewBox::downloadText() const
{
    if (!m_checked) {
        return QString();
    }
    if (!m_pull) {
        return i18nc("@info", "Nothing: it is on this computer already");
    }
    return m_bytes > 0 ? KFormat().formatByteSize(double(m_bytes), 0, KFormat::IECBinaryDialect) : i18nc("@info", "Its size is not known before it is fetched");
}

QString NewBox::freeText() const
{
    const QStorageInfo home(QDir::homePath());
    return home.isValid() ? KFormat().formatByteSize(double(home.bytesAvailable()), 0, KFormat::IECBinaryDialect) : QString();
}

QVariantMap NewBox::checkProblem() const
{
    return m_checkProblem;
}

bool NewBox::isOnline() const
{
    return m_online();
}

void NewBox::setOnlineProbe(std::function<bool()> probe)
{
    m_online = std::move(probe);
    retryOnline();
}

void NewBox::retryOnline()
{
    Q_EMIT onlineChanged();
    Q_EMIT checkChanged();
}

bool NewBox::canCreate() const
{
    return m_checked && (!m_pull || isOnline());
}

CreateJob *NewBox::job() const
{
    return m_job;
}

QStringList NewBox::plannedStages() const
{
    QStringList s;
    if (m_pull) {
        s << u"pull"_s;
    }
    s << u"create"_s;
    if (m_source == Clone) {
        s << u"copy"_s;
    }
    return s << u"setup"_s;
}

void NewBox::run(const QStringList &args, const QStringList &stages)
{
    m_hadProfile = QFileInfo::exists(profilePath(m_name));
    m_hadData = QFileInfo::exists(dataPath(m_name));
    m_removeProblem.clear();
    Q_EMIT removingChanged();
    m_lastArgs = args + QStringList{u"--wait"_s, u"--progress=json"_s};
    m_lastStages = stages;
    m_job->start(m_name, m_lastArgs, stages);
}

void NewBox::retry()
{
    if (!m_lastArgs.isEmpty() && !m_job->isActive()) {
        m_job->start(m_name, m_lastArgs, m_lastStages);
    }
}

bool NewBox::isRemoving() const
{
    return m_removing;
}

QString NewBox::removeProblem() const
{
    return m_removeProblem;
}

void NewBox::create()
{
    if (!canCreate() || m_job->isActive()) {
        return;
    }
    run(words(), plannedStages());
}

void NewBox::createKept()
{
    if (!nameKept() || m_job->isActive()) {
        return;
    }
    run({u"create"_s, m_name}, {u"create"_s, u"setup"_s});
}

void NewBox::removeLeft()
{
    if (!m_job->leftBox() || m_removing) {
        return;
    }
    m_removing = true;
    m_removeProblem.clear();
    Q_EMIT removingChanged();
    QStringList args{u"remove"_s, m_job->box(), u"--force"_s};
    if (!m_hadProfile) {
        args << u"--purge"_s;
        if (!m_hadData) {
            args << u"--data"_s;
        }
    }
    m_tool->run(
        u"kdos-box"_s,
        args,
        [this](const BoxTool::Result &r) {
            if (r.exitCode == 0) {
                /* The summary comes back with the job's end and checks the
                 * name at once, so the listing has to have let it go. One
                 * begun before the removal still names the box; the one
                 * after it is the second. */
                auto *wait = new QObject(this);
                connect(m_list, &BoxListModel::refreshed, wait, [this, wait, seen = 0]() mutable {
                    const BoxRow *row = m_list->row(m_job->box());
                    if (row && row->hasContainer() && ++seen < 2) {
                        return;
                    }
                    wait->deleteLater();
                    disconnect(m_list, nullptr, wait, nullptr);
                    m_removing = false;
                    Q_EMIT removingChanged();
                    forgetCheck();
                    m_job->reset();
                });
                m_list->refresh();
                return;
            }
            m_removing = false;
            m_removeProblem = r.lastLine.isEmpty() ? i18nc("@info", "The box was not removed.") : i18nc("@info %1 error", "The box was not removed: %1", r.lastLine);
            Q_EMIT removingChanged();
            m_list->refresh();
        },
        BoxTool::Kind::Act);
}

}
