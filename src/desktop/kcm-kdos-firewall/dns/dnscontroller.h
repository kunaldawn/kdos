/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   dnscontroller — io.kdos.Dns1's one setting, loaded and applied
 *
 * The page's logic without the page, so the tests drive what System Settings
 * drives. The bus is a parameter for the same reason.
 *
 * ONE CHOICE: "" is off, "automatic" every service, anything else a
 * service's id. The choices are the daemon's list with those two in front.
 *
 * THE APPLIED STATE IS READ BACK, after a refusal as after a success: the
 * daemon returns to the previous service when a new one does not start, and
 * the page must show what the machine does rather than what was asked for.
 */

#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QVariantList>

#include "polkitcheck.h"

class QDBusError;

namespace Kdos
{

class DnsController : public QObject
{
    Q_OBJECT
    /* {id, name, description} each. */
    Q_PROPERTY(QVariantList choices READ choices NOTIFY stateChanged)
    Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY providerChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool applying READ applying NOTIFY stateChanged)
    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    Q_PROPERTY(QString unavailableReason READ unavailableReason NOTIFY stateChanged)
    Q_PROPERTY(bool canChange READ canChange NOTIFY stateChanged)
    Q_PROPERTY(QString readOnlyReason READ readOnlyReason NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    static QString actionId();

    explicit DnsController(const QDBusConnection &bus, QObject *parent = nullptr);

    QVariantList choices() const;
    QString provider() const;
    void setProvider(const QString &id);
    bool loading() const;
    bool applying() const;
    bool available() const;
    QString unavailableReason() const;
    bool canChange() const;
    QString readOnlyReason() const;
    QString errorMessage() const;

    bool isDirty() const;
    bool representsDefaults() const;

    Q_INVOKABLE void load();
    void apply();
    void defaults();
    Q_INVOKABLE void dismissError();

Q_SIGNALS:
    void stateChanged();
    void providerChanged();
    void errorMessageChanged();
    /* After an apply was answered and the state read back. */
    void applied(bool ok);

private Q_SLOTS:
    void onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void readProperties(bool keepChoice);
    void setError(const QString &message);
    static QString describe(const QDBusError &error);

    QDBusConnection m_bus;
    PolkitCheck *m_polkit;
    QVariantList m_services;
    QString m_applied;
    QString m_wanted;
    QString m_unavailable;
    QString m_failure;
    QString m_error;
    PolkitCheck::Answer m_answer = PolkitCheck::Answer::Unreachable;
    /* Loads started; an answer to an older one is dropped. */
    int m_load = 0;
    int m_pending = 0;
    bool m_answered = false;
    bool m_applying = false;
    bool m_reportApply = false;
    bool m_applyOk = true;
};

} // namespace Kdos
