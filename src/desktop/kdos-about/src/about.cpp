/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   about — see about.h
 */

#include "about.h"

#include <KFormat>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KIO/OpenUrlJob>
#include <KLocalizedString>
#include <KService>

#include <QClipboard>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QProcess>
#include <QStringDecoder>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Kdos
{

/* A licence text longer than this is cut, and says so: the longest shipped
 * one is half a megabyte, and a window must not stop on a file that grew. */
static constexpr qint64 MAX_TEXT = 4 * 1024 * 1024;

static QString slotLetter(const QJsonObject &o, QLatin1StringView key)
{
    return o[key].toString().toUpper();
}

QList<Fact> facts(const QJsonObject &o)
{
    QList<Fact> out;
    const auto text = [&o](QLatin1StringView key) {
        return o[key].toString();
    };
    const auto add = [&out](const QString &label, const QString &value, const QString &english) {
        if (!value.isEmpty()) {
            out << Fact{label, value, english + ": "_L1 + value};
        }
    };

    add(i18nc("@label", "Edition"), text("edition"_L1), u"Edition"_s);
    add(i18nc("@label", "Version"), text("version"_L1), u"Version"_s);

    const QString build = text("build"_L1);
    const QString date = text("build_date"_L1);
    QString stamp = build + date;
    if (!build.isEmpty() && !date.isEmpty()) {
        stamp = build + " ("_L1 + date + u')';
    }
    add(i18nc("@label", "Build"), stamp, u"Build"_s);

    const QString slot = slotLetter(o, "slot"_L1);
    const QString state = text("slot_state"_L1);
    if (o["live"_L1].toBool()) {
        out << Fact{i18nc("@label", "System slot"), i18nc("@info", "None: this is the live medium"), u"System slot: none, the live medium"_s};
    } else if (state == "single"_L1) {
        out << Fact{i18nc("@label", "System slot"), i18nc("@info", "One root, no second slot"), u"System slot: one root"_s};
    } else if (!slot.isEmpty()) {
        QString value = slot;
        if (state == "confirmed"_L1) {
            value = i18nc("@info %1 is a slot, A or B", "%1, confirmed", slot);
        } else if (state == "trial"_L1) {
            value = i18nc("@info %1 is a slot, A or B", "%1, on trial", slot);
        }
        out << Fact{i18nc("@label", "System slot"), value, "System slot: "_L1 + slot + (state.isEmpty() ? QString() : ", "_L1 + state)};
    }
    const QString other = slotLetter(o, "previous_slot"_L1);
    if (!other.isEmpty()) {
        const QString version = text("previous_version"_L1);
        add(i18nc("@label the slot that is not running", "Other slot"), version.isEmpty() ? other : other + ", "_L1 + version, u"Other slot"_s);
    }

    add(i18nc("@label", "Linux kernel"), text("kernel"_L1), u"Linux kernel"_s);
    const QString musl = text("musl"_L1);
    add(i18nc("@label", "C library"), musl.isEmpty() ? QString() : "musl "_L1 + musl, u"C library"_s);
    add(i18nc("@label", "KDE Plasma"), text("plasma"_L1), u"KDE Plasma"_s);
    add(i18nc("@label", "Processor"), text("cpu"_L1), u"Processor"_s);
    const double memory = o["memory"_L1].toDouble();
    if (memory > 0) {
        out << Fact{i18nc("@label", "Memory"),
                    KFormat().formatByteSize(memory),
                    "Memory: "_L1 + QString::number(memory / (1024.0 * 1024.0 * 1024.0), 'f', 1) + " GiB"_L1};
    }
    return out;
}

static QString systemTitle(const QJsonObject &o)
{
    const QString name = o["name"_L1].toString();
    const QString version = o["version"_L1].toString();
    /* The heading names the release; the build after the `+` is the Version
     * and Build rows'. */
    const QString title = (name.isEmpty() ? u"KDOS"_s : name) + u' ' + version.section(u'+', 0, 0);
    return title.trimmed();
}

QString detailsText(const QJsonObject &o)
{
    QStringList lines{systemTitle(o)};
    const QList<Fact> all = facts(o);
    for (const Fact &f : all) {
        lines << f.english;
    }
    /* Not on the page: they are the person's choice, and a bug report is
     * asked for them. */
    for (const auto &[key, label] : {std::pair{"session"_L1, "Session"_L1}, std::pair{"accent"_L1, "Accent"_L1}}) {
        if (const QString v = o[key].toString(); !v.isEmpty()) {
            lines << label + ": "_L1 + v;
        }
    }
    return lines.join(u'\n') + u'\n';
}

QList<Credit> parseCredits(const QByteArray &tsv)
{
    QList<Credit> out;
    const QStringList lines = QString::fromUtf8(tsv).split(u'\n');
    for (const QString &line : lines) {
        if (line.startsWith(u'#')) {
            continue;
        }
        const QStringList f = line.split(u'\t');
        if (f.size() >= 4 && !f[0].isEmpty() && !f[1].isEmpty()) {
            out << Credit{f[0], f[1], f[2], f[3]};
        }
    }
    return out;
}

/* The real path of `path` when it is under the real path of `root`, and empty
 * otherwise: every link on the way is followed before the comparison. */
static QString confined(const QString &root, const QString &path)
{
    const QString top = QFileInfo(root).canonicalFilePath();
    const QString real = QFileInfo(path).canonicalFilePath();
    return !top.isEmpty() && real.startsWith(top + u'/') ? real : QString();
}

static QString packageDir(const QString &root, const QString &package)
{
    /* One component: a name with a slash, or `.` or `..`, is no package. */
    if (package.isEmpty() || package.contains(u'/') || package.startsWith(u'.')) {
        return {};
    }
    return confined(root, root + u'/' + package);
}

QStringList licenceFiles(const QString &root, const QString &package)
{
    QStringList out;
    const QString dir = packageDir(root, package);
    if (dir.isEmpty()) {
        return out;
    }
    QDirIterator it(dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        if (!confined(root, path).isEmpty()) {
            out << path.mid(dir.size() + 1);
        }
    }
    out.sort(Qt::CaseInsensitive);
    return out;
}

QString licenceText(const QString &root, const QString &package, const QString &file)
{
    /* Only a name the listing gives: the same rule decides both. */
    if (!licenceFiles(root, package).contains(file)) {
        return {};
    }
    QFile f(confined(root, packageDir(root, package) + u'/' + file));
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray bytes = f.read(MAX_TEXT);
    QStringDecoder utf8(QStringDecoder::Utf8);
    QString text = utf8.decode(bytes);
    if (utf8.hasError()) {
        text = QString::fromLatin1(bytes);
    }
    if (!f.atEnd()) {
        text += u"\n\n"_s + i18nc("@info the end of a licence text", "The rest of this file is not shown.") + u'\n';
    }
    return text;
}

About::About(QObject *parent)
    : QObject(parent)
    , m_versionCommand{u"kdos"_s, u"version"_s, u"--json"_s}
    , m_packagesCommand{u"kpkg"_s, u"list"_s, u"--json"_s, u"--long"_s}
    , m_licences(u"/usr/share/licenses"_s)
    , m_credits(u"/usr/share/kdos/credits.tsv"_s)
{
}

void About::setCommands(const QStringList &version, const QStringList &packages)
{
    m_versionCommand = version;
    m_packagesCommand = packages;
}

void About::setPaths(const QString &licences, const QString &credits)
{
    m_licences = licences;
    m_credits = credits;
}

QStringList About::pages()
{
    return {u"overview"_s, u"licences"_s, u"credits"_s};
}

void About::run(const QStringList &command, const Done &done)
{
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [p, done](int code, QProcess::ExitStatus status) {
        p->deleteLater();
        done(status == QProcess::NormalExit && code == 0, p->readAllStandardOutput(), QString::fromUtf8(p->readAllStandardError()).trimmed());
    });
    connect(p, &QProcess::errorOccurred, this, [p, done](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            p->deleteLater();
            done(false, {}, p->errorString());
        }
    });
    p->start(command.value(0), command.mid(1), QIODevice::ReadOnly);
}

