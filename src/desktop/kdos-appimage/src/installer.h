/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   installer — one AppImage, and what the person decides about it
 *
 * Everything that touches the file is kdos-appbox, run with an argument list.
 * The installed command names the digest this window showed, so the file that
 * is installed is the one that was looked at.
 */

#pragma once

#include "appimagefile.h"

#include <QObject>
#include <QProcess>
#include <QQmlEngine>
#include <QVariant>

namespace Kdos
{

class Installer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(QString fileName READ fileName NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString comment READ comment NOTIFY changed)
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QString size READ size NOTIFY changed)
    Q_PROPERTY(QString sha256 READ sha256 NOTIFY changed)
    Q_PROPERTY(QVariant icon READ icon NOTIFY iconChanged)
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QString problemHtml READ problemHtml NOTIFY changed)
    Q_PROPERTY(QString progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool installed READ installed NOTIFY changed)
    Q_PROPERTY(bool same READ same NOTIFY changed)
    Q_PROPERTY(bool canBuild READ canBuild NOTIFY changed)
    Q_PROPERTY(bool useFiles READ useFiles WRITE setUseFiles NOTIFY useFilesChanged)

public:
    enum State {
        Reading, // kdos-appbox is looking at the file
        Refused, // it is not an AppImage that can be installed
        Asking,
        Installing,
        Trying, // the throwaway box is being made
        Running, // it is open, and there is nothing left to show
        Installed,
    };
    Q_ENUM(State)

    explicit Installer(QObject *parent = nullptr);
    ~Installer() override;

    void setFile(const QString &path);

    [[nodiscard]] State state() const;
    [[nodiscard]] QString fileName() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] QString comment() const;
    [[nodiscard]] QString version() const;
    [[nodiscard]] QString size() const;
    [[nodiscard]] QString sha256() const;
    [[nodiscard]] QVariant icon() const;
    /* What installing this one means here: what it replaces or keeps, and
     * what is downloaded with it. */
    [[nodiscard]] QString notes() const;
    [[nodiscard]] QString problem() const;
    [[nodiscard]] QString problemHtml() const;
    [[nodiscard]] QString progress() const;
    [[nodiscard]] bool installed() const;
    [[nodiscard]] bool same() const;
    [[nodiscard]] bool canBuild() const;
    [[nodiscard]] bool useFiles() const;
    void setUseFiles(bool on);
    /* Bytes of the running command's output that are held and not read. */
    [[nodiscard]] qint64 unread() const;

    [[nodiscard]] QStringList installArguments() const;
    [[nodiscard]] QStringList tryArguments() const;

public Q_SLOTS:
    void install();
    void tryOnce();
    void open();

Q_SIGNALS:
    void changed();
    void iconChanged();
    void progressChanged();
    void useFilesChanged();
    void finished(); // nothing is left to do, and the program can go

private:
    void setState(State state);
    void startWork(State state, const QStringList &arguments);
    void readWork();
    void workFinished(int code, QProcess::ExitStatus status);

    QString m_path;
    AppImageInfo m_info;
    QImage m_icon;
    State m_state = Reading;
    QString m_problem;
    QString m_progress;
    QString m_lastLine;
    bool m_useFiles = false;
    QProcess m_infoProcess;
    QProcess m_iconProcess;
    QProcess m_work;
};

}
