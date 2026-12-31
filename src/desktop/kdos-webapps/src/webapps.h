/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   webapps — the state of the Web Apps window
 *
 * Every change is one run of `kdos webapp`, which alone knows how a web app
 * is stored; this lists what that prints and passes on what it says went
 * wrong. One run at a time.
 */

#pragma once

#include <QList>
#include <QObject>
#include <QProcess>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>

#include <functional>

namespace Kdos
{

struct WebApp {
    QString id;
    QString name;
    QString url;
    QString icon;
    QString desktop;
};

struct WebSite {
    QString name;
    QString url;
    QString category;
    QString summary;
    QString id; // of the web app it is already, or empty
};

QList<WebApp> parseWebApps(const QByteArray &json);
QList<WebSite> parseWebSites(const QByteArray &json);

class WebApps : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList apps READ apps NOTIFY changed)
    Q_PROPERTY(QVariantList sites READ sites NOTIFY sitesChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY sitesChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY changed)
    Q_PROPERTY(QString adding READ adding NOTIFY busyChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    Q_PROPERTY(bool browser READ browser CONSTANT)

public:
    explicit WebApps(QObject *parent = nullptr);

    /* What to run in place of `kdos webapp`, for the tests. */
    void setCommand(const QStringList &command);

    [[nodiscard]] QVariantList apps() const;
    [[nodiscard]] QVariantList sites() const;
    [[nodiscard]] QString search() const;
    void setSearch(const QString &text);
    [[nodiscard]] bool busy() const;
    [[nodiscard]] bool loaded() const;
    [[nodiscard]] QString adding() const;
    [[nodiscard]] QString problem() const;
    [[nodiscard]] bool browser() const;

public Q_SLOTS:
    void refresh();
    /* `target` is an address, or the name of a suggested site; an empty
     * `name` takes the page's own title. */
    void add(const QString &target, const QString &name = QString());
    void remove(const QString &id);
    void open(const QString &id);
    void clearProblem();

Q_SIGNALS:
    void changed();
    void sitesChanged();
    void busyChanged();
    void problemChanged();
    void added(const QString &id);

private:
    using Done = std::function<void(int code, const QByteArray &out, const QString &err)>;
    void run(const QStringList &args, const Done &done);
    void next();
    void setProblem(const QString &text);

    struct Task {
        QStringList args;
        Done done;
    };
    QStringList m_command{QStringLiteral("kdos"), QStringLiteral("webapp")};
    QList<Task> m_queue;
    QProcess *m_process = nullptr;
    QList<WebApp> m_apps;
    QList<WebSite> m_sites;
    QString m_search;
    QString m_adding;
    QString m_problem;
    bool m_loaded = false;
};

}
