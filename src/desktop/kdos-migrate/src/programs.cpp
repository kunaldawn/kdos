/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   programs — see programs.h
 */

#include "programs.h"

#include <QFileInfo>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Kdos
{

QList<ProgramRow> parsePrograms(const QByteArray &tsv)
{
    QList<ProgramRow> out;
    const QStringList lines = QString::fromUtf8(tsv).split(u'\n');
    for (const QString &l : lines) {
        if (l.isEmpty() || l.startsWith(u'#')) {
            continue;
        }
        const QStringList f = l.split(u'\t');
        if (f.size() != 7) {
            continue;
        }
        ProgramRow r;
        r.patterns = f[0].split(u'|', Qt::SkipEmptyParts);
        r.program = f[1];
        r.lane = f[2] == "port"_L1 ? ProgramRow::Port : f[2] == "box"_L1 ? ProgramRow::Box : f[2] == "web"_L1 ? ProgramRow::Web : ProgramRow::None;
        r.target = f[3];
        r.name = f[4];
        r.entry = f[5];
        r.note = f[6];
        out << r;
    }
    return out;
}

ProgramRow programFor(const QList<ProgramRow> &rows, const QString &fileName)
{
    static const QRegularExpression separators(u"[ _.+-]+"_s);
    static const QRegularExpression suffix(u"\\.(exe|msi|msix|appx|bat|cmd)$"_s, QRegularExpression::CaseInsensitiveOption);
    QString name = QFileInfo(fileName).fileName();
    name.remove(suffix);
    name.replace(separators, u" "_s);
    name = name.trimmed();
    for (const ProgramRow &r : rows) {
        for (QString p : r.patterns) {
            p.replace(separators, u" "_s);
            const QRegularExpression re(QRegularExpression::wildcardToRegularExpression(p, QRegularExpression::NonPathWildcardConversion),
                                        QRegularExpression::CaseInsensitiveOption);
            /* "npp *" also names a file that is only "npp". */
            if (re.match(name).hasMatch() || re.match(name + u' ').hasMatch()) {
                return r;
            }
        }
    }
    return {};
}

}
