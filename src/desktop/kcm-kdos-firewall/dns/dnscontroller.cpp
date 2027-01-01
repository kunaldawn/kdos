/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   dnscontroller — io.kdos.Dns1's one setting, loaded and applied
 */

#include "dnscontroller.h"

#include <KLocalizedString>

#include <QDBusArgument>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantMap>

namespace Kdos
{

namespace
{
constexpr int ReadTimeoutMs = 5000;
/* A change waits on a person typing a password into polkit's prompt. */
constexpr int SetTimeoutMs = 5 * 60 * 1000;

const QString Service = QStringLiteral("io.kdos.Dns1");
const QString Path = QStringLiteral("/io/kdos/Dns1");
const QString Properties = QStringLiteral("org.freedesktop.DBus.Properties");

QVariantMap choice(const QString &id, const QString &name, const QString &description)
{
    return {{QStringLiteral("id"), id}, {QStringLiteral("name"), name}, {QStringLiteral("description"), description}};
}
}

QString DnsController::actionId()
{
    return QStringLiteral("io.kdos.dns.set");
}

DnsController::DnsController(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_polkit(new PolkitCheck(bus, actionId(), this))
{
    m_bus.connect(Service, Path, Properties, QStringLiteral("PropertiesChanged"), this, SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    connect(m_polkit, &PolkitCheck::answered, this, [this](PolkitCheck::Answer answer) {
        m_answer = answer;
        Q_EMIT stateChanged();
    });
}

QString DnsController::describe(const QDBusError &error)
{
    switch (error.type()) {
    case QDBusError::ServiceUnknown:
    case QDBusError::NoReply:
    case QDBusError::Timeout:
    case QDBusError::TimedOut:
    case QDBusError::Disconnected:
    case QDBusError::NoServer:
        return i18nc("@info", "kdos-settingsd is not answering on the system bus. Start it with: service start settingsd");
    case QDBusError::AccessDenied:
        return i18nc("@info", "Encrypted DNS was not changed: you may not change it, or the authentication was cancelled.");
    case QDBusError::UnknownMethod:
    case QDBusError::UnknownInterface:
    case QDBusError::UnknownObject:
        return i18nc("@info", "kdos-settingsd on this system has no encrypted DNS interface.");
    default:
        return error.message().isEmpty() ? error.name() : error.message();
    }
}

QVariantList DnsController::choices() const
{
    QVariantList all{
        choice(QString(), i18nc("@option:radio", "Off"), i18nc("@info", "The servers of the network you are on answer, and see every name.")),
        choice(QStringLiteral("automatic"),
               i18nc("@option:radio", "Automatic"),
               i18nc("@info", "Whichever of the services below answers fastest.")),
    };
    all.append(m_services);
    return all;
}

QString DnsController::provider() const
{
    return m_wanted;
}

void DnsController::setProvider(const QString &id)
{
    if (id == m_wanted) {
        return;
    }
    m_wanted = id;
    Q_EMIT providerChanged();
}

bool DnsController::loading() const
{
    return m_pending > 0;
}

bool DnsController::applying() const
{
    return m_applying;
}

/* With encrypted DNS on, the page stays usable whatever is missing, because
 * turning it off is then the way back to a working network. */
bool DnsController::available() const
{
    return m_answered && m_failure.isEmpty() && (m_unavailable.isEmpty() || !m_applied.isEmpty());
}

QString DnsController::unavailableReason() const
{
    if (!m_failure.isEmpty()) {
        return m_failure;
    }
    if (m_unavailable == QLatin1String("proxy")) {
        return i18nc("@info", "The dnscrypt-proxy package is not installed.");
    }
    if (m_unavailable == QLatin1String("networkmanager")) {
        return i18nc("@info", "NetworkManager is turned off, and encrypted DNS works through it.");
    }
    return m_unavailable;
}

bool DnsController::canChange() const
{
    return available() && (m_answer == PolkitCheck::Answer::Yes || m_answer == PolkitCheck::Answer::Challenge);
}

QString DnsController::readOnlyReason() const
{
    if (!available() || loading() || canChange()) {
        return QString();
    }
    return m_answer == PolkitCheck::Answer::No ? i18nc("@info", "Only an administrator may change encrypted DNS.")
                                               : i18nc("@info", "polkit is not answering, so nothing can be changed here.");
}

QString DnsController::errorMessage() const
{
    return m_error;
}

bool DnsController::isDirty() const
{
    return m_wanted != m_applied;
}

bool DnsController::representsDefaults() const
{
    return m_wanted.isEmpty();
}

void DnsController::load()
{
    m_polkit->check();
    readProperties(false);
}

void DnsController::readProperties(bool keepChoice)
{
    const int load = ++m_load;
    m_pending = 2;
    Q_EMIT stateChanged();

    const auto finish = [this] {
        if (--m_pending > 0) {
            return;
        }
        m_answered = true;
        Q_EMIT stateChanged();
        Q_EMIT providerChanged();
        if (m_reportApply) {
            m_reportApply = false;
            Q_EMIT applied(m_applyOk);
        }
    };

    m_failure.clear();
    QDBusMessage get = QDBusMessage::createMethodCall(Service, Path, Properties, QStringLiteral("GetAll"));
    get << Service;
    auto *state = new QDBusPendingCallWatcher(m_bus.asyncCall(get, ReadTimeoutMs), this);
    connect(state, &QDBusPendingCallWatcher::finished, this, [this, load, keepChoice, finish](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (load != m_load) {
            return;
        }
        const QDBusPendingReply<QVariantMap> reply = *w;
        if (reply.isError()) {
            m_failure = describe(reply.error());
        } else {
            m_unavailable = reply.value().value(QStringLiteral("Unavailable")).toString();
            m_applied = reply.value().value(QStringLiteral("Provider")).toString();
            if (!keepChoice) {
                m_wanted = m_applied;
            }
        }
        finish();
    });

    const QDBusMessage list = QDBusMessage::createMethodCall(Service, Path, Service, QStringLiteral("ListProviders"));
    auto *services = new QDBusPendingCallWatcher(m_bus.asyncCall(list, ReadTimeoutMs), this);
    connect(services, &QDBusPendingCallWatcher::finished, this, [this, load, finish](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (load != m_load) {
            return;
        }
        const QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != QLatin1String("a(sss)")) {
            if (m_failure.isEmpty()) {
                m_failure = describe(w->error());
            }
        } else {
            m_services.clear();
            const QDBusArgument rows = reply.arguments().constFirst().value<QDBusArgument>();
            rows.beginArray();
            while (!rows.atEnd()) {
                QString id;
                QString name;
                QString description;
                rows.beginStructure();
                rows >> id >> name >> description;
                rows.endStructure();
                m_services.append(choice(id, name, description));
            }
            rows.endArray();
        }
        finish();
    });
}

void DnsController::apply()
{
    if (m_applying || !isDirty()) {
        return;
    }
    m_applying = true;
    setError(QString());
    Q_EMIT stateChanged();

    QDBusMessage call = QDBusMessage::createMethodCall(Service, Path, Service, QStringLiteral("SetProvider"));
    call << m_wanted << true;
    call.setInteractiveAuthorizationAllowed(true);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, SetTimeoutMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<> reply = *w;
        m_applying = false;
        m_applyOk = !reply.isError();
        if (reply.isError()) {
            setError(describe(reply.error()));
        }
        m_reportApply = true;
        readProperties(false);
    });
}

void DnsController::defaults()
{
    setProvider(QString());
}

void DnsController::dismissError()
{
    setError(QString());
}

void DnsController::setError(const QString &message)
{
    if (message != m_error) {
        m_error = message;
        Q_EMIT errorMessageChanged();
    }
}

/* A change made elsewhere is read at once; a choice not applied yet stays. */
void DnsController::onPropertiesChanged(const QString &interface, const QVariantMap &, const QStringList &)
{
    if (interface == Service && !m_applying && !m_reportApply) {
        readProperties(isDirty());
    }
}

} // namespace Kdos
