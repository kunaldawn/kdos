/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-settingsd — io.kdos.Dns1, the encrypted DNS switch
 *
 * TWO STEPS IN ONE ORDER. Turning it on starts the proxy before
 * NetworkManager is pointed at it; turning it off points NetworkManager away
 * before the proxy stops. In the other order every lookup between the two
 * would go to an address nobody answers.
 *
 * The choice is an administrator's: it decides who sees the name of every
 * site each account on the machine opens.
 * ---------------------------------
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "kbase.h"
#include "bus.h"

#define A_SET "io.kdos.dns.set"
#define E_UNAVAILABLE "io.kdos.Dns1.Unavailable"

#define SERVICE "encrypted-dns"

#define NM_RELOAD_CONF 1u
#define NM_WAIT (5ULL * 1000000ULL)

/* NetworkManager reads its configuration again and hands dnsmasq the new
 * servers. Not running is not a failure: it reads the files when it starts. */
static int nm_reload(sd_bus_error *err)
{
	sd_bus_message *m = NULL;
	int r;

	r = sd_bus_message_new_method_call(ks_bus(), &m,
		"org.freedesktop.NetworkManager",
		"/org/freedesktop/NetworkManager",
		"org.freedesktop.NetworkManager", "Reload");
	if (r >= 0)
		r = sd_bus_message_set_auto_start(m, 0);
	if (r >= 0)
		r = sd_bus_message_append(m, "u", NM_RELOAD_CONF);
	if (r >= 0)
		r = sd_bus_call(ks_bus(), m, NM_WAIT, err, NULL);
	sd_bus_message_unref(m);
	if (r < 0 && (sd_bus_error_has_name(err, SD_BUS_ERROR_SERVICE_UNKNOWN) ||
		      sd_bus_error_has_name(err, SD_BUS_ERROR_NAME_HAS_NO_OWNER))) {
		sd_bus_error_free(err);
		return 0;
	}
	return r < 0 ? r : 0;
}

static void changed(void)
{
	sd_bus_emit_properties_changed(ks_bus(), KS_DNS_PATH, KS_DNS_IF,
				       "Provider", NULL);
}

/* Best effort on every step, and the first failure is the one reported: a
 * half that stayed behind must not keep the other half on. */
static int turn_off(sd_bus_error *err)
{
	bool files = ks_dns_remove_nm() == 0;
	int r = nm_reload(err), s;

	files &= ks_dns_remove_proxy() == 0;
	/* `service stop` fails for a proxy that is already down, which is
	 * what was asked for; only one still running is a failure. */
	s = ks_run("service", "stop", SERVICE, NULL);
	if (s != 0 && ks_run("service", "status", SERVICE, NULL) != 0)
		s = 0;
	changed();
	if (r < 0)
		return r;
	if (!files)
		return sd_bus_error_setf(err, SD_BUS_ERROR_FAILED,
					 "cannot remove the encrypted DNS files");
	if (s != 0)
		return sd_bus_error_setf(err, SD_BUS_ERROR_FAILED,
					 "`service stop " SERVICE "` failed (%d)",
					 s);
	return 0;
}

static int apply_provider(KsAuth *a, sd_bus_error *err)
{
	sd_bus_error undo = SD_BUS_ERROR_NULL;
	char was[KS_DNS_ID];
	int r;

	if (!a->s[0][0])
		return turn_off(err);
	ks_dns_current(was, sizeof(was));
	if (ks_dns_write_proxy(a->s[0]) != 0)
		return sd_bus_error_setf(err, SD_BUS_ERROR_FAILED,
			"cannot write the proxy's configuration: %s",
			strerror(errno));
	/* restart: a running proxy keeps the servers it started with. */
	r = ks_run("service", "restart", SERVICE, NULL);
	if (r != 0) {
		sd_bus_error_setf(err, SD_BUS_ERROR_FAILED,
				  "`service restart " SERVICE "` failed (%d)", r);
		goto undo;
	}
	if (ks_dns_write_nm() != 0) {
		sd_bus_error_setf(err, SD_BUS_ERROR_FAILED,
				  "cannot write NetworkManager's configuration: %s",
				  strerror(errno));
		goto undo;
	}
	r = nm_reload(err);
	if (r < 0)
		goto undo;
	changed();
	return 0;

undo:
	/* Back to the provider that was on, or to off: a switch that failed
	 * must not leave a machine whose names do not resolve. */
	if (was[0] && ks_dns_known(was) && ks_dns_write_proxy(was) == 0 &&
	    ks_run("service", "restart", SERVICE, NULL) == 0)
		nm_reload(&undo);
	else
		turn_off(&undo);
	sd_bus_error_free(&undo);
	return -EIO;
}

