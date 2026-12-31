/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-settingsd — encrypted DNS: the two files, and what may go in them
 *
 * dnscrypt-proxy listens on 127.0.0.54 and asks a DNS-over-HTTPS server.
 * NetworkManager's dnsmasq stays the machine's one resolver and is told to
 * use the proxy for every name no private domain, VPN or .local rule claims.
 *
 *   <etc>/kdos/encrypted-dns.toml
 *       the proxy's configuration. 41_encrypted-dns.sh starts the proxy when
 *       it exists; its first line names the choice it was written from.
 *   <etc>/NetworkManager/conf.d/50-kdos-encrypted-dns.conf
 *       sends dnsmasq's general queries to the proxy.
 *
 * ON IS THE SECOND FILE. It is what moves the lookups, so a machine holding
 * only the first reports off, which is where its lookups go.
 *
 * THERE IS NO FALLBACK. The proxy down means names do not resolve; a resolver
 * that quietly went back to the network's servers would leave the setting
 * reading on.
 *
 * No sd-bus here, so testing/fixtures/settingsd/unit.c links it anywhere.
 * ---------------------------------
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kbase.h"
#include "settingsd.h"

#define KS_PATH 4096
#define MARK "# provider="

static bool id_ok(const char *s)
{
	size_t n = strlen(s);

	if (!n || n >= sizeof(((KsDnsProvider *)0)->id))
		return false;
	for (; *s; s++)
		if (!islower((unsigned char)*s) && !isdigit((unsigned char)*s) &&
		    *s != '-')
			return false;
	return true;
}

/* Base64url and the scheme only: the stamp is written between quotes in the
 * proxy's configuration. */
static bool stamp_ok(const char *s)
{
	if (strncmp(s, "sdns://", 7) || !s[7])
		return false;
	for (s += 7; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '-' && *s != '_')
			return false;
	return true;
}

int ks_dns_providers(KsDnsProvider out[KS_DNS_PROVIDERS])
{
	char p[KS_PATH], *buf, *save = NULL;
	int n = 0;

	if (!ks_share_path(p, sizeof(p), "kdos/dns-providers") ||
	    !(buf = kb_read_whole(p, NULL)))
		return 0;
	for (char *l = strtok_r(buf, "\n", &save); l && n < KS_DNS_PROVIDERS;
	     l = strtok_r(NULL, "\n", &save)) {
		KsDnsProvider *v = &out[n];
		char *f[5];
		int k = 0;

		if (*l == '#')
			continue;
		while (k < 5 && l)
			f[k++] = strsep(&l, "\t");
		if (k != 5 || !id_ok(f[0]) || !strcmp(f[0], KS_DNS_AUTO) ||
		    !stamp_ok(f[2]) || !stamp_ok(f[3]) || !ks_text_ok(f[1]) ||
		    !ks_text_ok(f[4]))
			continue;
		kb_strlcpy(v->id, f[0], sizeof(v->id));
		kb_strlcpy(v->name, f[1], sizeof(v->name));
		kb_strlcpy(v->stamp4, f[2], sizeof(v->stamp4));
		kb_strlcpy(v->stamp6, f[3], sizeof(v->stamp6));
		kb_strlcpy(v->text, f[4], sizeof(v->text));
		n++;
	}
	free(buf);
	return n;
}

bool ks_dns_known(const char *id)
{
	KsDnsProvider v[KS_DNS_PROVIDERS];
	int n = ks_dns_providers(v);

	if (!strcmp(id, KS_DNS_AUTO))
		return n > 0;
	for (int i = 0; i < n; i++)
		if (!strcmp(v[i].id, id))
			return true;
	return false;
}

const char *ks_dns_unavailable(void)
{
	KsDnsProvider v[KS_DNS_PROVIDERS];
	char p[KS_PATH];

	if (!kb_have_prog("dnscrypt-proxy") || !ks_dns_providers(v))
		return "proxy";
	/* With NetworkManager off there is no dnsmasq to point at the proxy. */
	if (!kb_have_prog("NetworkManager") ||
	    (ks_etc_path(p, sizeof(p), "service.disabled/networkmanager") &&
	     kb_path_exists(p)))
		return "networkmanager";
	return "";
}

static bool proxy_conf(char *p, size_t n)
{
	return ks_etc_path(p, n, "kdos/encrypted-dns.toml");
}

static bool nm_conf(char *p, size_t n)
{
	return ks_etc_path(p, n,
			   "NetworkManager/conf.d/50-kdos-encrypted-dns.conf");
}

