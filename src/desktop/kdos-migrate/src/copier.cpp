/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   copier — see copier.h
 */

#include "copier.h"

#include <QDateTime>
#include <QFile>
#include <QtEndian>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <memory>
#include <strings.h>

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/xattr.h>
#include <unistd.h>

namespace Kdos
{

namespace
{

constexpr quint32 AttrReparse = 0x400;
constexpr quint32 AttrOffline = 0x1000;
constexpr quint32 AttrEncrypted = 0x4000;
constexpr quint32 AttrRecallOnOpen = 0x40000;
constexpr quint32 AttrRecallOnData = 0x400000;

/* Deeper than any real tree, and short of the stack. */
constexpr int MaxDepth = 200;
constexpr size_t Chunk = 1 << 20;

struct Fd {
    int fd = -1;
    explicit Fd(int f)
        : fd(f)
    {
    }
    ~Fd()
    {
        if (fd >= 0) {
            ::close(fd);
        }
    }
    Q_DISABLE_COPY_MOVE(Fd)
};

QList<QByteArray> listing(const QByteArray &dir, int *error)
{
    QList<QByteArray> out;
    DIR *d = ::opendir(dir.constData());
    *error = 0;
    if (!d) {
        *error = errno;
        return out;
    }
    errno = 0;
    while (const dirent *e = ::readdir(d)) {
        if (std::strcmp(e->d_name, ".") != 0 && std::strcmp(e->d_name, "..") != 0) {
            out << QByteArray(e->d_name);
        }
        errno = 0;
    }
    *error = errno;
    ::closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}

ssize_t readAll(int fd, char *buf, size_t n)
{
    size_t got = 0;
    while (got < n) {
        const ssize_t r = ::read(fd, buf + got, n - got);
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r < 0) {
            return -1;
        }
        if (r == 0) {
            break;
        }
        got += size_t(r);
    }
    return ssize_t(got);
}

/* 1 the same bytes, 0 not, -1 either cannot be read. */
int sameBytes(const QByteArray &a, const QByteArray &b, const std::atomic<bool> &cancel)
{
    const Fd fa(::open(a.constData(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW));
    const Fd fb(::open(b.constData(), O_RDONLY | O_CLOEXEC));
    if (fa.fd < 0 || fb.fd < 0) {
        return -1;
    }
    const auto ba = std::make_unique<char[]>(Chunk);
    const auto bb = std::make_unique<char[]>(Chunk);
    while (!cancel) {
        const ssize_t na = readAll(fa.fd, ba.get(), Chunk);
        const ssize_t nb = readAll(fb.fd, bb.get(), Chunk);
        if (na < 0 || nb < 0) {
            return -1;
        }
        if (na != nb || std::memcmp(ba.get(), bb.get(), size_t(na)) != 0) {
            return 0;
        }
        if (na == 0) {
            return 1;
        }
    }
    return -1;
}

/* "a.tar" with n 0 is itself, 1 "a (from Windows).tar", 2 "a (from Windows
 * 2).tar". The name is cut where the longer one would not fit, never inside
 * a UTF-8 sequence. */
QByteArray candidate(const QByteArray &name, int n)
{
    if (n == 0) {
        return name;
    }
    const QByteArray tag = n == 1 ? QByteArrayLiteral(" (from Windows)") : " (from Windows " + QByteArray::number(n) + ')';
    qsizetype dot = name.lastIndexOf('.');
    if (dot <= 0 || name.size() - dot > 16) {
        dot = name.size();
    }
    QByteArray stem = name.left(dot);
    const QByteArray ext = name.mid(dot);
    const qsizetype room = 255 - tag.size() - ext.size();
    if (stem.size() > room) {
        qsizetype cut = room;
        while (cut > 0 && (uchar(stem.at(cut)) & 0xc0) == 0x80) {
            --cut;
        }
        stem.truncate(cut);
    }
    return stem + tag + ext;
}

/* `from` to `to` only if `to` does not exist. */
int renameNew(const QByteArray &from, const QByteArray &to)
{
    if (::syscall(SYS_renameat2, AT_FDCWD, from.constData(), AT_FDCWD, to.constData(), 1u /* RENAME_NOREPLACE */) == 0) {
        return 0;
    }
    if (errno != EINVAL && errno != ENOSYS) {
        return -1;
    }
    /* A filesystem without the flag: a hard link fails on a taken name too. */
    if (::link(from.constData(), to.constData()) == 0) {
        ::unlink(from.constData());
        return 0;
    }
    return -1;
}

QString text(const QByteArray &path)
{
    return QFile::decodeName(path);
}

}

quint32 ntfsAttributes(const QByteArray &path)
{
    char v[4];
    if (::lgetxattr(path.constData(), "system.ntfs_attrib", v, sizeof(v)) != ssize_t(sizeof(v))) {
        return 0;
    }
    return qFromUnaligned<quint32>(v);
}

qint64 freeBytes(const QByteArray &dir)
{
    struct statvfs v;
    if (::statvfs(dir.constData(), &v) != 0) {
        return -1;
    }
    return qint64(v.f_bavail) * qint64(v.f_frsize);
}

Copier::Copier(QObject *parent)
    : QObject(parent)
    , m_attributes(ntfsAttributes)
{
    /* Asked once and here, on the thread that made this: the only way to
     * read the mask is to set it. */
    const mode_t mask = ::umask(022);
    ::umask(mask);
    m_mode = 0666 & ~mask;
}

void Copier::setAttributeReader(AttributeReader reader)
{
    m_attributes = std::move(reader);
}

void Copier::cancel()
{
    m_cancel = true;
}

void Copier::reset()
{
    m_cancel = false;
}

Copier::Kind Copier::classify(const QByteArray &path, const char *name) const
{
    /* Explorer's own bookkeeping, and Office's lock files. */
    if (strcasecmp(name, "desktop.ini") == 0 || strcasecmp(name, "thumbs.db") == 0 || strncmp(name, "~$", 2) == 0) {
        return Skip;
    }
    struct stat st;
    if (::lstat(path.constData(), &st) != 0) {
        return File; /* the copy says why it cannot be read */
    }
    if (!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)) {
        return Skip;
    }
    const quint32 a = m_attributes(path);
    const bool online = a & (AttrOffline | AttrRecallOnOpen | AttrRecallOnData);
    if (S_ISDIR(st.st_mode)) {
        return online ? PartDirectory : Directory;
    }
    if (online) {
        return Online;
    }
    if ((a & AttrReparse) && st.st_size > 0 && st.st_blocks == 0) {
        return Online;
    }
    return (a & AttrEncrypted) ? Encrypted : File;
}

