/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   migrator — the assistant's state, for its pages
 *
 * The pages show `phase` and call the slots; everything they show is a
 * property here. Reading the volume, adding up its folders and copying run on
 * a worker thread, one at a time, and each result is dropped when what it was
 * asked about has changed since.
 */

#pragma once

#include "copier.h"
#include "volumes.h"
#include "windowstree.h"

#include <QFutureWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

namespace Kdos
{

/* Everything the copy step did, files and browsers alike. */
struct MoveResult {
    CopyReport files;
    QStringList bookmarkFiles; // the HTML files written
    int bookmarks = 0;
    bool firefoxAsked = false;
    bool firefoxOk = false;
    bool firefoxDefault = false;
    QString firefoxName;
    QString firefoxError;
};

class Migrator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged)
    Q_PROPERTY(QVariantList volumes READ volumes NOTIFY volumesChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    Q_PROPERTY(QString keyDevice READ keyDevice NOTIFY keyDeviceChanged)
    Q_PROPERTY(QStringList people READ people NOTIFY treeChanged)
    Q_PROPERTY(int person READ person WRITE setPerson NOTIFY personChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QStringList networks READ networks NOTIFY treeChanged)
    Q_PROPERTY(bool hibernated READ hibernated NOTIFY treeChanged)
    Q_PROPERTY(bool counting READ counting NOTIFY itemsChanged)
    Q_PROPERTY(bool fits READ fits NOTIFY itemsChanged)
    Q_PROPERTY(bool anyChecked READ anyChecked NOTIFY itemsChanged)
    Q_PROPERTY(QString sizeText READ sizeText NOTIFY itemsChanged)
    Q_PROPERTY(bool live READ live CONSTANT)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString progressText READ progressText NOTIFY progressChanged)
    Q_PROPERTY(QString progressName READ progressName NOTIFY progressChanged)
    Q_PROPERTY(bool complete READ complete NOTIFY phaseChanged)
    Q_PROPERTY(QStringList summary READ summary NOTIFY phaseChanged)
    Q_PROPERTY(QStringList leftBehind READ leftBehind NOTIFY phaseChanged)

public:
    enum Phase { ChooseVolume, ChooseItems, Copying, Done };
    Q_ENUM(Phase)

    explicit Migrator(QObject *parent = nullptr);
    ~Migrator() override;

    [[nodiscard]] Phase phase() const;
    [[nodiscard]] QVariantList volumes() const;
    [[nodiscard]] bool busy() const;
    [[nodiscard]] QString problem() const;
    [[nodiscard]] QString keyDevice() const;
    [[nodiscard]] QStringList people() const;
    [[nodiscard]] int person() const;
    void setPerson(int index);
    [[nodiscard]] QVariantList items() const;
    [[nodiscard]] QStringList networks() const;
    [[nodiscard]] bool hibernated() const;
    [[nodiscard]] bool counting() const;
    [[nodiscard]] bool fits() const;
    [[nodiscard]] bool anyChecked() const;
    [[nodiscard]] QString sizeText() const;
    [[nodiscard]] bool live() const;
    [[nodiscard]] double progress() const;
    [[nodiscard]] QString progressText() const;
    [[nodiscard]] QString progressName() const;
    [[nodiscard]] bool complete() const;
    [[nodiscard]] QStringList summary() const;
    [[nodiscard]] QStringList leftBehind() const;

    /* For the tests: where files go and Firefox keeps its profiles, and what
     * lists and opens the volumes. */
    void setHome(const QString &home, const QString &configHome);
    void setCommands(const QStringList &list, const QString &sysBlock, const QStringList &helper);
    [[nodiscard]] QString destination(const QString &folderId) const;

public Q_SLOTS:
    void refresh();
    void openVolume(const QString &device, const QString &key = QString());
    void forgetKey();
    void setChecked(const QString &id, bool checked);
    void start();
    void cancel();
    /* The volume closed and the first page shown. */
    void startOver();

Q_SIGNALS:
    void phaseChanged();
    void volumesChanged();
    void busyChanged();
    void problemChanged();
    void keyDeviceChanged();
    void treeChanged();
    void personChanged();
    void itemsChanged();
    void progressChanged();

private:
    struct Item {
        QString id;
        QString name;
        QString detail;
        QString icon;
        bool checked = true;
        QStringList sources; // of a folder
        CopyTotals totals;
    };

    void setPhase(Phase p);
    void setProblem(const QString &text);
    void setKeyDevice(const QString &device);
    void onReady(const QString &path);
    void onFailed(VolumeSession::Problem p, const QString &detail);
    void buildItems();
    void count();
    [[nodiscard]] CopyTotals chosen() const;
    /* `text` with the volume's files named from its root, as Windows does. */
    [[nodiscard]] QString onVolume(QString text) const;

    QStringList m_list;
    QString m_sysBlock = QStringLiteral("/sys/class/block");
    VolumeSession m_session;
    QProcess *m_probe = nullptr;
    QList<WinVolume> m_volumes;
    QString m_opening;
    QString m_keyDevice;
    QString m_problem;
    Phase m_phase = ChooseVolume;
    WinTree m_tree;
    QString m_root; // where the volume is open
    int m_person = -1;
    QList<Item> m_items;
    QString m_home;
    QString m_configHome;
    bool m_ownHome = true;

    QFutureWatcher<WinTree> m_reader;
    Copier m_counter;
    QFutureWatcher<QList<CopyTotals>> m_counterWatch;
    bool m_recount = false;
    Copier m_copier;
    QFutureWatcher<MoveResult> m_mover;
    MoveResult m_result;
    CopyTotals m_goal;
    qint64 m_doneFiles = 0;
    qint64 m_doneBytes = 0;
    QString m_doneName;
};

}
