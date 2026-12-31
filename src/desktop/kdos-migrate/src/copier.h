/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   copier — a person's Windows files into their folders here
 *
 * NOTHING HERE IS EVER REPLACED. A file whose name is taken by one with the
 * same bytes is counted as already here, which is what makes a second run
 * after an interrupted one finish the first; a file whose name is taken by
 * different bytes goes in beside it as "name (from Windows).ext". A copy is
 * written under a hidden temporary name and takes its own only when it is
 * whole, so a cancelled or failed run leaves no half file.
 *
 * WHAT IS NOT COPIED IS SAID. A OneDrive file kept online only is a name and
 * a size with no bytes behind it, and reads as zeros or not at all; a copy of
 * it would be a file that looks saved and is empty. NTFS marks it, and it is
 * listed by name instead. So is a file encrypted by Windows (EFS), whose key
 * is in the account that made it, and any file that fails to read.
 *
 * A symbolic link is what a junction reads as. Windows puts several in every
 * profile ("My Documents" inside Documents) that lead back up the tree, and
 * none is followed.
 *
 * Paths are bytes throughout: a name NTFS holds need not be one QString can
 * give back unchanged.
 */

#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

namespace Kdos
{

struct CopyItem {
    QByteArray from; // a directory
    QByteArray to; // the directory its contents go into
};

struct CopyTotals {
    qint64 files = 0;
    qint64 bytes = 0;
};

struct CopyReport {
    qint64 copied = 0;
    qint64 already = 0;
    qint64 renamed = 0; // of copied, those given "(from Windows)"
    qint64 bytes = 0;
    QStringList online; // OneDrive files with no bytes on this disk
    QStringList encrypted;
    QStringList failed; // "path: reason"
    bool cancelled = false;
    bool full = false; // this disk filled up, and the run stopped

    [[nodiscard]] bool complete() const
    {
        return !cancelled && !full && failed.isEmpty() && online.isEmpty() && encrypted.isEmpty();
    }
};

/* The NTFS file attributes of `path`, or 0 where the filesystem has none. */
quint32 ntfsAttributes(const QByteArray &path);

/* Bytes a person may still write under `dir`, -1 when it cannot be asked. */
qint64 freeBytes(const QByteArray &dir);

class Copier : public QObject
{
    Q_OBJECT

public:
    using AttributeReader = std::function<quint32(const QByteArray &)>;

    explicit Copier(QObject *parent = nullptr);

    void setAttributeReader(AttributeReader reader);

    /* What run() would find to copy. Safe to call from another thread than
     * run()'s, and stopped by cancel() like it. */
    CopyTotals totals(const QList<CopyItem> &items);
    CopyReport run(const QList<CopyItem> &items);

    void cancel();
    void reset(); // before a run that may follow a cancelled one

Q_SIGNALS:
    void progress(qint64 files, qint64 bytes, const QString &name);

private:
    /* PartDirectory: OneDrive keeps some of what is in it online only. What
     * is on the disk is copied, and the folder is listed. */
    enum Kind { Skip, Directory, PartDirectory, File, Online, Encrypted };
    Kind classify(const QByteArray &path, const char *name) const;
    void count(const QByteArray &from, CopyTotals &t, int depth);
    void copyTree(const QByteArray &from, const QByteArray &to, CopyReport &r, int depth);
    void copyFile(const QByteArray &from, const QByteArray &dir, const QByteArray &name, CopyReport &r);
    void tick(const CopyReport &r, const QByteArray &name, bool force = false);

    AttributeReader m_attributes;
    std::atomic<bool> m_cancel{false};
    uint m_mode = 0644; // of a copied file
    qint64 m_lastTick = 0;
    qint64 m_partial = 0; // bytes of the file being copied
};

}
