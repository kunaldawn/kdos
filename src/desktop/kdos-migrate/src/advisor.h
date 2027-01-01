/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   advisor — the answer to one double-clicked Windows program, for its window
 *
 * Nothing here runs the file unless Wine is installed and the person presses
 * the button that says so.
 */

#pragma once

#include "programs.h"

#include <QObject>
#include <QQmlEngine>

namespace Kdos
{

class Advisor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString file READ file NOTIFY changed)
    Q_PROPERTY(QString heading READ heading NOTIFY changed)
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString note READ note NOTIFY changed)
    Q_PROPERTY(QString actionText READ actionText NOTIFY changed)
    Q_PROPERTY(QString actionIcon READ actionIcon NOTIFY changed)
    Q_PROPERTY(bool wine READ wine CONSTANT)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    explicit Advisor(QObject *parent = nullptr);

    void setRows(const QList<ProgramRow> &rows);
    void setFile(const QString &path);

    [[nodiscard]] QString file() const;
    [[nodiscard]] QString heading() const;
    [[nodiscard]] QString text() const;
    [[nodiscard]] QString note() const;
    [[nodiscard]] QString actionText() const;
    [[nodiscard]] QString actionIcon() const;
    [[nodiscard]] bool wine() const;
    [[nodiscard]] QString problem() const;

    /* The program and arguments the main button starts; empty when it opens
     * a desktop entry or there is no button. */
    [[nodiscard]] QStringList command() const;

public Q_SLOTS:
    void act();
    /* Wine in Discover, or the file in Wine once it is installed. */
    void useWine();

Q_SIGNALS:
    void changed();
    void problemChanged();
    void finished(); // something was started, and the window can go

private:
    [[nodiscard]] bool installed() const;
    void run(const QStringList &command);

    QList<ProgramRow> m_rows;
    ProgramRow m_row;
    QString m_path;
    QString m_problem;
};

}
