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
 * One box being made: the run of `kdos-box … --progress=json`, and what it
 * says as it goes.
 *
 * ONE LINE OF JSON IS ONE STEP. A stage or a field this does not know is
 * ignored, so a newer kdos-box adds steps without breaking the window. podman
 * counts the layers it starts and nothing else, so no percentage exists to
 * show.
 *
 * A CANCEL IS SIGTERM AND A WAIT. kdos-box ends the download, takes the
 * half-made box away and puts an earlier profile back, and only its exit says
 * that is done; SIGKILL would leave whatever there was. The child gets the
 * same SIGTERM when this program dies, whatever ended it, and an ordinary quit
 * waits for it.
 *
 * EVERY CODE HAS ONE SENTENCE AND ONE NEXT ACTION (problemFor). A code this
 * does not know is read as `failed`, whose text is kdos-box's own.
 */

#pragma once

#include <QByteArray>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QJsonObject;
class QProcess;

namespace Kdos
{

/* A failure as the window shows it. */
struct CreateProblem {
    QString code;
    QString title;
    QString text;
    /* What the one button does: `name`, `source` and `reach` go back to that
     * step, `retry` makes the box again, `resume` goes on with the setup of
     * the one that is there, `store` opens Discover, "" closes. */
    QString action;
    QString actionText;
};

class CreateJob : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("made by NewBox")

    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool active READ isActive NOTIFY stateChanged)
    Q_PROPERTY(QString box READ box NOTIFY stateChanged)
    /* {text, state: "done" | "current" | "waiting"}, in order. */
    Q_PROPERTY(QVariantList stages READ stages NOTIFY progressChanged)
    /* What is happening now, in one sentence, and one more detail of it. */
    Q_PROPERTY(QString headline READ headline NOTIFY progressChanged)
    Q_PROPERTY(QString detail READ detail NOTIFY progressChanged)
    Q_PROPERTY(QString log READ log NOTIFY logChanged)

    Q_PROPERTY(QString errorCode READ errorCode NOTIFY stateChanged)
    Q_PROPERTY(QString errorTitle READ errorTitle NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    /* kdos-box's own sentence, for the person who wants it. */
    Q_PROPERTY(QString errorDetail READ errorDetail NOTIFY stateChanged)
    Q_PROPERTY(QString errorAction READ errorAction NOTIFY stateChanged)
    Q_PROPERTY(QString errorActionText READ errorActionText NOTIFY stateChanged)
    /* This job made a box and it is still there. A box that was there before
     * never counts: what this offers to remove is only its own. */
    Q_PROPERTY(bool leftBox READ leftBox NOTIFY stateChanged)

public:
    enum State {
        Idle,
        Running,
        Cancelling,
        Succeeded,
        Failed,
    };
    Q_ENUM(State)

    explicit CreateJob(QObject *parent = nullptr);
    ~CreateJob() override;

    /* `kdos-box <args>`, which end in --wait --progress=json. `stages` are
     * the ones expected; one that arrives unannounced is added. */
    void start(const QString &box, const QStringList &args, const QStringList &stages);
    /* `kdos-box start <box> --wait --progress=json` for a box whose setup
     * did not finish. */
    Q_INVOKABLE void resume();
    Q_INVOKABLE void cancel();
    /* Back to Idle once it has ended; nothing while it runs. */
    Q_INVOKABLE void reset();

    State state() const;
    bool isActive() const;
    QString box() const;
    QVariantList stages() const;
    QString headline() const;
    QString detail() const;
    QString log() const;
    QString errorCode() const;
    QString errorTitle() const;
    QString errorText() const;
    QString errorDetail() const;
    QString errorAction() const;
    QString errorActionText() const;
    bool leftBox() const;

    /* One line of kdos-box's stdout. Public for the tests. */
    void takeLine(const QByteArray &line);
    static CreateProblem problemFor(const QString &code, const QString &box, bool kept);
    /* Every code kdos-box documents. */
    static QStringList knownCodes();

Q_SIGNALS:
    void stateChanged();
    void progressChanged();
    void logChanged();
    void finished(bool ok);

private:
    void run(const QStringList &args);
    void enter(const QString &stage);
    void fail(const QString &code, const QString &text, bool kept);
    void ended(int exitCode, bool crashed);
    void appendLog(const QByteArray &text);
    void setState(State state);

    QProcess *m_process = nullptr;
    State m_state = Idle;
    QString m_box;
    QStringList m_planned;
    QString m_stage;
    int m_layer = 0;
    QString m_step;
    QByteArray m_partial;
    QStringList m_log;
    QByteArray m_logPartial;
    CreateProblem m_problem;
    QString m_detail;
    bool m_failed = false; /* an `error` line was read */
    bool m_finished = false; /* a last line of success was read */
    bool m_made = false;
    bool m_kept = false;
};

}
