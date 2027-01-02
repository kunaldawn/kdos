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
 * What the Boxes window shows and does: the list, one open box with its
 * applications, packages and snapshots, and the box being made.
 *
 * THE COMMAND DOES IT. Everything is a run of kdos-box as the user, one act at
 * a time, and the message shown after it is that run's own reason.
 *
 * A BOX'S LIMITS ARE NOT HERE. They are edited on the Boxes page of System
 * Settings and nowhere else, so that two places never disagree about what a box
 * may reach; openPermissions() goes there.
 *
 * A LATE ANSWER IS DROPPED. A question asked about one box and answered after
 * the person has opened another carries a serial that no longer matches.
 */

#pragma once

#include "boxappsmodel.h"
#include "newbox.h"

#include <QObject>
#include <QQmlEngine>
#include <QSortFilterProxyModel>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

namespace Kdos
{

class BoxListModel;
class BoxTool;

/* The listing in its two sections, filtered: the person's own boxes first, then
 * those of installed applications. */
class BoxSections : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("one per application")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)

public:
    enum Role {
        SectionRole = Qt::UserRole + 500,
    };

    explicit BoxSections(BoxListModel *list, QObject *parent = nullptr);
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;
    QString search() const;
    void setSearch(const QString &text);

Q_SIGNALS:
    void countChanged();
    void searchChanged();

protected:
    bool lessThan(const QModelIndex &a, const QModelIndex &b) const override;
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

private:
    QString m_search;
};

class BoxesApp : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Boxes)
    QML_SINGLETON

    Q_PROPERTY(Kdos::BoxSections *list READ list CONSTANT)
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY listChanged)
    Q_PROPERTY(QString listError READ listError NOTIFY listChanged)
    Q_PROPERTY(int total READ total NOTIFY listChanged)
    Q_PROPERTY(bool watching READ isWatching WRITE setWatching NOTIFY watchingChanged)
    Q_PROPERTY(Kdos::NewBox *newBox READ newBox CONSTANT)
    Q_PROPERTY(QObject *accents READ accents CONSTANT)

    Q_PROPERTY(QString currentBox READ currentBox NOTIFY currentChanged)
    /* BoxListModel::describe() of it. */
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)

    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString progressText READ progressText NOTIFY busyChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    /* Kirigami.MessageType's values. */
    Q_PROPERTY(int messageType READ messageType NOTIFY messageChanged)

    Q_PROPERTY(Kdos::BoxAppsModel *apps READ apps CONSTANT)
    Q_PROPERTY(Load appsLoad READ appsLoad NOTIFY appsChanged)
    Q_PROPERTY(QString appsError READ appsError NOTIFY appsChanged)

    Q_PROPERTY(bool installing READ isInstalling NOTIFY installChanged)
    /* The same, in the box that is open; the log is that box's too. */
    Q_PROPERTY(bool installingHere READ isInstallingHere NOTIFY installChanged)
    Q_PROPERTY(QString installLog READ installLog NOTIFY installChanged)
    /* What to know before installing in this box, or "". */
    Q_PROPERTY(QString packagesNote READ packagesNote NOTIFY currentChanged)

    /* {tag, when, size} newest first. */
    Q_PROPERTY(QVariantList snapshots READ snapshots NOTIFY snapshotsChanged)
    Q_PROPERTY(Load snapshotsLoad READ snapshotsLoad NOTIFY snapshotsChanged)
    Q_PROPERTY(QString snapshotsError READ snapshotsError NOTIFY snapshotsChanged)
    /* Why this box has no snapshots to take, or "". */
    Q_PROPERTY(QString snapshotsNote READ snapshotsNote NOTIFY currentChanged)