void About::load()
{
    run(m_versionCommand, [this](bool ok, const QByteArray &out, const QString &err) {
        m_system = QJsonDocument::fromJson(out).object();
        if (!ok || m_system.isEmpty()) {
            setProblem(err.isEmpty() ? i18nc("@info", "This system did not say what it is.")
                                     : i18nc("@info %1 is an error message", "This system did not say what it is: %1", err));
        }
        m_loaded = true;
        Q_EMIT systemChanged();
    });
}

void About::loadPackages()
{
    if (m_listing || m_listed) {
        return;
    }
    m_listing = true;
    Q_EMIT listingChanged();
    run(m_packagesCommand, [this](bool ok, const QByteArray &out, const QString &err) {
        QList<Package> all = parsePackages(out);
        m_listed = ok && !all.isEmpty();
        if (!m_listed) {
            setProblem(err.isEmpty() ? i18nc("@info", "The installed packages could not be listed.")
                                     : i18nc("@info %1 is an error message", "The installed packages could not be listed: %1", err));
        }
        all.prepend(Package{u"KDOS"_s, u"kdos"_s, QString(), u"MIT"_s, u"https://kdos.dev/"_s});
        m_packages.setPackages(all);
        m_listing = false;
        Q_EMIT listingChanged();
    });
}