static int m_set_provider(sd_bus_message *m, void *u, sd_bus_error *err)
{
	char cur[KS_DNS_ID];
	const char *id, *why;
	int inter, r;
	KsAuth *a;

	(void)u;
	r = sd_bus_message_read(m, "sb", &id, &inter);
	if (r < 0)
		return r;
	if (*id && !ks_dns_known(id))
		return sd_bus_error_setf(err, SD_BUS_ERROR_INVALID_ARGS,
					 "no such encrypted DNS service");
	why = ks_dns_unavailable();
	if (*id && *why)
		return sd_bus_error_setf(err, E_UNAVAILABLE,
			!strcmp(why, "proxy") ? "dnscrypt-proxy is not installed"
			: "NetworkManager does not manage this machine's network");
	ks_dns_current(cur, sizeof(cur));
	if (!strcmp(cur, id))
		return sd_bus_reply_method_return(m, NULL);
	a = ks_auth_new(m, apply_provider, inter);
	kb_strlcpy(a->s[0], id, sizeof(a->s[0]));
	return ks_auth_run(a, A_SET);
}

static int m_list(sd_bus_message *m, void *u, sd_bus_error *err)
{
	KsDnsProvider v[KS_DNS_PROVIDERS];
	int n = ks_dns_providers(v), r;
	sd_bus_message *reply = NULL;

	(void)u, (void)err;
	r = sd_bus_message_new_method_return(m, &reply);
	if (r >= 0)
		r = sd_bus_message_open_container(reply, 'a', "(sss)");
	for (int i = 0; i < n && r >= 0; i++)
		r = sd_bus_message_append(reply, "(sss)", v[i].id, v[i].name,
					  v[i].text);
	if (r >= 0)
		r = sd_bus_message_close_container(reply);
	if (r >= 0)
		r = sd_bus_send(NULL, reply, NULL);
	sd_bus_message_unref(reply);
	return r;
}

static int get_prop(sd_bus *bus, const char *path, const char *iface,
		    const char *prop, sd_bus_message *reply, void *userdata,
		    sd_bus_error *err)
{
	char cur[KS_DNS_ID];

	(void)bus, (void)path, (void)iface, (void)userdata, (void)err;
	if (!strcmp(prop, "Unavailable"))
		return sd_bus_message_append(reply, "s", ks_dns_unavailable());
	ks_dns_current(cur, sizeof(cur));
	return sd_bus_message_append(reply, "s", cur);
}

static const sd_bus_vtable dns_vtable[] = {
	SD_BUS_VTABLE_START(0),
	SD_BUS_PROPERTY("Provider", "s", get_prop, 0,
			SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
	SD_BUS_PROPERTY("Unavailable", "s", get_prop, 0, 0),
	SD_BUS_METHOD("SetProvider", "sb", NULL, m_set_provider,
		      SD_BUS_VTABLE_UNPRIVILEGED),
	SD_BUS_METHOD("ListProviders", "", "a(sss)", m_list,
		      SD_BUS_VTABLE_UNPRIVILEGED),
	SD_BUS_VTABLE_END
};

int ks_dns_add(sd_bus *bus)
{
	return sd_bus_add_object_vtable(bus, NULL, KS_DNS_PATH, KS_DNS_IF,
					dns_vtable, NULL);
}
