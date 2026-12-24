/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   eventstream — `kinstall --events json`, read into the Install page
 *
 * One JSON object per line, as kinstall-core's events.c documents: the plan,
 * the step events, the exit. The steps become a list model the page draws;
 * every line, the notes, the warnings, the failure and each step begun go to
 * the console's LogModel as well; the warnings are also kept for the Done
 * page's list. Bytes arrive as the pipe delivers them, so a line is only read
 * once its newline has come.
 */

#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include "logmodel.h"

namespace Kdos
{

class EventStream : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The event stream belongs to the Backend")

    Q_PROPERTY(int currentStep READ currentStep NOTIFY progressChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY progressChanged)
    Q_PROPERTY(QString note READ note NOTIFY progressChanged)
    /* The whole install's progress, 0..1: the finished steps' weights, plus
     * the running step's own fraction of its weight where it has one, over
     * the weights of every step not skipped. A step weighs what the plan
     * line says, its expected time in tenths of a second, and 1 where it
     * says nothing; a copy's fraction is of its time, so the bar keeps to
     * the clock. */
    Q_PROPERTY(double overall READ overall NOTIFY progressChanged)
    Q_PROPERTY(QStringList warnings READ warnings NOTIFY warningsChanged)
    /* The console: every line of the install, cleared by reset(). */
    Q_PROPERTY(Kdos::LogModel *log READ log CONSTANT)
    /* Both change when the run ends and when reset() starts the next one;
     * a binding on them that followed finished() alone would keep the last
     * run's end through a retry. */
    Q_PROPERTY(QString failure READ failure NOTIFY statusChanged)
    /* -1 while running, else the exit line's status. */
    Q_PROPERTY(int status READ status NOTIFY statusChanged)
    /* kinstall has spoken: at least one event was read. Before that the
     * install is waiting for permission, and nothing has been written or
     * logged. */
    Q_PROPERTY(bool started READ started NOTIFY progressChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        DetailRole,
        StateRole,
        FracRole,
        NoteRole,
    };
    Q_ENUM(Roles)

    explicit EventStream(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /* Bytes off the pipe. Returns false once a line could not be read as an
     * event, which is a backend that is not the one this front end knows. */
    bool feed(const QByteArray &bytes);
    /* The pipe closed. A stream that ended without its exit line is a
     * backend that died, and is reported as a failure. */
    void close(int exitCode);
    /* The install ended before kinstall ran, for the reason given. */
    void fail(const QString &text);
    void reset();

    int currentStep() const { return m_current; }
    QString currentTitle() const;
    QString note() const { return m_note; }
    double overall() const;
    QStringList warnings() const { return m_warnings; }
    LogModel *log() const { return m_log; }
    QString failure() const { return m_failure; }
    int status() const { return m_status; }
    bool started() const { return m_started; }

Q_SIGNALS:
    void progressChanged();
    void warningsChanged();
    void statusChanged();
    /* The run ended: emitted once per run, after statusChanged(). */
    void finished();

private:
    struct Step {
        QString title, detail, state;
        double frac = -1;
        QString note;
        double weight = 1;
    };
    bool line(const QByteArray &l);
    void setState(int step, const QString &state);
    void touch(int step);

    QList<Step> m_steps;
    QByteArray m_pending;
    int m_current = -1;
    QString m_note;
    QStringList m_warnings;
    LogModel *m_log;
    QString m_failure;
    int m_status = -1;
    bool m_started = false;
};

}
