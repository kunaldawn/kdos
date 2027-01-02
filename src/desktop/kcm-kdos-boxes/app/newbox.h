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
 * The box being described in the New Box window, and the job that makes it.
 *
 * WHAT IT SENDS IS WHAT DIFFERS. The settings are a BoxProfile that starts at
 * the defaults of a new box, or at the settings of the box being copied, and
 * only what the person changed goes on the command line: a default kdos-box
 * changes later is then not frozen into every box made here.
 *
 * THE SUMMARY IS kdos-box'S ANSWER, from `--dry-run`, so whether there is
 * something to download, how much, and whether the create would be refused are
 * never worked out a second time here. An import has no dry run: the file is
 * checked by kdos-packd as it is taken in.
 *
 * A NAME A REMOVED BOX LEFT SETTINGS UNDER IS NOT FREE AND NOT TAKEN. kdos-box
 * would merge the two, so the window offers that box back as it was, or asks
 * for another name.
 */

#pragma once

#include "createjob.h"

#include <QObject>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

namespace Kdos
{

class BoxListModel;
class BoxProfile;
class BoxTool;

class NewBox : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("one per application")

    /* ── what can be started from ───────────────────────────────────── */
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY basesChanged)
    /* Why the list may be short, "" when it is whole. */
    Q_PROPERTY(QString basesError READ basesError NOTIFY basesChanged)
    /* {id, title, base, size, present} */
    Q_PROPERTY(QVariantList distributions READ distributions NOTIFY basesChanged)
    /* {name, title}: every box with a base, and those a clone copies whole. */
    Q_PROPERTY(QVariantList boxes READ boxes NOTIFY basesChanged)
    Q_PROPERTY(QVariantList wholeBoxes READ wholeBoxes NOTIFY basesChanged)

    Q_PROPERTY(Source source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QString distribution READ distribution WRITE setDistribution NOTIFY sourceChanged)
    Q_PROPERTY(QString fromBox READ fromBox WRITE setFromBox NOTIFY sourceChanged)
    Q_PROPERTY(QString file READ file NOTIFY sourceChanged)
    Q_PROPERTY(QString image READ image WRITE setImage NOTIFY sourceChanged)
    Q_PROPERTY(bool sourceReady READ sourceReady NOTIFY sourceChanged)
    Q_PROPERTY(QString sourceProblem READ sourceProblem NOTIFY sourceChanged)
    Q_PROPERTY(QString sourceText READ sourceText NOTIFY sourceChanged)
    /* It shares the session: a distribution or an image, not a pack. */
    Q_PROPERTY(bool development READ isDevelopment NOTIFY sourceChanged)

    /* ── name and settings ──────────────────────────────────────────── */
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY nameChanged)
    Q_PROPERTY(bool nameReady READ nameReady NOTIFY nameChanged)
    Q_PROPERTY(QString nameProblem READ nameProblem NOTIFY nameChanged)
    Q_PROPERTY(QString titleProblem READ titleProblem NOTIFY nameChanged)
    /* A removed box of this name left settings that can be used again. */
    Q_PROPERTY(bool nameKept READ nameKept NOTIFY nameChanged)
    /* A deleted box of this name left files the new one would take over. */
    Q_PROPERTY(bool nameHasData READ nameHasData NOTIFY nameChanged)
    Q_PROPERTY(QQmlPropertyMap *values READ values CONSTANT)
    Q_PROPERTY(QObject *settings READ settings CONSTANT)
    /* What the box may reach, one sentence a line. */
    Q_PROPERTY(QStringList reachText READ reachText NOTIFY settingsChanged)

    /* ── the summary ────────────────────────────────────────────────── */
    Q_PROPERTY(bool checking READ isChecking NOTIFY checkChanged)
    Q_PROPERTY(bool checked READ isChecked NOTIFY checkChanged)
    Q_PROPERTY(bool pull READ pull NOTIFY checkChanged)
    Q_PROPERTY(QString downloadText READ downloadText NOTIFY checkChanged)
    Q_PROPERTY(QString freeText READ freeText NOTIFY checkChanged)
    /* {title, text, detail, action, actionText}, or empty. */
    Q_PROPERTY(QVariantMap checkProblem READ checkProblem NOTIFY checkChanged)
    Q_PROPERTY(bool online READ isOnline NOTIFY onlineChanged)
    Q_PROPERTY(bool canCreate READ canCreate NOTIFY checkChanged)

    Q_PROPERTY(Kdos::CreateJob *job READ job CONSTANT)
    Q_PROPERTY(bool removing READ isRemoving NOTIFY removingChanged)
    /* Why the box a failed job left could not be removed, or "". */
    Q_PROPERTY(QString removeProblem READ removeProblem NOTIFY removingChanged)