void ks_dns_current(char *out, size_t n)
{
	char p[KS_PATH], *buf;

	kb_strlcpy(out, "", n);
	if (!nm_conf(p, sizeof(p)) || !kb_path_exists(p) ||
	    !proxy_conf(p, sizeof(p)) || !(buf = kb_read_whole(p, NULL)))
		return;
	if (!strncmp(buf, MARK, strlen(MARK))) {
		char *id = buf + strlen(MARK);

		id[strcspn(id, "\n")] = 0;
		if (id_ok(id))
			kb_strlcpy(out, id, n);
	}
	free(buf);
}

/* The marker `service disable encrypted-dns` leaves. rcS skips a service that
 * has one, so a proxy started now would stay down at the next boot with every
 * lookup still pointed at it. */
static int clear_marker(void)
{
	char p[KS_PATH];

	if (!ks_etc_path(p, sizeof(p), "service.disabled/encrypted-dns"))
		return -1;
	return unlink(p) == 0 || errno == ENOENT ? 0 : -1;
}

int ks_dns_write_proxy(const char *id)
{
	KsDnsProvider v[KS_DNS_PROVIDERS];
	int n = ks_dns_providers(v), used = 0, r;
	bool all = !strcmp(id, KS_DNS_AUTO);
	char p[KS_PATH], dir[KS_PATH];
	KbBuf b = { 0 };

	if (!proxy_conf(p, sizeof(p)) || !ks_etc_path(dir, sizeof(dir), "kdos"))
		return -1;
	/* Port 53 is bound as root before user_name is taken on. The servers
	 * are the stamps below, so no server list is downloaded, and nothing is
	 * looked up in the clear: a stamp carries its server's address. The
	 * probe is a route lookup and sends no packet; it holds the proxy for
	 * up to a minute until there is a network, because one that starts
	 * without looks for its servers again only every ten seconds. It is
	 * given an address of each family, because on a network with IPv6
	 * alone an IPv4 one is never routed and the wait would run out. */
	kb_buf_printf(&b, MARK "%s\n"
		"# Written by kdos-settingsd from System Settings, Encrypted DNS;\n"
		"# the next change there replaces the file.\n"
		"listen_addresses = ['" KS_DNS_ADDR ":53']\n"
		"user_name = 'nobody'\n"
		"ipv4_servers = true\n"
		"ipv6_servers = true\n"
		"require_nofilter = false\n"
		"ignore_system_dns = true\n"
		"netprobe_address = '9.9.9.9:53,[2620:fe::fe]:53'\n"
		"netprobe_timeout = 60\n"
		"lb_strategy = 'first'\n"
		"cache = false\n"
		"log_level = 2\n"
		"server_names = [", id);
	for (int i = 0; i < n; i++)
		if (all || !strcmp(v[i].id, id))
			kb_buf_printf(&b, "%s'%s', '%s-ipv6'",
				      used++ ? ", " : "", v[i].id, v[i].id);
	kb_buf_str(&b, "]\n\n[static]\n");
	for (int i = 0; i < n; i++)
		if (all || !strcmp(v[i].id, id))
			kb_buf_printf(&b, "[static.'%s']\nstamp = '%s'\n"
				      "[static.'%s-ipv6']\nstamp = '%s'\n",
				      v[i].id, v[i].stamp4, v[i].id,
				      v[i].stamp6);
	if (!used) {
		kb_buf_free(&b);
		errno = ENOENT;
		return -1;
	}
	kb_mkdir_p(dir);
	r = clear_marker();
	if (r == 0)
		r = kb_write_file_atomic(p, b.p);
	kb_buf_free(&b);
	return r;
}

int ks_dns_write_nm(void)
{
	char p[KS_PATH], dir[KS_PATH];

	if (!nm_conf(p, sizeof(p)) ||
	    !ks_etc_path(dir, sizeof(dir), "NetworkManager/conf.d"))
		return -1;
	kb_mkdir_p(dir);
	/* prefer: a VPN's domains, a network's private names and the .local
	 * rule keep their own servers, and everything else goes to the proxy. */
	return kb_write_file_atomic(p,
		"# Written by kdos-settingsd while encrypted DNS is on; System\n"
		"# Settings, Encrypted DNS, removes it.\n"
		"[global-dns]\n"
		"resolve-mode=prefer\n"
		"\n"
		"[global-dns-domain-*]\n"
		"servers=" KS_DNS_ADDR "\n");
}

int ks_dns_remove_nm(void)
{
	char p[KS_PATH];

	if (!nm_conf(p, sizeof(p)))
		return -1;
	return unlink(p) == 0 || errno == ENOENT ? 0 : -1;
}

int ks_dns_remove_proxy(void)
{
	char p[KS_PATH];

	if (!proxy_conf(p, sizeof(p)))
		return -1;
	return unlink(p) == 0 || errno == ENOENT ? 0 : -1;
}