public:
    enum Load {
        NotAsked,
        Loading,
        Loaded,
        LoadFailed,
    };
    Q_ENUM(Load)

    enum MessageType {
        Information = 0,
        Positive = 1,
        Warning = 2,
        Error = 3,
    };

    explicit BoxesApp(QObject *parent = nullptr);

    BoxSections *list() const;
    BoxListModel *listing() const;
    bool isLoaded() const;
    QString listError() const;
    int total() const;
    bool isWatching() const;
    void setWatching(bool watching);
    NewBox *newBox() const;
    QObject *accents() const;
    QString currentBox() const;
    QVariantMap current() const;
    bool isBusy() const;
    QString progressText() const;
    QString message() const;
    int messageType() const;
    BoxAppsModel *apps() const;
    Load appsLoad() const;
    QString appsError() const;
    bool isInstalling() const;
    bool isInstallingHere() const;
    QString installLog() const;
    QString packagesNote() const;
    QVariantList snapshots() const;
    Load snapshotsLoad() const;
    QString snapshotsError() const;
    QString snapshotsNote() const;

    /* Something that must not end with the window. */
    bool isWorking() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool openBox(const QString &name);
    Q_INVOKABLE void closeBox();
    Q_INVOKABLE void dismissMessage();
    /* For an item that guesses at markup, as Kirigami's messages and
     * placeholders do: a shown name and a program's error are any text. */
    Q_INVOKABLE static QString asText(const QString &text);

    Q_INVOKABLE void startBox();
    Q_INVOKABLE void stopBox();
    /* `data`: with what it wrote, its snapshots and its home. */
    Q_INVOKABLE void deleteBox(bool data);
    Q_INVOKABLE void setBoxTitle(const QString &title);
    Q_INVOKABLE void openTerminal();
    Q_INVOKABLE void openPermissions();
    Q_INVOKABLE void openDiscover();

    Q_INVOKABLE void loadApps();
    Q_INVOKABLE void setInMenu(const QString &app, bool on);

    /* Why this text names no packages, or "". */
    Q_INVOKABLE QString packagesProblem(const QString &text) const;
    Q_INVOKABLE void install(const QString &packages);

    Q_INVOKABLE void loadSnapshots();
    /* "" lets kdos-box name it by the time. */
    Q_INVOKABLE QString tagProblem(const QString &tag) const;
    Q_INVOKABLE void takeSnapshot(const QString &tag);
    Q_INVOKABLE void rollBack(const QString &tag);
    Q_INVOKABLE void deleteSnapshot(const QString &tag);

    static QVariantList parseSnapshots(const QString &output, bool *ok);

Q_SIGNALS:
    void listChanged();
    void watchingChanged();
    void currentChanged();
    void busyChanged();
    void messageChanged();
    void appsChanged();
    void installChanged();
    void snapshotsChanged();
    /* An act on the applications ended, either way: a switch shows again
     * what the model says. */
    void appsSettled();
    /* From the command line, or from a second start. */
    void boxRequested(const QString &box);
    void newRequested();
    /* Work ended that a closed window would not show. `event` is a name in
     * kdos-boxes.notifyrc. */
    void workEnded(const QString &event, const QString &title, const QString &text, const QString &box);

private:
    using Done = std::function<void(int exitCode, const QString &lastLine)>;
    void act(const QList<QStringList> &steps, const QString &working, const Done &done);
    void say(const QString &text, MessageType type);
    void sayFailure(const QString &what, const QString &reason);
    void refreshCurrent();
    void forgetPages();
    bool ready();
    QString shown() const;
    void launch(const QString &program, const QStringList &args, const QString &desktopName);

    BoxTool *m_tool;
    BoxListModel *m_listing;
    BoxSections *m_sections;
    NewBox *m_newBox;
    QObject *m_accents;
    BoxAppsModel *m_apps;

    QString m_current;
    QVariantMap m_row;
    QString m_progress;
    QString m_message;
    MessageType m_messageType = Information;

    Load m_appsLoad = NotAsked;
    QString m_appsError;
    int m_appsSerial = 0;

    bool m_installing = false;
    QString m_installBox;
    QString m_installLog;

    QVariantList m_snapshots;
    Load m_snapshotsLoad = NotAsked;
    QString m_snapshotsError;
    int m_snapshotsSerial = 0;
};

}
