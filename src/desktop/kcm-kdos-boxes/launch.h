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
 * Starting another program's window from this one.
 *
 * THROUGH KIO, FOR THE ACTIVATION TOKEN. KWin raises a window only for a
 * program that shows it was asked for, and a program that already runs (System
 * Settings, the Boxes application) would otherwise answer behind the window
 * that asked it. The program and its arguments stay a list.
 */

#pragma once

#include <QString>
#include <QStringList>

#include <functional>

class QObject;

namespace Kdos
{

/* `desktopName` is the started program's desktop entry, without its suffix.
 * `done` gets "" or why it did not start. */
void launchProgram(QObject *parent, const QString &program, const QStringList &args, const QString &desktopName, std::function<void(const QString &error)> done);

}