void Copier::count(const QByteArray &from, CopyTotals &t, int depth)
{
    int err = 0;
    const QList<QByteArray> names = listing(from, &err);
    for (const QByteArray &n : names) {
        if (m_cancel) {
            return;
        }
        const QByteArray p = from + '/' + n;
        const Kind k = classify(p, n.constData());
        if ((k == Directory || k == PartDirectory) && depth < MaxDepth) {
            count(p, t, depth + 1);
        } else if (k == File) {
            struct stat st;
            ++t.files;
            if (::lstat(p.constData(), &st) == 0) {
                t.bytes += st.st_size;
            }
        }
    }
}

CopyTotals Copier::totals(const QList<CopyItem> &items)
{
    CopyTotals t;
    for (const CopyItem &i : items) {
        count(i.from, t, 0);
    }
    return t;
}

void Copier::tick(const CopyReport &r, const QByteArray &name, bool force)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    /* A window cannot show more, and a million small files would otherwise
     * queue a million events. */
    if (force || now - m_lastTick >= 100) {
        m_lastTick = now;
        Q_EMIT progress(r.copied + r.already, r.bytes + m_partial, text(name));
    }
}

void Copier::copyFile(const QByteArray &from, const QByteArray &dir, const QByteArray &name, CopyReport &r)
{
    const auto fail = [&](int e) {
        r.failed << text(from) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(e));
    };
    const Fd in(::open(from.constData(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW));
    struct stat st;
    if (in.fd < 0 || ::fstat(in.fd, &st) != 0) {
        fail(errno);
        return;
    }

    /* The first name that is free, or that already holds these bytes. */
    int n = 0;
    QByteArray to;
    for (;; ++n) {
        struct stat have;
        to = dir + '/' + candidate(name, n);
        if (::lstat(to.constData(), &have) != 0) {
            if (errno == ENOENT) {
                break;
            }
            fail(errno);
            return;
        }
        if (S_ISREG(have.st_mode) && have.st_size == st.st_size) {
            const int same = sameBytes(from, to, m_cancel);
            if (m_cancel) {
                return;
            }
            if (same < 0) {
                fail(EIO);
                return;
            }
            if (same == 1) {
                ++r.already;
                r.bytes += st.st_size;
                return;
            }
        }
        if (n == 999) {
            fail(EEXIST);
            return;
        }
    }

    QByteArray tmp = dir + "/.kdos-migrate-XXXXXX";
    const Fd out(::mkostemp(tmp.data(), O_CLOEXEC));
    if (out.fd < 0) {
        const int e = errno;
        r.full = r.full || e == ENOSPC || e == EDQUOT;
        fail(e);
        return;
    }
    const auto buf = std::make_unique<char[]>(Chunk);
    int err = 0;
    qint64 done = 0;
    while (!err) {
        if (m_cancel) {
            ::unlink(tmp.constData());
            m_partial = 0;
            return;
        }
        const ssize_t got = readAll(in.fd, buf.get(), Chunk);
        if (got < 0) {
            err = errno;
        }
        if (got <= 0) {
            break;
        }
        for (ssize_t at = 0; at < got;) {
            const ssize_t w = ::write(out.fd, buf.get() + at, size_t(got - at));
            if (w < 0 && errno == EINTR) {
                continue;
            }
            if (w <= 0) {
                err = w < 0 ? errno : EIO;
                break;
            }
            at += w;
        }
        done += got;
        m_partial = done;
        tick(r, name);
    }
    if (!err && done != st.st_size) {
        err = EIO;
    }
    if (!err) {
        /* A Windows volume has no modes, so the file takes the ones a new
         * document gets: nothing brought across is executable. */
        ::fchmod(out.fd, m_mode);
        const struct timespec times[2] = {st.st_atim, st.st_mtim};
        ::futimens(out.fd, times);
        while (renameNew(tmp, to) != 0) {
            if (errno != EEXIST || ++n > 999) {
                err = errno;
                break;
            }
            to = dir + '/' + candidate(name, n);
        }
    }
    m_partial = 0;
    if (err) {
        ::unlink(tmp.constData());
        r.full = r.full || err == ENOSPC || err == EDQUOT;
        fail(err);
        return;
    }
    ++r.copied;
    r.renamed += n > 0;
    r.bytes += done;
}