QString About::title() const
{
    return systemTitle(m_system);
}

QVariantList About::factList() const
{
    QVariantList out;
    const QList<Fact> all = facts(m_system);
    for (const Fact &f : all) {
        out << QVariantMap{{u"label"_s, f.label}, {u"value"_s, f.value}};
    }
    return out;
}

QVariantList About::links() const
{
    QVariantList out;
    const auto add = [this, &out](QLatin1StringView key, const QString &text) {
        if (const QString url = m_system[key].toString(); !url.isEmpty()) {
            out << QVariantMap{{u"text"_s, text}, {u"url"_s, url}};
        }
    };
    add("home_url"_L1, i18nc("@action:button", "Website"));
    add("documentation_url"_L1, i18nc("@action:button", "Documentation Online"));
    add("bug_report_url"_L1, i18nc("@action:button", "Report a Bug"));
    return out;
}

bool About::loaded() const
{
    return m_loaded;
}

PackageModel *About::packages()
{
    return &m_packages;
}

bool About::listing() const
{
    return m_listing;
}

QVariantList About::credits() const
{
    QVariantList out;
    QFile f(m_credits);
    if (!f.open(QIODevice::ReadOnly)) {
        return out;
    }
    const QList<Credit> all = parseCredits(f.readAll());
    for (const Credit &c : all) {
        out << QVariantMap{{u"section"_s, c.section}, {u"name"_s, c.name}, {u"part"_s, c.part}, {u"url"_s, c.url}};
    }
    return out;
}

QString About::problem() const
{
    return m_problem;
}

void About::setProblem(const QString &text)
{
    if (text != m_problem) {
        m_problem = text;
        Q_EMIT problemChanged();
    }
}

void About::clearProblem()
{
    setProblem(QString());
}

QStringList About::licenceFiles(const QString &package) const
{
    return Kdos::licenceFiles(m_licences, package);
}

QString About::licenceText(const QString &package, const QString &file) const
{
    return Kdos::licenceText(m_licences, package, file);
}

void About::copyDetails()
{
    QGuiApplication::clipboard()->setText(detailsText(m_system));
    Q_EMIT copied();
}

void About::open(const QString &what)
{
    KJob *job = nullptr;
    const auto settings = [this](const QString &page) {
        auto *j = new KIO::CommandLauncherJob(u"systemsettings"_s, {page}, this);
        j->setDesktopName(u"systemsettings"_s);
        return j;
    };
    if (what == "system"_L1) {
        job = settings(u"kcm_about-distro"_s);
    } else if (what == "health"_L1) {
        job = settings(u"kcm_kdos_health"_s);
    } else if (what == "versions"_L1) {
        job = settings(u"kcm_kdos_system"_s);
    } else if (what == "notes"_L1) {
        const KService::Ptr service = KService::serviceByDesktopName(u"io.kdos.releasenotes"_s);
        if (!service) {
            setProblem(i18nc("@info", "The release notes are not installed on this machine."));
            return;
        }
        job = new KIO::ApplicationLauncherJob(service, this);
    } else if (what == "book"_L1) {
        const QString book = u"/usr/share/doc/kdos/index.html"_s;
        job = new KIO::OpenUrlJob(QFileInfo::exists(book) ? QUrl::fromLocalFile(book) : QUrl(m_system["documentation_url"_L1].toString()), this);
    } else {
        return;
    }
    connect(job, &KJob::result, this, [this](KJob *j) {
        if (j->error()) {
            setProblem(j->errorString());
        }
    });
    job->start();
}

void About::openLink(const QString &address)
{
    const QUrl url(address);
    if (url.scheme() != "https"_L1 && url.scheme() != "http"_L1) {
        return;
    }
    auto *job = new KIO::OpenUrlJob(url, this);
    connect(job, &KJob::result, this, [this](KJob *j) {
        if (j->error()) {
            setProblem(j->errorString());
        }
    });
    job->start();
}

}
