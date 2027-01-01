/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   programs — what a Windows installer is for, and what to use instead
 *
 * The answer is the file's NAME looked up in windows-programs.tsv, and never
 * its contents: this suggests, so a wrong guess costs a sentence, and nothing
 * here opens or runs the file.
 */

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

namespace Kdos
{

struct ProgramRow {
    enum Lane { Unknown, Port, Box, Web, None };
    QStringList patterns;
    QString program; // on Windows
    Lane lane = Unknown;
    QString target; // a port, a catalogue id or a web app's name
    QString name; // what it is called here
    QString entry; // the desktop entry of a port
    QString note;
};

QList<ProgramRow> parsePrograms(const QByteArray &tsv);

/* The row for `fileName`, or one of lane Unknown. */
ProgramRow programFor(const QList<ProgramRow> &rows, const QString &fileName);

}
