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
 * One box's profile, as the page edits it.
 *
 * READ FROM THE FILE, REPORTED BY kdos-box, WRITTEN BY kdos-box. The values
 * come from ~/.config/kdos/boxes/<box>.conf, read from $HOME/.config and not
 * $XDG_CONFIG_HOME because that is where kdos-appbox and KWin's grant check
 * read it, and two readers resolving it differently is the failure this
 * layout exists to prevent. What each key is enforced by, and every `!`
 * line about a setting that cannot be delivered, come from
 * `kdos-box profile <box>`, which prints them; the page shows each `!` line
 * beside the control it is about. A change is written by
 * `kdos-box profile <box> key=value …` with only the keys that changed, so a
 * key this page does not show keeps whatever it held.
 *
 * Values are normalised exactly as kdos-box's profile_set() reads them, so a
 * hand-written `network = yes` shows as private, which is what it does.
 *
 * SOME KEYS APPLY ONLY WHEN THE BOX IS CREATED. A namespace or a volume
 * cannot be changed on a live container; such a change is written, and the
 * box keeps its old setting until it is removed and created again. The keys
 * are createTimeKeys(); a change to one on a box that has a container is
 * remembered in this page's state file until the box is made again. A change
 * made with `kdos-box profile` reaches the page through the report instead:
 * kdos-box compares the file with the label its container was created with
 * and prints a `!` line naming the keys that differ, which staleKeys()
 * holds. The "Recreate" banner shows both. For a container whose label
 * records what it was made with (the report's `created = matches` or
 * `differs`), the report is authoritative: applyReport() drops every
 * remembered key it does not name, so a key set back in a terminal leaves
 * the banner too. A container with no label keeps the page's memory.
 */

#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QQmlPropertyMap>
#include <QString>
#include <QStringList>
#include <QValidator>
#include <QVariantMap>

namespace Kdos
{

/* ~/.config/kdos/boxes, from $HOME. */
QString boxProfileDir();

class BoxProfile : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY loaded)
    Q_PROPERTY(bool described READ isDescribed NOTIFY loaded)
    Q_PROPERTY(QQmlPropertyMap *values READ values CONSTANT)
    Q_PROPERTY(QQmlPropertyMap *mechanisms READ mechanisms CONSTANT)
    Q_PROPERTY(QQmlPropertyMap *notes READ notes CONSTANT)
    Q_PROPERTY(QStringList generalNotes READ generalNotes NOTIFY notesChanged)
    Q_PROPERTY(bool notesLoaded READ notesLoaded NOTIFY notesChanged)
    Q_PROPERTY(QStringList staleKeys READ staleKeys NOTIFY notesChanged)
    Q_PROPERTY(QStringList otherGrants READ otherGrants NOTIFY loaded)
    /* The grants the profile file names, whatever the page has ticked. */
    Q_PROPERTY(QStringList savedGrants READ savedGrants NOTIFY loaded)
    Q_PROPERTY(bool dirty READ isDirty NOTIFY dirtyChanged)
    Q_PROPERTY(bool atDefaults READ isAtDefaults NOTIFY dirtyChanged)
    Q_PROPERTY(QStringList pendingRecreate READ pendingRecreate NOTIFY pendingChanged)
    Q_PROPERTY(int cpuCount READ cpuCount CONSTANT)

