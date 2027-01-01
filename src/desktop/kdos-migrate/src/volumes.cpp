/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   volumes — see volumes.h
 */

#include "volumes.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{

using Properties = QHash<QByteArray, QByteArray>;

/* Partition types Windows gives those that hold no files of a person's: its
 * recovery environment and its reserved partition. */
bool isToolPartition(const Properties &p, const QString &label)
{
    const QByteArray type = p["ID_PART_ENTRY_TYPE"].toLower();
    if (type == "de94bba4-06d1-4d40-a16a-bfd50179d6ac" || type == "e3c9e316-0b5c-4db8-817d-f92df00215ae" || type == "0x27") {
        return true;
    }
    return label.compare("System Reserved"_L1, Qt::CaseInsensitive) == 0 || label.compare("Recovery"_L1, Qt::CaseInsensitive) == 0
        || label.compare("WinRE tools"_L1, Qt::CaseInsensitive) == 0;
}

/* udev's \x20 in a property and the kernel's \040 in a mount table. */
QByteArray unescaped(const QByteArray &s)
{
    QByteArray out;
    for (qsizetype i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 3 < s.size()) {
            bool ok = false;
            const int c = s[i + 1] == 'x' ? s.mid(i + 2, 2).toInt(&ok, 16) : s.mid(i + 1, 3).toInt(&ok, 8);
            if (ok && c > 0 && c < 256) {
                out += char(c);
                i += 3;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

QHash<QByteArray, QString> mountPoints(const QByteArray &mounts)
{
    QHash<QByteArray, QString> out;
    const QList<QByteArray> lines = mounts.split('\n');
    for (const QByteArray &l : lines) {
        const QList<QByteArray> w = l.split(' ');
        if (w.size() > 1 && !out.contains(w[0])) {
            out.insert(w[0], QFile::decodeName(unescaped(w[1])));
        }
    }
    return out;
}

}

QList<WinVolume> parseVolumes(const QByteArray &udevDb, const QByteArray &mounts, const QString &sysBlock)
{
    QList<WinVolume> out;
    const QHash<QByteArray, QString> where = mountPoints(mounts);
    const QList<QByteArray> records = QByteArray(udevDb).replace('\r', "").replace("\n\n", QByteArray(1, '\0')).split('\0');
    for (const QByteArray &record : records) {
        Properties p;
        const QList<QByteArray> lines = record.split('\n');
        for (const QByteArray &l : lines) {
            const qsizetype eq = l.indexOf('=');
            if (l.startsWith("E: ") && eq > 3) {
                p.insert(l.mid(3, eq - 3), l.mid(eq + 1));
            }
        }
        if (p["SUBSYSTEM"] != "block") {
            continue;
        }
        const QByteArray type = p["ID_FS_TYPE"].toLower();
        const QByteArray name = p["DEVNAME"].mid(p["DEVNAME"].lastIndexOf('/') + 1);
        const QString label = QString::fromUtf8(unescaped(p["ID_FS_LABEL_ENC"]));
        WinVolume w;
        w.bitlocker = type == "bitlocker";
        if ((!w.bitlocker && !type.startsWith("ntfs")) || name.isEmpty() || isToolPartition(p, label)) {
            continue;
        }
        const QString sys = sysBlock + u'/' + QString::fromLatin1(name);
        /* What a helper that is still closing has made: its mapping, and its
         * loop device, whose backing file is a disk and not an image. */
        QFile backing(sys + "/loop/backing_file"_L1);
        if (p["DM_NAME"].startsWith("kdos-migrate-") || (backing.open(QIODevice::ReadOnly) && backing.readAll().startsWith("/dev/"))) {
            continue;
        }
        if (w.bitlocker && !QDir(sys + "/holders"_L1).isEmpty(QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot)) {
            continue;
        }
        w.device = QString::fromLatin1(name);
        w.label = label;
        w.model = QString::fromUtf8(unescaped(p["ID_MODEL_ENC"])).simplified();
        QFile size(sys + "/size"_L1);
        if (size.open(QIODevice::ReadOnly)) {
            /* In 512-byte sectors, whatever the disk's own are. */
            w.size = size.readAll().trimmed().toLongLong() * 512;
        }
        w.mountPoint = where.value(p["DEVNAME"], where.value("/dev/mapper/" + p["DM_NAME"]));
        out.append(w);
    }
    /* The largest first: on a machine with one Windows that is the one. */
    std::stable_sort(out.begin(), out.end(), [](const WinVolume &a, const WinVolume &b) {
        return a.size > b.size;
    });
    return out;
}

QString bitlockerKey(const QString &typed)
{
    static const QRegularExpression separators(u"[\\s\\-\u2010-\u2015]"_s);
    static const QRegularExpression digits(u"^[0-9]{48}$"_s);
    QString bare = typed;
    bare.remove(separators);
    if (!digits.match(bare).hasMatch()) {
        return typed;
    }
    QStringList groups;
    for (int i = 0; i < 48; i += 6) {
        groups << bare.mid(i, 6);
    }
    return groups.join(u'-');
}

VolumeSession::VolumeSession(QObject *parent)
    : QObject(parent)
    , m_command{u"pkexec"_s, QStringLiteral(KDOS_MIGRATE_HELPER), u"open"_s}
{
}

VolumeSession::~VolumeSession()
{
    if (m_process) {
        m_process->disconnect(this);
        m_process->closeWriteChannel();
        /* Long enough for an unmount; the helper finishes it alone if not,
         * since a helper that is root cannot be killed from here. */
        if (!m_process->waitForFinished(3000)) {
            m_process->setParent(nullptr);
        }
    }
}

void VolumeSession::setCommand(const QStringList &command)
{
    m_command = command;
}

QString VolumeSession::path() const
{
    return m_path;
}

bool VolumeSession::busy() const
{
    return m_process && m_path.isEmpty();
}

void VolumeSession::open(const QString &device, const QString &key)
{
    if (m_process) {
        return;
    }
    m_out.clear();
    m_path.clear();
    m_process = new QProcess(this);
    m_process->setProgram(m_command.value(0));
    m_process->setArguments(m_command.mid(1) << device);
    connect(m_process, &QProcess::finished, this, &VolumeSession::onFinished);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &VolumeSession::onOutput);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            const QString why = m_process->errorString();
            m_process->deleteLater();
            m_process = nullptr;
            Q_EMIT failed(Failed, why);
        }
    });
    m_process->start();
    /* Gone already when no process could be made at all. */
    if (!m_process) {
        return;
    }
    /* One line, always: the helper waits for it. */
    QByteArray line = bitlockerKey(key).toUtf8();
    line.replace('\n', QByteArray());
    m_process->write(line + '\n');
    line.fill('\0');
}

