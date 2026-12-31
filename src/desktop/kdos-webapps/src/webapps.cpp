/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   webapps — see webapps.h
 */

#include "webapps.h"

#include <KIO/ApplicationLauncherJob>
#include <KLocalizedString>
#include <KService>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Kdos
{

QList<WebApp> parseWebApps(const QByteArray &json)
{
    QList<WebApp> out;
    const QJsonArray a = QJsonDocument::fromJson(json).object()["apps"_L1].toArray();
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        out << WebApp{o["id"_L1].toString(), o["name"_L1].toString(), o["url"_L1].toString(), o["icon"_L1].toString(), o["desktop"_L1].toString()};
    }
    return out;
}

QList<WebSite> parseWebSites(const QByteArray &json)
{
    QList<WebSite> out;
    const QJsonArray a = QJsonDocument::fromJson(json).object()["sites"_L1].toArray();
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        out << WebSite{o["name"_L1].toString(), o["url"_L1].toString(), o["category"_L1].toString(), o["summary"_L1].toString(), o["id"_L1].toString()};
    }
    return out;
}

WebApps::WebApps(QObject *parent)
    : QObject(parent)
{
}

void WebApps::setCommand(const QStringList &command)
{
    m_command = command;
}

void WebApps::run(const QStringList &args, const Done &done)
{
    m_queue << Task{args, done};
    if (!m_process) {
        next();
    }
}

void WebApps::next()
{
    if (m_queue.isEmpty()) {
        m_adding.clear();
        Q_EMIT busyChanged();
        return;
    }
    const Task t = m_queue.takeFirst();
    m_process = new QProcess(this);
    const auto end = [this, t](int code, const QByteArray &out, const QString &err) {
        m_process->deleteLater();
        m_process = nullptr;
        t.done(code, out, err);
        if (!m_process) {
            next();
        }
    };
    connect(m_process, &QProcess::finished, this, [this, end](int code, QProcess::ExitStatus s) {
        end(s == QProcess::NormalExit ? code : -1, m_process->readAllStandardOutput(), QString::fromUtf8(m_process->readAllStandardError()));
    });
    connect(m_process, &QProcess::errorOccurred, this, [this, end](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            end(-1, {}, m_process->errorString());
        }
    });
    m_process->start(m_command.value(0), m_command.mid(1) + t.args, QIODevice::ReadOnly);
    Q_EMIT busyChanged();
}

void WebApps::refresh()
{
    run({u"list"_s, u"--json"_s}, [this](int code, const QByteArray &out, const QString &err) {
        if (code != 0) {
            setProblem(err.trimmed());
        }
        m_apps = parseWebApps(out);
        m_loaded = true;
        Q_EMIT changed();
    });
    run({u"known"_s, u"--json"_s}, [this](int, const QByteArray &out, const QString &) {
        m_sites = parseWebSites(out);
        Q_EMIT sitesChanged();
    });
}

void WebApps::add(const QString &target, const QString &name)
{
    /* Behind a refresh it waits its turn; a second site does not. */
    if (target.trimmed().isEmpty() || !m_adding.isEmpty()) {
        return;
    }
    clearProblem();
    QStringList args{u"add"_s};
    if (!name.trimmed().isEmpty()) {
        args << u"--name"_s << name.trimmed();
    }
    args << target.trimmed();
    m_adding = target.trimmed();
    run(args, [this](int code, const QByteArray &out, const QString &err) {
        if (code != 0) {
            setProblem(err.trimmed().remove(u"kdos webapp: "_s));
            return;
        }
        const QString id = QString::fromUtf8(out).trimmed();
        refresh();
        Q_EMIT added(id);
    });
}

void WebApps::remove(const QString &id)
{
    if (busy()) {
        return;
    }
    clearProblem();
    run({u"remove"_s, id}, [this](int code, const QByteArray &, const QString &err) {
        if (code != 0) {
            setProblem(err.trimmed().remove(u"kdos webapp: "_s));
        }
        refresh();
    });
}

void WebApps::open(const QString &id)
{
    for (const WebApp &a : std::as_const(m_apps)) {
        if (a.id != id) {
            continue;
        }
        auto *job = new KIO::ApplicationLauncherJob(KService::Ptr(new KService(a.desktop)), this);
        connect(job, &KJob::result, this, [this](KJob *j) {
            if (j->error()) {
                setProblem(j->errorString());
            }
        });
        job->start();
    }
}

QVariantList WebApps::apps() const
{
    QVariantList out;
    for (const WebApp &a : m_apps) {
        /* An icon file is an address to QML. A site with no picture gets the
         * one its menu entry has: Kirigami.Icon draws nothing for an empty
         * source, whatever its fallback. */
        const QString icon = a.icon.isEmpty() ? u"applications-internet"_s : QUrl::fromLocalFile(a.icon).toString();
        out << QVariantMap{{u"id"_s, a.id}, {u"name"_s, a.name}, {u"url"_s, a.url}, {u"icon"_s, icon}};
    }
    return out;
}

QVariantList WebApps::sites() const
{
    QVariantList out;
    for (const WebSite &s : m_sites) {
        if (!s.id.isEmpty()) {
            continue;
        }
        if (!m_search.isEmpty() && !s.name.contains(m_search, Qt::CaseInsensitive) && !s.summary.contains(m_search, Qt::CaseInsensitive)) {
            continue;
        }
        out << QVariantMap{{u"name"_s, s.name}, {u"url"_s, s.url}, {u"summary"_s, s.summary}};
    }
    return out;
}

QString WebApps::search() const
{
    return m_search;
}

void WebApps::setSearch(const QString &t)
{
    if (t.trimmed() != m_search) {
        m_search = t.trimmed();
        Q_EMIT sitesChanged();
    }
}

bool WebApps::busy() const
{
    return m_process || !m_queue.isEmpty();
}

bool WebApps::loaded() const
{
    return m_loaded;
}

QString WebApps::adding() const
{
    return m_adding;
}

QString WebApps::problem() const
{
    return m_problem;
}

void WebApps::setProblem(const QString &t)
{
    if (t != m_problem) {
        m_problem = t;
        Q_EMIT problemChanged();
    }
}

void WebApps::clearProblem()
{
    setProblem(QString());
}

bool WebApps::browser() const
{
    return !QStandardPaths::findExecutable(u"firefox-esr"_s).isEmpty();
}

}