public:
    enum Source {
        Distribution,
        Software, /* another box's base, empty */
        Clone,    /* another box, with what was written in it */
        File,
        Image,
    };
    Q_ENUM(Source)

    explicit NewBox(BoxListModel *list, QObject *parent = nullptr);

    bool isLoaded() const;
    QString basesError() const;
    QVariantList distributions() const;
    QVariantList boxes() const;
    QVariantList wholeBoxes() const;
    Source source() const;
    void setSource(Source source);
    QString distribution() const;
    void setDistribution(const QString &id);
    QString fromBox() const;
    void setFromBox(const QString &box);
    QString file() const;
    QString image() const;
    void setImage(const QString &reference);
    bool sourceReady() const;
    QString sourceProblem() const;
    QString sourceText() const;
    bool isDevelopment() const;
    QString name() const;
    void setName(const QString &name);
    QString title() const;
    void setTitle(const QString &title);
    bool nameReady() const;
    QString nameProblem() const;
    QString titleProblem() const;
    bool nameKept() const;
    bool nameHasData() const;
    QQmlPropertyMap *values() const;
    QObject *settings() const;
    QStringList reachText() const;
    bool isChecking() const;
    bool isChecked() const;
    bool pull() const;
    QString downloadText() const;
    QString freeText() const;
    QVariantMap checkProblem() const;
    bool isOnline() const;
    bool canCreate() const;
    CreateJob *job() const;
    bool isRemoving() const;
    QString removeProblem() const;

    /* An empty form and a fresh list of what there is, unless a box is being
     * made: that job is what the window then shows. */
    Q_INVOKABLE void begin();
    Q_INVOKABLE void chooseFile(const QUrl &file);
    /* Asks kdos-box what the create would do. */
    Q_INVOKABLE void check();
    Q_INVOKABLE void create();
    /* The box a removed one's settings describe, as they are. */
    Q_INVOKABLE void createKept();
    /* The last create again, word for word. */
    Q_INVOKABLE void retry();
    /* Deletes the box a failed job left, and its data with it only when the
     * job made that too. */
    Q_INVOKABLE void removeLeft();
    /* The network may have changed since the last look. */
    Q_INVOKABLE void retryOnline();

    /* The words after `kdos-box`, without the options. Public for the
     * tests. */
    QStringList words() const;
    /* The tests have no network to take away. */
    void setOnlineProbe(std::function<bool()> probe);
    static QVariantMap parseBases(const QString &json);
    static QString imageProblem(const QString &reference);

Q_SIGNALS:
    void basesChanged();
    void sourceChanged();
    void nameChanged();
    void settingsChanged();
    void checkChanged();
    void onlineChanged();
    void removingChanged();

private:
    void loadBases();
    void sourceEdited();
    void forgetCheck();
    void suggestName();
    QString baseOf(const QString &box) const;
    QStringList plannedStages() const;
    void run(const QStringList &args, const QStringList &stages);

    BoxListModel *m_list;
    BoxTool *m_tool;
    BoxProfile *m_settings;
    CreateJob *m_job;
    std::function<bool()> m_online;

    QVariantMap m_bases;
    bool m_loaded = false;
    QString m_basesError;

    Source m_source = Distribution;
    QString m_distribution;
    QString m_fromBox;
    QString m_file;
    QString m_image;
    /* What the settings were last started from, so that a change of source
     * that does not change them keeps the person's edits. */
    QString m_settingsFrom;

    QString m_name;
    bool m_nameTyped = false;
    QString m_title;

    bool m_checking = false;
    bool m_checked = false;
    bool m_pull = false;
    qint64 m_bytes = 0;
    QVariantMap m_checkProblem;
    int m_checkSerial = 0;
    bool m_hadData = false;
    bool m_hadProfile = false;
    QStringList m_lastArgs;
    QStringList m_lastStages;
    bool m_removing = false;
    QString m_removeProblem;
};

}
