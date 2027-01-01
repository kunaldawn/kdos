/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   browsers — bookmarks and Firefox profiles from Windows
 *
 * A Chromium browser keeps its bookmarks in a JSON file anything can read and
 * its passwords, cookies and payment cards encrypted to the Windows account
 * (DPAPI), which nothing outside that account can. So the bookmarks come and
 * the rest is said not to.
 *
 * Firefox encrypts nothing to Windows: its logins open with the key4.db
 * beside them, so its profile comes with its passwords. It is made a NEW
 * profile here and never merged into one that exists, and it is made the one
 * that opens only when there was none.
 */

#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace Kdos
{

/* The bookmarks of one Chromium "Bookmarks" file as the Netscape HTML every
 * browser imports, `count` of them, under a heading of `title`; empty when
 * the file is not one or holds none. */
QByteArray chromiumBookmarksHtml(const QByteArray &json, const QString &title, int *count);

/* Where Firefox keeps profiles.ini: ~/.mozilla/firefox when it exists, else
 * $XDG_CONFIG_HOME/mozilla/firefox, as Firefox itself decides. */
QString firefoxRoot(const QString &home, const QString &configHome);

struct FirefoxResult {
    bool ok = false;
    bool isDefault = false; // it is what Firefox opens
    QString name; // of the profile
    QString error;
};

/* The Windows profile at `from` as a new profile under `root`. Firefox must
 * not be running from `root`: it writes profiles.ini when it exits. */
FirefoxResult importFirefoxProfile(const QString &from, const QString &root, const QString &wanted);

/* A profile of `root` some Firefox has open. */
bool firefoxRunning(const QString &root);

}