public:
    explicit BoxProfile(QObject *parent = nullptr);

    /* The keys the page edits, in the order kdos-box writes them. */
    static QStringList editableKeys();
    /* The keys a running container cannot take. */
    static QStringList createTimeKeys();
    /* kdos-box's profile_defaults(), typed, for a box made from `base`, or,
     * in a profile with no base, from `image`: `processes` defaults to its
     * lane's, private for a pack box and a store box and shared for a
     * development box. */
    static QVariantMap defaultValues(const QString &base = QString(), const QString &image = QString());
    /* The grant names KWin's sandbox policy knows, in the order written. */
    static QStringList grantVocabulary();

    /* A file's text for one key, read the way profile_set() reads it. */
    static QVariant normalize(const QString &key, const QString &raw);
    /* A typed value spelled for `kdos-box profile <box> key=<this>`. */
    static QString spell(const QString &key, const QVariant &value);
    static int parseMemoryMiB(const QString &raw);
    static QString memorySpelling(int mib);
    static int parseCpuTenths(const QString &raw);
    static QString cpuSpelling(int tenths);
    static int parseDurationSeconds(const QString &raw);

    /* Parses `kdos-box profile <box>` output into mechanisms and notes,
     * and, when it reports a labelled container, drops this box's pending
     * keys that the report does not name as differing. The notes and
     * mechanisms keep kdos-box's words exactly; markup() is how the page
     * shows them. */
    void applyReport(const QString &report);

    /* kdos-box's terminal text as rich text for a label: escaped, with each
     * `quoted` word and each key=value set in code, and, for a sentence, its
     * first word capitalised. The words stay kdos-box's, so the page and a
     * prompt never disagree. */
    static QString markup(const QString &text, bool sentence);
    Q_INVOKABLE QString noteMarkup(const QString &text) const;
    Q_INVOKABLE QString mechanismMarkup(const QString &text) const;
    /* Reads the profile file; the report is applied separately. */
    void loadFile(const QString &name);
    /* The settings of a box that does not exist yet: every value at the
     * default a box made from `base` gets, so changedArguments() is what a
     * create has to be told. */
    void startNew(const QString &base);

    QString name() const;
    bool isDescribed() const;
    QQmlPropertyMap *values() const;
    QQmlPropertyMap *mechanisms() const;
    QQmlPropertyMap *notes() const;
    QStringList generalNotes() const;
    bool notesLoaded() const;
    /* The create-time keys the report says the container was not made
     * with, as kdos-box names them in its `!` line; empty when it prints
     * none. */
    QStringList staleKeys() const;
    /* The `!` line kdos-box prints for a profile written after its box was
     * created. */
    static bool isRecreateNote(const QString &note);
    QStringList otherGrants() const;
    QStringList savedGrants() const;
    bool isDirty() const;
    bool isAtDefaults() const;

    QStringList changedKeys() const;
    /* `key=value` words for the keys that changed. */
    QStringList changedArguments() const;

    void resetToDefaults();
    void discardEdits();

    /* The page's own memory of create-time changes not yet applied. */
    QStringList pendingRecreate() const;
    /* Read the state file again after recordPendingRecreate or
     * dropPendingRecreate wrote this box's keys. */
    void reloadPending();
    /* Record create-time keys for a box, whichever box the page shows: a
     * save that finishes after the page has moved to another box still
     * records its keys. */
    static void recordPendingRecreate(const QString &box, const QStringList &keys);
    /* Forget these pending keys of a box: a write set them back to what
     * its container was made with. */
    static void dropPendingRecreate(const QString &box, const QStringList &keys);
    /* The keys a `kdos-box profile` write says are back at the values the
     * container was made with ("memory, cpus are what the box was created
     * with"). kdos-box says so only for a container whose label records
     * those values. */
    static QStringList keysBackToCreated(const QString &output);
    void clearPendingRecreate();
    /* Forget the pending keys once the box has been made since they were
     * recorded, or has no container any more. */
    void reconcilePending(bool hasContainer, const QDateTime &created);

    int cpuCount() const;

    /* For the spin boxes: what they show, and what a typed text means. */
    Q_INVOKABLE QString formatDuration(int seconds) const;
    Q_INVOKABLE QString formatMemory(int mib) const;
    Q_INVOKABLE QString formatCpus(int tenths) const;
    Q_INVOKABLE int memoryFromText(const QString &text) const;
    Q_INVOKABLE int durationFromText(const QString &text) const;
    Q_INVOKABLE int cpusFromText(const QString &text) const;
    Q_INVOKABLE QString formatPids(int n) const;
    Q_INVOKABLE int pidsFromText(const QString &text) const;
    /* The validator of the spin box for `key` (memory, cpus, pids or
     * autostop): see LimitValidator. One per key, owned by the profile. */
    Q_INVOKABLE QValidator *limitValidator(const QString &key);

Q_SIGNALS:
    void loaded();
    void notesChanged();
    void dirtyChanged();
    void pendingChanged();

private:
    void setValues(const QVariantMap &v);
    void recomputeDirty();
    void loadPending();
    void savePending(const QStringList &keys, const QDateTime &since);

    QString m_name;
    /* The profile's `base` and `image`, which the page does not edit and
     * the lane's defaults follow. */
    QString m_base;
    QString m_image;
    bool m_described = false;
    QVariantMap m_saved;
    QStringList m_otherGrants;
    QQmlPropertyMap *m_values;
    QQmlPropertyMap *m_mechanisms;
    QQmlPropertyMap *m_notes;
    QStringList m_generalNotes;
    bool m_notesLoaded = false;
    QStringList m_staleKeys;
    bool m_dirty = false;
    bool m_atDefaults = true;
    QStringList m_pending;
    QDateTime m_pendingSince;
    QHash<QString, QValidator *> m_validators;
};

/* A limit spin box's text is final only in the form the spin box shows it
 * in, its value's own spelling ("512.0 MiB", "2 cores", "5 minutes"):
 * anything else is Intermediate. qqc2-desktop-style's SpinBox takes a value
 * on every keystroke whose text is Acceptable and then redraws the text in
 * that spelling, so an accept-anything validator turned "5" into "5.0 MiB"
 * under the cursor and the next key made it unreadable. Return or leaving
 * the field asks fixup() for the spelling of what was typed, which is
 * Acceptable, and the spin box takes it. */
class LimitValidator : public QValidator
{
    Q_OBJECT

public:
    LimitValidator(const BoxProfile *profile, const QString &key, QObject *parent);
    State validate(QString &input, int &pos) const override;
    void fixup(QString &input) const override;

private:
    QString spelled(const QString &text) const;
    const BoxProfile *m_profile;
    QString m_key;
};

}