void Copier::copyTree(const QByteArray &from, const QByteArray &to, CopyReport &r, int depth)
{
    int err = 0;
    const QList<QByteArray> names = listing(from, &err);
    if (err) {
        r.failed << text(from) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(err));
    }
    for (const QByteArray &n : names) {
        if (m_cancel || r.full) {
            return;
        }
        const QByteArray p = from + '/' + n;
        switch (classify(p, n.constData())) {
        case Skip:
            break;
        case Online:
            r.online << text(p);
            break;
        case Encrypted:
            r.encrypted << text(p);
            break;
        case File:
            copyFile(p, to, n, r);
            tick(r, n);
            break;
        case PartDirectory:
            r.online << text(p);
            [[fallthrough]];
        case Directory: {
            if (depth >= MaxDepth) {
                r.failed << text(p) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(ELOOP));
                break;
            }
            /* A folder that is here already is added to; a file that has
             * the folder's name is stepped around. */
            QByteArray d;
            int e = 0;
            for (int k = 0; k < 1000; ++k) {
                struct stat st;
                d = to + '/' + candidate(n, k);
                e = 0;
                if (::mkdir(d.constData(), 0777) == 0) {
                    break;
                }
                e = errno;
                if (e != EEXIST) {
                    break;
                }
                if (::stat(d.constData(), &st) == 0 && S_ISDIR(st.st_mode)) {
                    e = 0;
                    break;
                }
            }
            if (e) {
                r.full = r.full || e == ENOSPC || e == EDQUOT;
                r.failed << text(p) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(e));
                break;
            }
            copyTree(p, d, r, depth + 1);
            break;
        }
        }
    }
}

CopyReport Copier::run(const QList<CopyItem> &items)
{
    CopyReport r;
    m_partial = 0;
    m_lastTick = 0;
    for (const CopyItem &i : items) {
        if (m_cancel || r.full) {
            break;
        }
        struct stat st;
        if (::stat(i.to.constData(), &st) != 0 && ::mkdir(i.to.constData(), 0777) != 0) {
            r.failed << text(i.to) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(errno));
            continue;
        }
        copyTree(i.from, i.to, r, 0);
    }
    /* What is reported as copied is on the disk, not in memory: the next
     * thing a person may do is erase the volume it came from. */
    for (const CopyItem &i : items) {
        /* Each of them: one of these folders may be on a disk of its own. */
        const Fd d(::open(i.to.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
        if (d.fd >= 0 && ::syncfs(d.fd) != 0) {
            r.failed << text(i.to) + QLatin1String(": ") + QString::fromLocal8Bit(std::strerror(errno));
        }
    }
    r.cancelled = m_cancel;
    tick(r, QByteArray(), true);
    return r;
}

}
