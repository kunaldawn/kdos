/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   logmodel — the install's console, one row per line
 *
 * Every line the event stream carries, in order, each with its kind: `cmd`
 * (a command kinstall ran, sent as "$ …"), `out` (a line a command printed),
 * `note` (a step's one-line note), `warn`, `fail` and `step` (a step begun
 * or skipped). The text of a row is the line as the console shows it and the
 * saved log holds it, its kind's prefix included.
 *
 * The rows a view is offered are the newest DisplayCap; all() is every line
 * since the last clear(). A copy that logs a line per file it could not read
 * sends lines by the hundred thousand, and a view holding that many is a
 * window that stops answering, while the saved log must still be whole.
 */

#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

namespace Kdos
{

class LogModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The log belongs to the event stream")

    /* The rows offered, at most DisplayCap. countChanged comes with every
     * line added, past the cap too, where count itself stands still: the
     * console keeps to the newest line by it. */
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /* Every line kept, the ones past the cap included. */
    Q_PROPERTY(int total READ total NOTIFY countChanged)

public:
    enum Roles {
        TextRole = Qt::UserRole + 1,
        KindRole,
    };
    Q_ENUM(Roles)

    static constexpr int DisplayCap = 20000;

    explicit LogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /* An `L` line: `cmd` when it starts "$ ", else `out`. */
    void logLine(const QString &text);
    /* A step's note. Notes come many to a step (a copy's progress line
     * several times a second), so one that follows a note replaces it, as
     * a terminal's carriage return does; the console and the saved log
     * keep the last note of each run of them. A note that restates the
     * `out` line just before it, that line with its "==> " taken off, alone
     * or after a "<group>: " (the Packs step's notes on what `kdos update
     * install` prints), is no row: the line says it already. */
    void note(const QString &text);
    void warning(const QString &text);
    void failure(const QString &text);
    void stepBegun(const QString &title);
    void stepSkipped(const QString &title);
    void clear();

    int count() const { return rowCount(); }
    int total() const { return int(m_lines.size()); }
    /* Every line's text, oldest first. */
    QStringList all() const;

Q_SIGNALS:
    void countChanged();
    /* A line a screen reader is told of as it arrives: a step begun, a
     * warning or the failure, `kind` as the row's and `text` without the
     * kind's prefix. The other lines are read only when navigated to. */
    void announce(const QString &kind, const QString &text);

private:
    struct Line {
        QString kind, text;
    };
    void add(const QString &kind, const QString &text);

    QList<Line> m_lines;
    /* The first line offered: m_lines.size() - DisplayCap, or 0. */
    qsizetype m_first = 0;
};

}
