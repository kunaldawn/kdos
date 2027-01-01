/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   healthcontroller — run `kdos doctor --json` and `kdos hardware --json`,
 *   and hold what they found
 *
 * kinfocenter's own pages run a command through CommandOutputContext and
 * show its text. That class is kinfocenter's private library, with no header
 * installed and a note that it may not be linked to, and plain text cannot
 * mark a failed check as one. So this keeps the same shape — a program and
 * its arguments, ready, error and explanation, a filter, refresh — and reads
 * doctor's JSON records instead, one row per check.
 *
 * EXIT 0 AND 1 ARE BOTH A REPORT: doctor exits 1 when any check warned, and
 * that is the report the page exists to show. Anything else, a report that
 * does not parse, or a program that cannot be started is an error, said with
 * what doctor wrote to stderr.
 *
 * THE DEVICES COME AFTER THE CHECKS. `kdos hardware` runs once doctor has
 * reported, and the page is ready when both have. It exits 0 for any report,
 * a broken device included, so another status is a failure; that is said in
 * one row under the devices' heading and never hides doctor's checks.
 *
 * SAVE A BUG REPORT runs `kdos report`, which writes one redacted text file
 * into the home and prints its path as its one line on stdout; the page
 * shows that path and opens its folder. Its own failure is said apart from
 * doctor's, so a report that could not be written never hides the checks.
 */

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include "doctormodel.h"

class QProcess;

namespace Kdos
{

class HealthController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *checks READ checks CONSTANT)
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    Q_PROPERTY(QString error READ error NOTIFY resultChanged)
    Q_PROPERTY(QString explanation READ explanation NOTIFY resultChanged)
    Q_PROPERTY(int warnings READ warnings NOTIFY resultChanged)
    Q_PROPERTY(int passed READ passed NOTIFY resultChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY resultChanged)
    Q_PROPERTY(int total READ total NOTIFY resultChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(QString text READ text NOTIFY resultChanged)
    Q_PROPERTY(QString advice READ advice NOTIFY resultChanged)
    Q_PROPERTY(bool reporting READ reporting NOTIFY reportChanged)
    Q_PROPERTY(QString reportPath READ reportPath NOTIFY reportChanged)
    Q_PROPERTY(QString reportError READ reportError NOTIFY reportChanged)

public:
    /* `program` empty is `kdos` from PATH, then /usr/local/bin/kdos. */
    explicit HealthController(const QString &program = QString(), QObject *parent = nullptr);
    ~HealthController() override;

    QAbstractItemModel *checks() const;
    DoctorModel *report() const;
    bool ready() const;
    QString error() const;
    QString explanation() const;
    int warnings() const;
    int passed() const;
    int skipped() const;
    int total() const;
    QString filter() const;
    void setFilter(const QString &filter);
    QString text() const;
    QString advice() const;

    QString program() const;
    QStringList arguments() const;

    bool reporting() const;
    QString reportPath() const;
    QString reportError() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void copyToClipboard() const;
    Q_INVOKABLE void saveReport();
    Q_INVOKABLE void showReport() const;

Q_SIGNALS:
    void readyChanged();
    void resultChanged();
    void filterChanged();
    void reportChanged();

private:
    void finish(int exitCode, bool crashed, const QByteArray &out, const QByteArray &err);
    void readDevices();
    void devicesRead(const QByteArray &out, const QString &failure);
    void done();
    void setError(const QString &error, const QString &explanation);

    QString m_program;
    DoctorModel *m_model;
    DoctorFilterModel *m_filtered;
    QProcess *m_process = nullptr;
    bool m_ready = false;
    bool m_again = false;
    QString m_error;
    QString m_explanation;
    QString m_filter;
    QProcess *m_report = nullptr;
    QString m_reportPath;
    QString m_reportError;
};

} // namespace Kdos
