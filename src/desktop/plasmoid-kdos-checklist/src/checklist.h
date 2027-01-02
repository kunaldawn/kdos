/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   checklist — the first-run checklist that ticks itself
 *
 * `kdos checklist --json` says which items this machine has and whether each
 * is done or dismissed:
 *
 *   {"version":1,"items":[{"id":"backup","done":false,"dismissed":false,"known":true},…]}
 *
 * The probe starts no daemon, so it can run during the login. "known" is
 * false on an item nobody has looked at yet, which is firmware until
 * `kdos checklist check` has asked fwupd. That call starts fwupd, so the
 * model makes it only while the list is on screen, once each time it is
 * shown, and never before the model is checkDelay seconds old: a list that
 * opens with the session must not add fwupd to the login.
 *
 * The words and what each item opens live here, keyed by id, so they are
 * translated with the rest of the desktop and nothing the probe prints is
 * ever run. An id this table does not know is left out.
 */

#pragma once

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QProcess>
#include <QQmlEngine>
#include <QStringList>
#include <QTimer>

namespace Kdos
{

struct ChecklistEntry {
    QString id;
    bool done = false;
    bool dismissed = false;
    /* False: nobody has looked yet, and `done` says nothing. */
    bool known = true;
};

struct ChecklistText {
    QString title;
    QString explanation;
    QString actionText;
    QString icon;
    bool optional = false;
    /* What "do it" runs: a program and its arguments, never a command line. */
    QStringList command;
};

/* One run of the probe. Not a list of version 1 → an empty list and false. */
bool kdosParseChecklist(const QByteArray &json, QList<ChecklistEntry> *out);

/* The words and the command for an item; an empty title for an unknown id. */
ChecklistText kdosChecklistText(const QString &id);

/* The ids the checklist knows, in the order it shows them. */
QStringList kdosChecklistIds();

class ChecklistModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int remaining READ remaining NOTIFY changed)
    Q_PROPERTY(int total READ total NOTIFY changed)
    /* Every item done or dismissed; false until the probe has answered. */
    Q_PROPERTY(bool finished READ finished NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    /* Whether a list over this model is on screen; ChecklistView sets it. */
    Q_PROPERTY(bool shown READ shown WRITE setShown NOTIFY shownChanged)
    /* An item is not known yet and the list on screen is finding out. */
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    /* Seconds between probes while an item is open and the list is shown;
     * while it is not, only the tray entry reads the model and a probe a
     * minute serves it. 0 probes only on refresh(). Dismissed and done items
     * are not probed for again once everything is finished. */
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged)
    /* Seconds from the model's making to the first fwupd check it may run. */
    Q_PROPERTY(int checkDelay READ checkDelay WRITE setCheckDelay NOTIFY checkDelayChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        ExplanationRole,
        ActionTextRole,
        IconRole,
        DoneRole,
        DismissedRole,
        OptionalRole,
        KnownRole,
    };
    Q_ENUM(Roles)

    explicit ChecklistModel(QObject *parent = nullptr);
    ~ChecklistModel() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int remaining() const;
    int total() const;
    bool finished() const;
    bool ready() const;
    QString problem() const;
    int interval() const;
    void setInterval(int seconds);
    bool shown() const;
    void setShown(bool shown);
    bool checking() const;
    int checkDelay() const;
    void setCheckDelay(int seconds);

    Q_INVOKABLE void refresh();
    /* Runs the item's command; false when it cannot be started. */
    Q_INVOKABLE bool open(const QString &id);
    Q_INVOKABLE void dismiss(const QString &id);
    /* Brings every dismissed item back. */
    Q_INVOKABLE void restore();

    /* Where kdos is: the session's PATH, then /usr/local/bin. */
    static QString kdosProgram();

Q_SIGNALS:
    void changed();
    void intervalChanged();
    void shownChanged();
    void checkDelayChanged();

private:
    void probeFinished(int code, QProcess::ExitStatus status);
    void apply(const QList<ChecklistEntry> &entries);
    void runKdos(const QStringList &arguments);
    void schedule();
    void maybeCheck();
    void checkFinished();

    QList<ChecklistEntry> m_entries;
    QProcess *m_probe = nullptr;
    bool m_again = false;
    bool m_ready = false;
    QString m_problem;
    int m_interval = 5;
    QTimer m_timer;
    bool m_shown = false;
    /* The check has been made since the list was last shown. */
    bool m_checked = false;
    QProcess *m_check = nullptr;
    int m_checkDelay = 90;
    QElapsedTimer m_age;
    QTimer m_checkTimer;
};

} // namespace Kdos
