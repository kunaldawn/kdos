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
 *
 * The boxes, as `kdos-box list` reports them: every container podman knows
 * and every profile with no container yet, which is still a box, described
 * and not created.
 *
 * THE JSON LISTING ONLY. `kdos-box list --json` is the listing written for
 * this page; the table beside it is for a person and is never parsed, since
 * its STATE column can be two words and its widths follow the names.
 *
 * AN APPLICATION'S BOX IS SHOWN UNDER ITS APPLICATION'S NAME AND ICON.
 * genlaunchers writes each launcher as `<box>.desktop` (or carries
 * `X-KDOS-Box=<box>`), which is the id KWin gives the box's windows, so the
 * page and the task manager name the same thing the same way. Only the box
 * of one application (BoxRow::isAppBox) takes that name: any
 * other box holds whatever was installed in it, and a launcher `kdos-box
 * export` wrote (`X-KDOS-Export=true`) names one program of many. Such a box
 * keeps its own name, borrows the first launcher's icon, and lists what it
 * exports in its subtitle ("Box for Galculator"), so a dialog about the
 * whole box never calls it by one program in it.
 *
 * A BOX WITH A TITLE IS SHOWN UNDER IT, whatever it is made of: `title` in the
 * profile is the name the person gave the box for people, and the box's own
 * name follows in the subtitle.
 *
 * A BOX WITH NO CONTAINER IS ONE OF TWO THINGS. A profile `kdos-box remove`
 * kept on purpose opens with its mark line, and reads "Removed — settings
 * kept"; any other is a box described and never made ("Not created"), a
 * failed create's leftover among them.
 */

#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class QFileSystemWatcher;
class QTimer;

namespace Kdos
{

class BoxTool;

struct BoxRow {
    QString name;
    QString title;          /* the profile's, "" when it has none */
    QString displayName;
    QString iconName;
    QString base;
    QString lane;           /* pack | store | distrobox | unmanaged */
    QString state;          /* podman's word, or "not created" */
    QString persistence;
    QString accent;
    qint64 diskBytes = 0;   /* what its container holds; 0 when it has none */
    QDateTime created;      /* invalid for a box with no container */
    QString confinement;    /* confined | tagged | unconfined | "" */
    QString confinementReason; /* the launch's own sentence, "" if none */
    bool kept = false;      /* no container, and a profile remove kept */
    bool imageMissing = false; /* a store box whose image the local store lacks */
    QStringList exports;    /* programs `kdos-box export` put in the menu */
    int snapshots = 0;

    bool isRunning() const;
    bool hasContainer() const;
    /* The box of one application, made again by that application's next
     * launch: a pack or store box named after what it is made of. */
    bool isAppBox() const;
    /* A container with no profile: made outside kdos-box. */
    bool isUnmanaged() const;
    QString exportId() const;
    /* The size on disk for a person, "" when it holds nothing. */
    QString diskText() const;
};

/* A desktop entry that names a box, by its own id or by X-KDOS-Box. */
struct BoxEntry {
    QString desktopId;
    QString name;
    QString icon;
    bool exported = false; /* X-KDOS-Export=true: written by `kdos-box export` */
};

class BoxListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY loadedChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    /* Podman is asked again on a timer only while this is true. A window
     * nobody sees sets it false: every listing is two podman calls. Setting
     * it true again refreshes at once. */
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        BaseRole,
        StateRole,
        StateTextRole,
        RunningRole,
        CreatedRole,
        PersistenceRole,
        AccentRole,
        DiskRole,
        ConfinementRole,
        ConfinementTextRole,
        ConfinementReasonRole,
        SubtitleRole,
        ExportIdRole,
        KeptRole,
        LaneRole,
        AppBoxRole,
    };
    Q_ENUM(Role)

    explicit BoxListModel(BoxTool *tool, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool isLoaded() const;
    QString error() const;
    bool isActive() const;
    void setActive(bool active);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE int indexOf(const QString &name) const;
    const BoxRow *row(const QString &name) const;
    /* One box for a page that shows only it: the row's values by name, or,
     * for a box that is not listed, `listed` false with the same keys a page
     * binds to. */
    QVariantMap describe(const QString &name) const;

    /* Public for the tests: the rows a listing becomes. */
    static QList<BoxRow> parseListing(const QString &output);
    static QString stateText(const QString &state, bool kept = false);
    /* The name, icon and exports a row takes from the entries naming it. */
    static void nameRow(BoxRow &row, const QList<BoxEntry> &entries);
    /* The profile opens with the line `kdos-box remove` marks a kept one
     * with. */
    static bool profileIsKept(const QString &box);
    static QString confinementText(const QString &confinement);

Q_SIGNALS:
    void loadedChanged();
    void errorChanged();
    void countChanged();
    void activeChanged();
    /* After every successful refresh, for the page that shows one box. */
    void refreshed();

private:
    void apply(QList<BoxRow> rows);
    void decorate(BoxRow &row) const;
    void watchPaths();

    BoxTool *m_tool;
    QList<BoxRow> m_rows;
    bool m_loaded = false;
    bool m_pending = false;
    bool m_again = false;
    QString m_error;
    QFileSystemWatcher *m_watcher;
    QTimer *m_debounce;
    QTimer *m_poll;
};

}
