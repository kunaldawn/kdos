/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   windowstree — what a Windows volume holds that a person would bring along
 *
 * Read off the disk's own directories: no registry is parsed. Windows keeps
 * the English names on disk whatever language it speaks, and compares them
 * without regard to case, which Linux does not, so every name here is found
 * by child().
 *
 * A PERSON'S FOLDER MAY BE IN TWO PLACES. OneDrive's folder backup moves
 * Desktop, Documents and Pictures under the OneDrive folder and leaves the
 * plain ones behind, often with older files in them, so both are taken and
 * the copy puts them in the one folder here.
 */

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace Kdos
{

struct WinFolder {
    QString id; // documents, pictures, music, videos, desktop, downloads
    QStringList sources; // one, or two with OneDrive's
};

struct WinBrowser {
    QString id; // chrome, edge, brave, vivaldi, opera, chromium
    QString name; // the product's name
    QStringList bookmarks; // one file for each of its profiles
};

struct WinUser {
    QString name; // the folder under Users
    QString path;
    QList<WinFolder> folders;
    QList<WinBrowser> browsers;
    QString firefoxProfile; // the one Firefox opened by default, or empty
};

struct WinTree {
    QList<WinUser> users;
    QStringList networks; // Wi-Fi names; their keys are encrypted to Windows
    bool hibernated = false; // hiberfil.sys holds a session, not only a boot
};

/* The entry of `dir` whose name is `name` in any case: its path, or empty.
 * A symbolic link, which is how a junction reads, is never one. */
QString child(const QString &dir, const QString &name);

WinTree readTree(const QString &root);

}
