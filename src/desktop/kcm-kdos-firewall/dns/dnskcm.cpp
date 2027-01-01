/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kcm_kdos_dns — System Settings → Networking → Encrypted DNS
 *
 * Who answers this computer's name lookups. The services, the proxy and the
 * network's configuration are kdos-settingsd's; this page holds one choice
 * until Apply and asks the daemon over io.kdos.Dns1. No authActionName, for
 * the reason firewallkcm.cpp gives.
 */

#include <KPluginFactory>
#include <KQuickConfigModule>

#include <QDBusConnection>

#include "dnscontroller.h"

namespace Kdos
{

class DnsKcm : public KQuickConfigModule
{
    Q_OBJECT
    Q_PROPERTY(Kdos::DnsController *controller READ controller CONSTANT)

public:
    DnsKcm(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
        , m_controller(new DnsController(QDBusConnection::systemBus(), this))
    {
        setButtons(Help | Apply | Default);
        connect(m_controller, &DnsController::providerChanged, this, &DnsKcm::sync);
        connect(m_controller, &DnsController::stateChanged, this, &DnsKcm::sync);
    }

    DnsController *controller() const
    {
        return m_controller;
    }

    void load() override
    {
        KQuickConfigModule::load();
        m_controller->load();
    }

    /* The base class would mark the page saved at once; it is saved when
     * the state read back from the daemon says so, which sync() reports. */
    void save() override
    {
        m_controller->apply();
    }

    void defaults() override
    {
        m_controller->defaults();
    }

private:
    void sync()
    {
        setNeedsSave(m_controller->isDirty() && !m_controller->applying());
        setRepresentsDefaults(m_controller->representsDefaults());
    }

    DnsController *m_controller;
};

} // namespace Kdos

K_PLUGIN_CLASS_WITH_JSON(Kdos::DnsKcm, "kcm_kdos_dns.json")

#include "dnskcm.moc"