void VolumeSession::close()
{
    if (!m_process) {
        return;
    }
    QProcess *p = m_process;
    m_process = nullptr;
    m_path.clear();
    p->disconnect(this);
    connect(p, &QProcess::finished, p, &QObject::deleteLater);
    p->closeWriteChannel();
}

void VolumeSession::onOutput()
{
    m_out += m_process->readAllStandardOutput();
    const qsizetype nl = m_out.indexOf('\n');
    if (nl < 0 || !m_path.isEmpty()) {
        return;
    }
    const QByteArray line = m_out.left(nl);
    if (line.startsWith("ready ")) {
        m_path = QString::fromLocal8Bit(line.mid(6));
        Q_EMIT ready(m_path);
    }
}

void VolumeSession::onFinished(int code, QProcess::ExitStatus status)
{
    const bool wasOpen = !m_path.isEmpty();
    QString detail = QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed();
    detail = detail.section(u'\n', -1);
    if (detail.startsWith("kdos-migrate-helper: "_L1)) {
        detail = detail.mid(21);
    }
    m_process->deleteLater();
    m_process = nullptr;
    m_path.clear();
    if (wasOpen) {
        Q_EMIT lost();
        return;
    }
    Problem p = Failed;
    if (status == QProcess::NormalExit) {
        /* 126 and 127 are pkexec's own: dismissed, and not authorised. */
        if (code == 126 || code == 127) {
            p = Refused;
        } else if (code >= Failed && code <= NotWindows) {
            p = static_cast<Problem>(code);
        }
    }
    Q_EMIT failed(p, detail);
}

}
