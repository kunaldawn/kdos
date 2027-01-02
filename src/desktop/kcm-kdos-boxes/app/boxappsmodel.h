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
 * The applications inside one box, as `kdos-box apps <box> --json` lists them,
 * and which of them are in this desktop's menu.
 *
 * A BOX'S ICON IS NOT HERE UNTIL ITS APPLICATION IS. `icon` is a name or a path
 * inside the box: a path is never opened on this side, where it is another
 * file or none, and a name the desktop's theme lacks is drawn as the generic
 * application.
 *
 * TWO WAYS INTO THE MENU. One `kdos-box export` wrote can be switched off. One
 * that is the box's own application (it has a launcher and was not exported)
 * is there as long as the application is installed, so its switch is on and
 * cannot be moved.
 */

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QQmlEngine>
#include <QString>

namespace Kdos
{

struct BoxApp {
    QString id;
    QString name;
    QString comment;
    QString icon;
    QString launcher;
    bool terminal = false;
    bool noDisplay = false;
    bool exported = false;

    bool operator==(const BoxApp &) const = default;
};

class BoxAppsModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("one per application")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY filterChanged)
    /* Entries a menu hides (NoDisplay): helpers and settings pages. */
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY filterChanged)
    Q_PROPERTY(int hiddenCount READ hiddenCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        CommentRole,
        IconRole,
        TerminalRole,
        InMenuRole,
        FixedRole,
    };
    Q_ENUM(Role)

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setApps(const QList<BoxApp> &apps);
    /* What an export or unexport that worked made true, before the box is
     * asked again. */
    void setExported(const QString &id, bool on);
    QString search() const;
    void setSearch(const QString &text);
    bool showHidden() const;
    void setShowHidden(bool show);
    int hiddenCount() const;

    /* `ok` is false when the text is no such document. */
    static QList<BoxApp> parse(const QString &output, bool *ok);

Q_SIGNALS:
    void countChanged();
    void filterChanged();

private:
    void filter();

    QList<BoxApp> m_all;
    QList<BoxApp> m_shown;
    QString m_search;
    bool m_showHidden = false;
};

}
