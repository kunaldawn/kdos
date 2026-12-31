/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos hardware — each device of this machine, and whether it works
 *
 *   kdos hardware [--json] [--all]
 *
 *   [ ok ] Wi-Fi: Intel Wi-Fi 6E AX211, driver iwlwifi
 *          wlan0 is up
 *   [warn] Bluetooth: Marvell 88W8897, driver btusb
 *          its firmware is not installed: firmware-misc
 *
 * A VERDICT RESTS ON A STATE THIS PROGRAM READ, or it is `unchecked`. A
 * bound driver is not such a state: a driver binds to a device it then
 * fails to start. What counts for each kind is what the kernel makes once
 * the device answers:
 *
 *   wifi         a wireless interface that is up and not switched off
 *   bluetooth    a controller that gave its address (one whose firmware
 *                did not load is registered and has none)
 *   ethernet     a network interface
 *   graphics     a render node; a screen alone is `limited`, and so is a
 *                virtual machine's card its host gave no 3D
 *   sound        a card with a stream to play or record, or a MIDI port
 *   camera       a USB camera's video node; a camera on the processor's own
 *                bus makes nodes whether or not a picture can come from
 *                them, so it is `unchecked`
 *   storage      a drive behind the controller
 *   touch, input an input device; a HID device that is no keyboard or mouse
 *                and makes none (a security key, a light controller) is an
 *                other device
 *   battery      a charge reading
 *
 * A fingerprint reader is driven by libfprint and not by the kernel, so
 * libfprint's own lists say whether it is supported and nothing is claimed
 * beyond that. A modem needs a SIM card, and a card reader a card.
 *
 * The verdicts, and the `level` a page draws each at:
 *
 *   works      ok     measured as above
 *   limited    note   works in part; the detail says which part
 *   off        note   a switch (rfkill) holds the radio off
 *   firmware   warn   its firmware is not installed; `port` ships it
 *   no-driver  warn   no driver is bound to it
 *   fault      warn   a driver is bound and the state above is missing
 *   unchecked  skip   nothing measured says either way
 *
 * FIRMWARE is a verdict only beside other evidence, since a driver's list
 * names every chip it supports: either the kernel log says a load for this
 * device failed, or the device does not work and its driver's list holds
 * files of a port that is not installed. The kernel log is root's under
 * kernel.dmesg_restrict; `kernel_log` says whether it was read. A failed
 * load for a device not listed here (a speaker amplifier on I2C) is a row
 * of its own.
 *
 * PCI bridges, sensors and the like are left out; --all lists them,
 * `unchecked`. USB devices are read by interface, one row for each kind a
 * device holds, so a headset and a webcam with a microphone are each two.
 *
 * It only reads, asks nothing over the network and sends nothing.
 *
 * Exit: 0 a report, whatever it says: Welcome Center hands a page a failed
 * command's error text and not its output, so a status that reported a
 * fault would lose the report; 1 no device could be read; 2 usage.
 *
 * $KDOS_FIRMWARE_SYSROOT moves every path read here, the installed firmware
 * and the package database among them. In such a tree /hci/<name> holds the
 * address the Bluetooth ioctl would return.
 * ---------------------------------
 */

#include <ctype.h>
#include <dirent.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "firmware.h"
#include "kdos-tools.h"

/* In the order the report lists them. */
enum {
	HW_WIFI, HW_BLUETOOTH, HW_ETHERNET, HW_MODEM, HW_GRAPHICS, HW_SOUND,
	HW_CAMERA, HW_TOUCH, HW_INPUT, HW_FINGERPRINT, HW_STORAGE, HW_CARD,
	HW_BATTERY, HW_OTHER, HW_NKIND
};

static const struct {
	const char *id, *label;
} KIND[HW_NKIND] = {
	{ "wifi", "Wi-Fi" },
	{ "bluetooth", "Bluetooth" },
	{ "ethernet", "Ethernet" },
	{ "modem", "Mobile broadband" },
	{ "graphics", "Graphics" },
	{ "sound", "Sound" },
	{ "camera", "Camera" },
	{ "touch", "Touchpad or touchscreen" },
	{ "input", "Keyboard or mouse" },
	{ "fingerprint", "Fingerprint reader" },
	{ "storage", "Storage" },
	{ "card-reader", "Card reader" },
	{ "battery", "Battery" },
	{ "other", "Other device" },
};

enum { V_WORKS, V_LIMITED, V_OFF, V_FIRMWARE, V_NODRIVER, V_FAULT, V_UNCHECKED };

static const struct {
	const char *id, *level;
} VERDICT[] = {
	{ "works", "ok" },	 { "limited", "note" },
	{ "off", "note" },	 { "firmware", "warn" },
	{ "no-driver", "warn" }, { "fault", "warn" },
	{ "unchecked", "skip" },
};

#define HW_MODS 16

typedef struct {
	int kind, seq;
	char bus[16], id[96], ids[16];
	char name[256], driver[64];
	char dir[1024];			/* its directory in sysfs */
	char ifs[256];			/* USB: its interfaces, "1-4:1.0 " */
	unsigned cls;			/* PCI class, 24 bits */
	char mods[HW_MODS][64];		/* what would drive it */
	int nmods;
	int verdict;
	char detail[512];
	char port[64];
} HwDev;

typedef struct {
	char dev[96], file[256], port[64];
	int used;
} HwLoad;

static HwDev *g_dev;
static int g_ndev;
static HwLoad *g_load;
static int g_nload;
static int g_klog, g_aliases;
static KdtFwMap g_map;
static char g_kver[128];
static char *g_moddep, *g_modbuiltin, *g_pciids, *g_usbids, *g_fprint;

static const char *under(const char *path)
{
	static char buf[4][1024];
	static int i;
	char *b = buf[i++ & 3];
	snprintf(b, sizeof(buf[0]), "%s%s", kdt_fw_sysroot(), path);
	return b;
}

/* One attribute of a device, "" when it is absent or unreadable. */
static const char *attr(const char *dir, const char *name, char *out, size_t n)
{
	char p[1400];
	int k = snprintf(p, sizeof(p), "%s/%s", dir, name);
	out[0] = 0;
	if (k < 0 || (size_t)k >= sizeof(p) || kb_read_line_file(p, out, n) <= 0)
		out[0] = 0;
	return out;
}

static long attr_num(const char *dir, const char *name, long def)
{
	char v[64], *end;
	attr(dir, name, v, sizeof(v));
	long n = strtol(v, &end, 0);
	return end == v ? def : n;
}

static int has(const char *dir, const char *name)
{
	char p[1400];
	int k = snprintf(p, sizeof(p), "%s/%s", dir, name);
	return k >= 0 && (size_t)k < sizeof(p) && kb_path_exists(p);
}

/* ── what hangs beneath a device ───────────────────────────────────────── */

/* Calls `fn` for every directory beneath `dir`, with its parent's name; a
 * link is never followed (`subsystem`, `driver` and `device` lead back out).
 * A non-zero answer stops the walk and is returned. */
typedef int (*WalkFn)(const char *path, const char *parent, const char *name,
		      void *arg);

static int walk(const char *dir, const char *parent, int depth, WalkFn fn,
		void *arg)
{
	DIR *d = depth > 0 ? opendir(dir) : NULL;
	struct dirent *e;
	int rc = 0;

	if (!d)
		return 0;
	while (!rc && (e = readdir(d))) {
		char p[1400];
		struct stat st;
		if (e->d_name[0] == '.' || !strcmp(e->d_name, "power") ||
		    !strcmp(e->d_name, "queues") ||
		    !strcmp(e->d_name, "statistics"))
			continue;
		if ((size_t)snprintf(p, sizeof(p), "%s/%s", dir, e->d_name) >=
		    sizeof(p))
			continue;
		if (lstat(p, &st) != 0 || !S_ISDIR(st.st_mode))
			continue;
		rc = fn(p, parent, e->d_name, arg);
		if (!rc)
			rc = walk(p, e->d_name, depth - 1, fn, arg);
	}
	closedir(d);
	return rc;
}

#define DEPTH 9

typedef struct {
	const char *parent;	/* the directory's name above it, or NULL */
	const char *prefix;	/* then a digit */
	char path[1400], name[64];
	int n;
} Find;

static int find_cb(const char *path, const char *parent, const char *name,
		   void *arg)
{
	Find *f = arg;
	size_t l = strlen(f->prefix);

	if ((f->parent && strcmp(parent, f->parent)) ||
	    strncmp(name, f->prefix, l) ||
	    (l && !isdigit((unsigned char)name[l])) || strchr(name, '-'))
		return 0;
	/* The lowest name, since a directory is read in no stable order. */
	if (!f->n++ || strcmp(name, f->name) < 0) {
		kb_strlcpy(f->path, path, sizeof(f->path));
		kb_strlcpy(f->name, name, sizeof(f->name));
	}
	return 0;
}

/* How many directories called `<prefix><digit>…` there are in a directory
 * called `parent`, somewhere beneath the device; the first is left in `f`. */
static int find(const HwDev *d, const char *parent, const char *prefix, Find *f)
{
	memset(f, 0, sizeof(*f));
	f->parent = parent;
	f->prefix = prefix;
	walk(d->dir, "", DEPTH, find_cb, f);
	return f->n;
}

/* A network interface: any name, wireless or not as asked. */
typedef struct {
	int wireless;
	char path[1400], name[64];
} FindNet;

static int net_cb(const char *path, const char *parent, const char *name,
		  void *arg)
{
	FindNet *f = arg;
	if (strcmp(parent, "net") ||
	    (has(path, "phy80211") || has(path, "wireless")) != f->wireless)
		return 0;
	kb_strlcpy(f->path, path, sizeof(f->path));
	kb_strlcpy(f->name, name, sizeof(f->name));
	return 1;
}

static int drive_cb(const char *path, const char *parent, const char *name,
		    void *arg)
{
	/* An NVMe namespace, nvme0n1, stands straight under its controller
	 * with no `block` directory between them; its partitions, nvme0n1p1,
	 * stand under it. */
	const char *ns = !strncmp(name, "nvme", 4) ? strchr(name + 4, 'n')
						   : NULL;
	int nvme = ns && ns[1] && !ns[1 + strspn(ns + 1, "0123456789")] &&
		   has(path, "size");
	char plain[64];
	if ((strcmp(parent, "block") && !nvme) || strstr(name, "boot") ||
	    strstr(name, "rpmb"))
		return 0;
	/* With several paths the controller holds nvme0c1n1, a path to the
	 * drive nvme0n1 and no node in /dev. */
	const char *c = nvme ? strchr(name + 4, 'c') : NULL;
	if (c && c < ns) {
		snprintf(plain, sizeof(plain), "%.*s%s", (int)(c - name), name,
			 ns);
		name = plain;
	}
	Find *f = arg;
	if (!f->n++ || strcmp(name, f->name) < 0)
		kb_strlcpy(f->name, name, sizeof(f->name));
	return 0;
}

/* 1 it plays, 2 it records, 4 it carries MIDI. */
static int stream_cb(const char *path, const char *parent, const char *name,
		     void *arg)
{
	int *s = arg;
	size_t l = strlen(name);
	(void)path;
	(void)parent;
	if (l > 4 && !strncmp(name, "pcm", 3))
		*s |= name[l - 1] == 'p' ? 1 : name[l - 1] == 'c' ? 2 : 0;
	if (!strncmp(name, "midi", 4))
		*s |= 4;
	return 0;
}

static int named_cb(const char *path, const char *parent, const char *name,
		    void *arg)
{
	(void)path;
	(void)parent;
	return !strcmp(name, arg);
}

/* ── names ─────────────────────────────────────────────────────────────── */

/* A vendor as a person says it: the bracketed short form when there is one,
 * else without the company's legal tail. */
static void short_vendor(char *v)
{
	static const char *const tail[] = { ", Inc", " Inc.", " Corporation",
					    " Corp", " Co., Ltd", ", Ltd",
					    " Ltd", " Semiconductor",
					    " Technology", " Technologies",
					    " Electronics" };
	char *open = strrchr(v, '['), *close = strrchr(v, ']');
	if (open && close > open + 1) {
		*close = 0;
		memmove(v, open + 1, strlen(open + 1) + 1);
		return;
	}
	for (size_t i = 0; i < sizeof(tail) / sizeof(tail[0]); i++) {
		char *at = strstr(v, tail[i]);
		if (at && at > v)
			*at = 0;
	}
}

/* The vendor and the product out of a pci.ids or usb.ids: `vvvv  Vendor`,
 * then its products as `\tdddd  Product`. */
static void ids_name(const char *text, unsigned ven, unsigned dev, char *out,
		     size_t n)
{
	char want[8], vendor[128] = "";
	size_t len;

	out[0] = 0;
	snprintf(want, sizeof(want), "%04x ", ven);
	for (const char *l = text; l && *l; l = strchr(l, '\n'),
			l = l ? l + 1 : NULL) {
		if (!vendor[0]) {
			if (strncmp(l, want, 5))
				continue;
			len = strcspn(l + 6, "\n");
			snprintf(vendor, sizeof(vendor), "%.*s", (int)len,
				 l + 6);
			short_vendor(vendor);
			kb_strlcpy(out, vendor, n);
			snprintf(want, sizeof(want), "%04x ", dev);
			continue;
		}
		if (*l == '#')
			continue;
		if (*l != '\t')
			return;
		if (l[1] == '\t' || strncmp(l + 1, want, 5))
			continue;
		len = strcspn(l + 7, "\n");
		snprintf(out, n, "%s %.*s", vendor, (int)len, l + 7);
		return;
	}
}

/* ── what a device is ──────────────────────────────────────────────────── */

/* A module's path in the kernel tree, from modules.dep or modules.builtin;
 * the directory a driver lives in says what its device is. */
static int module_path(const char *mod, char *out, size_t n)
{
	const char *text[2] = { g_moddep, g_modbuiltin };

	for (int t = 0; t < 2; t++)
		for (const char *l = text[t], *nl; l && *l; l = nl) {
			size_t len = strcspn(l, ":\n");
			nl = strchr(l, '\n');
			nl = nl ? nl + 1 : NULL;
			char p[512], base[128];
			if (len >= sizeof(p))
				continue;
			memcpy(p, l, len);
			p[len] = 0;
			kb_strlcpy(base, kb_basename(p), sizeof(base));
			char *ko = strstr(base, ".ko");
			if (!ko)
				continue;
			*ko = 0;
			if (kdt_fw_mod_eq(base, mod)) {
				kb_strlcpy(out, p, n);
				return 1;
			}
		}
	return 0;
}

static int kind_of_module(const char *mod)
{
	static const struct {
		const char *part;
		int kind;
	} T[] = {
		{ "/net/wireless/", HW_WIFI },
		{ "/drivers/bluetooth/", HW_BLUETOOTH },
		{ "/net/wwan/", HW_MODEM },
		{ "/net/usb/qmi_wwan", HW_MODEM },
		{ "/net/usb/cdc_mbim", HW_MODEM },
		{ "/net/usb/huawei_cdc_ncm", HW_MODEM },
		{ "/usb/serial/option", HW_MODEM },
		{ "/net/usb/", HW_ETHERNET },
		{ "/net/ethernet/", HW_ETHERNET },
		{ "/gpu/drm/", HW_GRAPHICS },
		{ "/sound/", HW_SOUND },
		/* A remote's receiver, a tuner, and HDMI's control wire. */
		{ "/media/rc/", HW_OTHER },
		{ "/media/cec/", HW_OTHER },
		{ "/media/usb/dvb-", HW_OTHER },
		{ "/media/", HW_CAMERA },
		{ "/misc/cardreader/", HW_CARD },
		{ "/mmc/host/", HW_CARD },
	};
	char p[512];

	if (!module_path(mod, p, sizeof(p)))
		return HW_OTHER;
	for (size_t i = 0; i < sizeof(T) / sizeof(T[0]); i++)
		if (strstr(p, T[i].part))
			return T[i].kind;
	return HW_OTHER;
}

static int kind_of_modules(const HwDev *d)
{
	for (int i = 0; i < d->nmods; i++) {
		int k = kind_of_module(d->mods[i]);
		if (k != HW_OTHER)
			return k;
	}
	return HW_OTHER;
}

static int kind_of_pci(const HwDev *d)
{
	int k = kind_of_modules(d);

	switch (d->cls >> 8) {
	case 0x0280:
		/* A few wired and Bluetooth cards carry this class too; the
		 * driver knows. */
		return k == HW_ETHERNET || k == HW_BLUETOOTH ? k : HW_WIFI;
	case 0x0401:
	case 0x0403:
		return HW_SOUND;
	case 0x0480:
	case 0x0400:
		return k == HW_CAMERA || k == HW_SOUND ? k
		     : (d->cls >> 8) == 0x0480	       ? HW_SOUND
						       : HW_CAMERA;
	case 0x0805:
		return HW_CARD;
	case 0x0d11:
		return HW_BLUETOOTH;
	}
	switch (d->cls >> 16) {
	case 0x01:
		return HW_STORAGE;
	case 0x02:
		return HW_ETHERNET;
	case 0x03:
		return HW_GRAPHICS;
	case 0x04:
		return k;
	case 0x05:
	case 0x06:
	case 0x08:
		return HW_OTHER;
	}
	return k == HW_SOUND ? HW_OTHER : k;
}

/* `dir` is the interface's. HID is also what a security key, a battery
 * backup and a case's lights speak, and those make no input device; protocol
 * 1 is a keyboard and 2 a mouse. */
static int kind_of_usb(const HwDev *d, const char *dir, unsigned cls,
		       unsigned sub, unsigned proto)
{
	Find f = { .parent = "input", .prefix = "input" };

	switch (cls) {
	case 0x01:
		return HW_SOUND;
	case 0x03:
		if (proto != 1 && proto != 2)
			walk(dir, "", DEPTH, find_cb, &f);
		return proto == 1 || proto == 2 || f.n ? HW_INPUT : HW_OTHER;
	case 0x08:
		return HW_STORAGE;
	case 0x0e:
		return HW_CAMERA;
	case 0xe0:
		if (sub == 1 && (proto == 1 || proto == 4))
			return HW_BLUETOOTH;
		break;
	}
	return kind_of_modules(d);
}

/* ── the devices ───────────────────────────────────────────────────────── */

static void mod_add(const char *mod, void *arg)
{
	HwDev *d = arg;
	for (int i = 0; i < d->nmods; i++)
		if (kdt_fw_mod_eq(d->mods[i], mod))
			return;
	if (d->nmods < HW_MODS)
		kb_strlcpy(d->mods[d->nmods++], mod, sizeof(d->mods[0]));
}

static int link_name(const char *dir, const char *name, char *out, size_t n)
{
	char p[1400], l[1024];
	snprintf(p, sizeof(p), "%s/%s", dir, name);
	ssize_t r = readlink(p, l, sizeof(l) - 1);
	if (r <= 0)
		return 0;
	l[r] = 0;
	kb_strlcpy(out, kb_basename(l), n);
	return 1;
}

/* The driver bound at `dir`, its module, and what the aliases offer. */
static void read_driver(HwDev *d, const char *dir)
{
	char v[512];

	if (!d->driver[0] && link_name(dir, "driver", v, sizeof(v)))
		kb_strlcpy(d->driver, v, sizeof(d->driver));
	if (link_name(dir, "driver/module", v, sizeof(v)))
		mod_add(v, d);
	if (*attr(dir, "modalias", v, sizeof(v)))
		kdt_fw_match(v, mod_add, d);
}

static HwDev *dev_push(const HwDev *d)
{
	g_dev = kb_realloc(g_dev, (size_t)(g_ndev + 1) * sizeof(*g_dev));
	g_dev[g_ndev] = *d;
	g_dev[g_ndev].seq = g_ndev;
	return &g_dev[g_ndev++];
}

static void add_pci(const char *dir, const char *id)
{
	HwDev d = { .cls = (unsigned)attr_num(dir, "class", 0) };
	unsigned ven = (unsigned)attr_num(dir, "vendor", 0);
	unsigned dev = (unsigned)attr_num(dir, "device", 0);

	kb_strlcpy(d.bus, "pci", sizeof(d.bus));
	kb_strlcpy(d.id, id, sizeof(d.id));
	kb_strlcpy(d.dir, dir, sizeof(d.dir));
	snprintf(d.ids, sizeof(d.ids), "%04x:%04x", ven & 0xffff,
		 dev & 0xffff);
	ids_name(g_pciids, ven, dev, d.name, sizeof(d.name));
	read_driver(&d, dir);
	d.kind = kind_of_pci(&d);
	dev_push(&d);
}

/* libfprint's list of USB readers: `# Supported by libfprint driver X` or
 * `# Known unsupported devices` over `usb:vVVVVpPPPP*` lines. 1 supported,
 * with the driver; -1 known and not supported; 0 not a reader it knows. */
static int fprint_reader(unsigned ven, unsigned dev, char *drv, size_t n)
{
	static const char sup[] = "# Supported by libfprint driver ";
	char want[24];
	int state = 0;

	snprintf(want, sizeof(want), "usb:v%04Xp%04X", ven, dev);
	drv[0] = 0;
	for (const char *l = g_fprint; l && *l; l = strchr(l, '\n'),
			l = l ? l + 1 : NULL) {
		if (!strncmp(l, sup, sizeof(sup) - 1)) {
			const char *s = l + sizeof(sup) - 1;
			snprintf(drv, n, "%.*s", (int)strcspn(s, "\n"), s);
			state = 1;
		} else if (!strncmp(l, "# Known unsupported", 19)) {
			state = -1;
		} else if (state && !strncmp(l, want, strlen(want))) {
			return state;
		}
	}
	return 0;
}

static void add_usb(const char *dir, const char *id)
{
	unsigned kinds = 0;
	char v[256], drv[64];

	/* An interface is read under its device, and a hub is plumbing. */
	if (strchr(id, ':') ||
	    strtoul(attr(dir, "bDeviceClass", v, sizeof(v)), NULL, 16) == 9)
		return;

	HwDev base = { 0 };
	unsigned ven = (unsigned)strtoul(attr(dir, "idVendor", v, sizeof(v)),
					 NULL, 16);
	unsigned dev = (unsigned)strtoul(attr(dir, "idProduct", v, sizeof(v)),
					 NULL, 16);
	kb_strlcpy(base.bus, "usb", sizeof(base.bus));
	kb_strlcpy(base.id, id, sizeof(base.id));
	kb_strlcpy(base.dir, dir, sizeof(base.dir));
	snprintf(base.ids, sizeof(base.ids), "%04x:%04x", ven & 0xffff,
		 dev & 0xffff);
	ids_name(g_usbids, ven, dev, base.name, sizeof(base.name));
	/* usb.ids knows few products by name; the device names itself. */
	if (*attr(dir, "product", v, sizeof(v)) &&
	    (!base.name[0] || !strchr(base.name, ' '))) {
		char maker[96];
		attr(dir, "manufacturer", maker, sizeof(maker));
		snprintf(base.name, sizeof(base.name), "%s%s%.150s", maker,
			 *maker ? " " : "", v);
	}

	int fp = fprint_reader(ven, dev, drv, sizeof(drv));
	if (fp) {
		HwDev d = base;
		d.kind = HW_FINGERPRINT;
		if (fp > 0)
			snprintf(d.driver, sizeof(d.driver), "%s", drv);
		dev_push(&d);
		return;
	}

	char **subs = kb_listdir(dir, NULL);
	for (char **s = subs; s && *s; s++) {
		char sub[1400];
		size_t l = strlen(id);
		if (strncmp(*s, id, l) || (*s)[l] != ':')
			continue;
		snprintf(sub, sizeof(sub), "%s/%s", dir, *s);
		HwDev d = base;
		read_driver(&d, sub);
		unsigned c = (unsigned)strtoul(attr(sub, "bInterfaceClass", v,
						    sizeof(v)), NULL, 16);
		unsigned sc = (unsigned)strtoul(attr(sub, "bInterfaceSubClass",
						     v, sizeof(v)), NULL, 16);
		unsigned pr = (unsigned)strtoul(attr(sub, "bInterfaceProtocol",
						     v, sizeof(v)), NULL, 16);
		d.kind = kind_of_usb(&d, sub, c, sc, pr);
		snprintf(d.ifs, sizeof(d.ifs), "%.60s ", *s);
		HwDev *have = NULL;
		for (int i = g_ndev - 1; i >= 0 && (kinds >> d.kind & 1); i--)
			if (!strcmp(g_dev[i].bus, "usb") &&
			    !strcmp(g_dev[i].id, id) &&
			    g_dev[i].kind == d.kind)
				have = &g_dev[i];
		if (!have) {
			kinds |= 1u << d.kind;
			dev_push(&d);
			continue;
		}
		if (!have->driver[0])
			kb_strlcpy(have->driver, d.driver,
				   sizeof(have->driver));
		for (int i = 0; i < d.nmods; i++)
			mod_add(d.mods[i], have);
		l = strlen(have->ifs);
		if (l + strlen(d.ifs) < sizeof(have->ifs))
			kb_strlcpy(have->ifs + l, d.ifs, sizeof(have->ifs) - l);
	}
	kb_strv_free(subs);
}

static void add_sdio(const char *dir, const char *id)
{
	HwDev d = { 0 };
	unsigned ven = (unsigned)attr_num(dir, "vendor", 0);
	unsigned dev = (unsigned)attr_num(dir, "device", 0);

	kb_strlcpy(d.bus, "sdio", sizeof(d.bus));
	kb_strlcpy(d.id, id, sizeof(d.id));
	kb_strlcpy(d.dir, dir, sizeof(d.dir));
	snprintf(d.ids, sizeof(d.ids), "%04x:%04x", ven & 0xffff,
		 dev & 0xffff);
	/* SDIO vendors take their PCI number where they have one. */
	ids_name(g_pciids, ven, dev, d.name, sizeof(d.name));
	read_driver(&d, dir);
	d.kind = attr_num(dir, "class", 0) == 7 ? HW_WIFI
	       : attr_num(dir, "class", 0) == 2 ? HW_BLUETOOTH
						: kind_of_modules(&d);
	dev_push(&d);
}

/* Whether a path in /sys/devices passes through a PCI device, such as
 * 0000:00:1f.3; the root, pci0000:00, holds the firmware's own devices. */
static int beneath_pci(const char *path)
{
	unsigned dom, bus, dev, fn;
	for (const char *s = path; (s = strchr(s, '/')); s++)
		if (sscanf(s, "/%x:%2x:%2x.%1x", &dom, &bus, &dev, &fn) == 4)
			return 1;
	return 0;
}

/* A platform device is a part only when the firmware's tables name it: the
 * kernel makes others for itself. One beneath a PCI device is that
 * device's. */
static void add_platform(const char *dir, const char *id)
{
	HwDev d = { 0 };
	char real[4096];

	if (!has(dir, "firmware_node") || !realpath(dir, real) ||
	    beneath_pci(real))
		return;
	kb_strlcpy(d.bus, "platform", sizeof(d.bus));
	kb_strlcpy(d.id, id, sizeof(d.id));
	kb_strlcpy(d.dir, dir, sizeof(d.dir));
	read_driver(&d, dir);
	d.kind = kind_of_modules(&d);
	dev_push(&d);
}

/* Only a HID device over I2C, a laptop's touchpad or touchscreen, by the
 * compatible id the specification gives it. */
static void add_i2c(const char *dir, const char *id)
{
	HwDev d = { 0 };
	char v[256];

	attr(dir, "modalias", v, sizeof(v));
	if (!strstr(v, ":PNP0C50:") && !strstr(v, ":ACPI0C50:"))
		return;
	kb_strlcpy(d.bus, "i2c", sizeof(d.bus));
	kb_strlcpy(d.id, id, sizeof(d.id));
	kb_strlcpy(d.dir, dir, sizeof(d.dir));
	kb_strlcpy(d.name, id, sizeof(d.name));
	read_driver(&d, dir);
	d.kind = HW_TOUCH;
	dev_push(&d);
}

static int read_bus(const char *bus, void (*add)(const char *, const char *))
{
	char dir[1024], p[1300];
	int n = 0;

	snprintf(dir, sizeof(dir), "%s/sys/bus/%s/devices", kdt_fw_sysroot(),
		 bus);
	char **v = kb_listdir(dir, NULL);
	for (char **e = v; e && *e; e++, n++) {
		snprintf(p, sizeof(p), "%s/%s", dir, *e);
		add(p, *e);
	}
	kb_strv_free(v);
	return n;
}

/* ── the kernel log's failed loads ─────────────────────────────────────── */

static void load_add(const char *dev, const char *file, void *arg)
{
	(void)arg;
	if (kdt_fw_present(kdt_fw_sysroot(), file))
		return;
	const char *port = kdt_fw_map_port(&g_map, file);
	/* An installed port that lacks the file is a newer version the driver
	 * tried before the one it has, as iwlwifi does. */
	if (port && kdt_fw_installed(kdt_fw_sysroot(), port))
		return;
	for (int i = 0; i < g_nload; i++)
		if (!strcmp(g_load[i].dev, dev) &&
		    !strcmp(g_load[i].file, file))
			return;
	g_load = kb_realloc(g_load, (size_t)(g_nload + 1) * sizeof(*g_load));
	HwLoad *l = &g_load[g_nload++];
	memset(l, 0, sizeof(*l));
	kb_strlcpy(l->dev, dev, sizeof(l->dev));
	kb_strlcpy(l->file, file, sizeof(l->file));
	kb_strlcpy(l->port, port ? port : "", sizeof(l->port));
}

/* Whether the kernel named this device in `l`, or a part beneath it (hci0, a
 * phy): 2 and 1. A USB row looks beneath its own interfaces alone, since a
 * stick that holds two radios is two rows. */
static int load_names(const HwDev *d, const HwLoad *l)
{
	char want[100], p[1400], ifs[256], *save = NULL;

	if (!strcmp(l->dev, d->id))
		return 2;
	if (!d->ifs[0])
		return walk(d->dir, "", DEPTH, named_cb, (void *)l->dev);
	snprintf(want, sizeof(want), "%s ", l->dev);
	if (strstr(d->ifs, want))
		return 2;
	kb_strlcpy(ifs, d->ifs, sizeof(ifs));
	for (char *i = strtok_r(ifs, " ", &save); i;
	     i = strtok_r(NULL, " ", &save)) {
		snprintf(p, sizeof(p), "%s/%s", d->dir, i);
		if (walk(p, "", DEPTH, named_cb, (void *)l->dev))
			return 1;
	}
	return 0;
}

/* Whether `a` hangs beneath `b`, as a card does under its bridge and a USB
 * device under its controller. */
static int dev_beneath(const HwDev *a, const HwDev *b)
{
	char pa[4096], pb[4096];
	size_t n;

	if (!realpath(a->dir, pa) || !realpath(b->dir, pb))
		return 0;
	n = strlen(pb);
	return !strncmp(pa, pb, n) && pa[n] == '/';
}

/* A load belongs to the lowest listed device it is named under: every bridge
 * and controller above that one holds the same directories. */
static int load_is(const HwDev *d, const HwLoad *l)
{
	int how = load_names(d, l);

	for (int i = 0; how == 1 && i < g_ndev; i++)
		if (&g_dev[i] != d && load_names(&g_dev[i], l) &&
		    dev_beneath(&g_dev[i], d))
			how = 0;
	return how;
}

/* The first failed load of this device, one with a port before one
 * without. */
static HwLoad *load_of(const HwDev *d)
{
	HwLoad *hit = NULL;

	for (int i = 0; i < g_nload; i++) {
		HwLoad *l = &g_load[i];
		if (!load_is(d, l))
			continue;
		l->used = 1;
		if (!hit || (!hit->port[0] && l->port[0]))
			hit = l;
	}
	return hit;
}

/* The first port not installed that ships a file this device's drivers may
 * ask for. */
static void module_port_cb(const char *file, void *arg)
{
	char *port = arg;
	if (*port || kdt_fw_present(kdt_fw_sysroot(), file))
		return;
	const char *p = kdt_fw_map_port(&g_map, file);
	if (p && !kdt_fw_installed(kdt_fw_sysroot(), p))
		kb_strlcpy(port, p, 64);
}

/* Whether the medium's part of `port` is installed (firmware-nvidia-live):
 * the files of every chip the port's driver starts with them. */
static int live_part(const char *port)
{
	char name[80];
	snprintf(name, sizeof(name), "%s-live", port);
	return kdt_fw_installed(kdt_fw_sysroot(), name);
}

static const char *module_port(const HwDev *d)
{
	static char port[64];
	port[0] = 0;
	for (int i = 0; i < d->nmods && !port[0] && g_map.n; i++)
		kdt_fw_module_files(g_kver, d->mods[i], module_port_cb, port);
	return port;
}

/* ── the verdicts ──────────────────────────────────────────────────────── */

static int say(HwDev *d, int verdict, const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));

static int say(HwDev *d, int verdict, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(d->detail, sizeof(d->detail), fmt, ap);
	va_end(ap);
	d->verdict = verdict;
	return 1;
}

/* A radio's switch beneath `dir`: 0 on or none, 1 in software, 2 by a key
 * or the hardware. */
static int blocked_at(const char *dir)
{
	Find f = { .prefix = "rfkill" };
	walk(dir, "", DEPTH, find_cb, &f);
	if (!f.n)
		return 0;
	return attr_num(f.path, "hard", 0) == 1	  ? 2
	       : attr_num(f.path, "soft", 0) == 1 ? 1
						  : 0;
}

static int say_blocked(HwDev *d, int how)
{
	return how == 2 ? say(d, V_OFF, "It is switched off by a key or a "
					"switch on this computer, or in the "
					"firmware setup.")
			: say(d, V_OFF, "It is switched off. Turn it on from "
					"the system tray.");
}

/* The controller's address, which the kernel asks it for only after its
 * firmware is loaded: 1 it has one, 0 it has none, -1 not readable. Any
 * user may ask. */
static int hci_answers(const char *name)
{
	char v[32];
	unsigned char addr[6] = { 0 };

	if (*kdt_fw_sysroot()) {
		char p[96];
		snprintf(p, sizeof(p), "/hci/%s", name);
		if (kb_read_line_file(under(p), v, sizeof(v)) <= 0)
			return -1;
		return strcmp(v, "00:00:00:00:00:00") != 0;
	}

	/* struct hci_dev_info of the kernel's hci_sock.h, which no libc
	 * carries. */
	struct {
		uint16_t dev_id;
		char name[8];
		uint8_t bdaddr[6];
		uint32_t flags;
		uint8_t type;
		uint8_t features[8];
		uint32_t pkt_type, link_policy, link_mode;
		uint16_t mtu[4];
		uint32_t stat[10];
	} di;
	memset(&di, 0, sizeof(di));
	di.dev_id = (uint16_t)atoi(name + 3);
	int fd = socket(31 /* AF_BLUETOOTH */, SOCK_RAW | SOCK_CLOEXEC,
			1 /* BTPROTO_HCI */);
	if (fd < 0)
		return -1;
	int rc = ioctl(fd, _IOR('H', 211, int) /* HCIGETDEVINFO */, &di);
	close(fd);
	return rc < 0 ? -1 : memcmp(di.bdaddr, addr, 6) != 0;
}

static int other_sound(const HwDev *d)
{
	for (int i = 0; i < g_ndev; i++) {
		Find f;
		if (&g_dev[i] != d && g_dev[i].kind == HW_SOUND &&
		    find(&g_dev[i], "sound", "card", &f))
			return 1;
	}
	return 0;
}

/* The state the kernel made for a working device. 1 when `d` got its
 * verdict; 0 when the state is missing, and the caller says why. */
static int measure(HwDev *d)
{
	Find f;
	FindNet net = { 0 };
	int how;

	switch (d->kind) {
	case HW_WIFI:
		if ((how = blocked_at(d->dir)))
			return say_blocked(d, how);
		net.wireless = 1;
		if (!walk(d->dir, "", DEPTH, net_cb, &net))
			return 0;
		if (attr_num(net.path, "flags", 0) & 1)
			return say(d, V_WORKS, "%s is on.", net.name);
		return say(d, V_UNCHECKED, "%s is there and has not been "
					   "started, so its radio was not "
					   "tried.", net.name);
	case HW_BLUETOOTH:
		if (!find(d, "bluetooth", "hci", &f))
			return 0;
		if ((how = blocked_at(f.path)))
			return say_blocked(d, how);
		switch (hci_answers(f.name)) {
		case 1:
			return say(d, V_WORKS, "%s answers.", f.name);
		case -1:
			return say(d, V_UNCHECKED, "%s is there; whether it "
						   "answers could not be "
						   "read.", f.name);
		}
		return 0;
	case HW_ETHERNET:
		if (!walk(d->dir, "", DEPTH, net_cb, &net))
			return 0;
		return say(d, V_WORKS, "%s is there, %s.", net.name,
			   attr_num(net.path, "carrier", 0) == 1
				   ? "with a cable connected"
				   : "with no cable connected");
	case HW_MODEM:
		return d->driver[0] &&
		       say(d, V_UNCHECKED, "Its driver is loaded; a modem is "
					   "proved by a SIM card and a "
					   "connection.");
	case HW_GRAPHICS:
		if (find(d, "drm", "renderD", &f)) {
			/* A virtual machine's driver makes the node whether
			 * or not the host draws for it. virtio-gpu's feature
			 * bit 0, the first character, is the host's 3D;
			 * vmwgfx says it nowhere a file can be read. */
			char bits[80];
			Find v;

			if (find(d, NULL, "virtio", &v) &&
			    attr(v.path, "features", bits,
				 sizeof(bits))[0] == '0')
				return say(d, V_LIMITED, "It shows a picture; "
							 "this virtual "
							 "machine has no 3D, "
							 "so the processor "
							 "does the drawing.");
			if (!strcmp(d->driver, "vmwgfx"))
				return say(d, V_UNCHECKED,
					   "It shows a picture; whether this "
					   "virtual machine has 3D was not "
					   "checked.");
			return say(d, V_WORKS, "It can draw in hardware "
					       "(%s).", f.name);
		}
		if (find(d, "drm", "card", &f))
			return say(d, V_LIMITED, "It shows a picture; the "
						 "processor does the "
						 "drawing.");
		return 0;
	case HW_SOUND: {
		int s = 0;
		if (find(d, "sound", "card", &f)) {
			walk(f.path, "", 2, stream_cb, &s);
			if (s & 3)
				return say(d, V_WORKS, "Sound %s is ready to "
						       "%s.", f.name,
					   (s & 3) == 3 ? "play and record"
					   : s & 1	? "play"
							: "record");
			if (s)
				return say(d, V_WORKS, "Sound %s carries MIDI "
						       "and no sound of its "
						       "own.", f.name);
			return 0;
		}
		/* AMD's audio coprocessor and a processor's own audio block
		 * are present on machines whose sound is another chip's. */
		if (((d->cls >> 8) == 0x0480 || !strcmp(d->bus, "platform")) &&
		    other_sound(d))
			return say(d, V_UNCHECKED, "It carries no sound of "
						   "its own here; another "
						   "device does.");
		return 0;
	}
	case HW_CAMERA:
		if (!find(d, "video4linux", "video", &f))
			return 0;
		if (!strcmp(d->bus, "usb"))
			return say(d, V_WORKS, "/dev/%s is ready.", f.name);
		return say(d, V_UNCHECKED, "/dev/%s is there; open the "
					   "camera application to see whether "
					   "a picture comes.", f.name);
	case HW_TOUCH:
	case HW_INPUT:
		return find(d, "input", "input", &f) &&
		       say(d, V_WORKS, "It is ready (%s).", f.name);
	case HW_FINGERPRINT:
		if (d->driver[0])
			return say(d, V_UNCHECKED, "KDOS has a driver for it "
						   "(libfprint %s); enrol a "
						   "finger in System Settings, "
						   "Users, to try it.",
				   d->driver);
		return say(d, V_NODRIVER, "libfprint, which drives "
					  "fingerprint readers, does not "
					  "support this one.");
	case HW_STORAGE:
		memset(&f, 0, sizeof(f));
		walk(d->dir, "", DEPTH, drive_cb, &f);
		if (f.n == 1)
			return say(d, V_WORKS, "Its drive is %s.", f.name);
		if (f.n)
			return say(d, V_WORKS, "%d drives, %s first.", f.n,
				   f.name);
		return d->driver[0] &&
		       say(d, V_UNCHECKED, "No drive is connected to it.");
	case HW_CARD:
		memset(&f, 0, sizeof(f));
		walk(d->dir, "", DEPTH, drive_cb, &f);
		if (f.n)
			return say(d, V_WORKS, "It holds %s.", f.name);
		return d->driver[0] &&
		       say(d, V_UNCHECKED, "Its driver is loaded, and "
					   "nothing is in it.");
	}
	return say(d, V_UNCHECKED, d->driver[0]
		   ? "Its driver is loaded."
		   : "No driver is bound to it; most parts of this kind need "
		     "none.");
}

static void say_firmware(HwDev *d, const char *port, const char *file)
{
	kb_strlcpy(d->port, port, sizeof(d->port));
	if (file)
		say(d, V_FIRMWARE, "Its firmware is not installed: it asked "
				   "for %s, which %s carries.", file, port);
	else
		say(d, V_FIRMWARE, "It does not work, and its driver's "
				   "firmware is not installed: %s.", port);
}

static void judge(HwDev *d)
{
	HwLoad *l = load_of(d);
	int ok = measure(d);

	if (d->kind == HW_OTHER) {
		if (l && l->port[0])
			say_firmware(d, l->port, l->file);
		return;
	}
	if (ok) {
		int radio = d->kind == HW_WIFI || d->kind == HW_BLUETOOTH ||
			    d->kind == HW_GRAPHICS;
		if (d->verdict == V_NODRIVER || d->kind == HW_FINGERPRINT)
			return;
		/* These register before their firmware is asked for, or draw
		 * without it on one core of the graphics chip, so the state
		 * does not outweigh a load that failed. A wired card runs on
		 * the firmware it was made with. */
		if (l && l->port[0] && radio) {
			say_firmware(d, l->port, l->file);
		} else if (l && l->port[0]) {
			size_t n = strlen(d->detail);
			kb_strlcpy(d->port, l->port, sizeof(d->port));
			snprintf(d->detail + n, sizeof(d->detail) - n,
				 " It asked for %s, which %s carries and "
				 "which is not installed.", l->file, l->port);
		} else if (!g_klog && d->kind == HW_GRAPHICS &&
			   *module_port(d) && !live_part(module_port(d))) {
			const char *p = module_port(d);
			say(d, V_UNCHECKED, "It shows a picture. Its driver "
					    "may need %s, which is not "
					    "installed; sudo kdos hardware "
					    "reads the kernel log and says.",
			    p);
		}
		return;
	}

	if (l && l->port[0]) {
		say_firmware(d, l->port, l->file);
		return;
	}
	const char *port = module_port(d);
	if (*port) {
		say_firmware(d, port, NULL);
		return;
	}
	if (d->driver[0]) {
		say(d, V_FAULT, "Its driver is loaded and the device did not "
				"start.");
	} else if (d->nmods) {
		say(d, V_NODRIVER, "KDOS has the driver %s for it, and it is "
				   "not in use: it is blocked or it failed "
				   "to start.", d->mods[0]);
	} else if (g_aliases) {
		say(d, V_NODRIVER, "This kernel (%s) has no driver for it.",
		    g_kver);
	} else {
		say(d, V_NODRIVER, "No driver is bound to it.");
	}
	size_t n = strlen(d->detail);
	if (l)
		snprintf(d->detail + n, sizeof(d->detail) - n,
			 " It asked for the firmware %s, which is not "
			 "installed.", l->file);
	else if (!g_klog)
		snprintf(d->detail + n, sizeof(d->detail) - n,
			 " sudo kdos hardware reads the kernel log too.");
}

/* ── what has no device on a bus ───────────────────────────────────────── */

/* A laptop's own switch can take the radio off its bus, so nothing is left
 * to list but the switch. */
static void add_switches(void)
{
	char dir[1024], v[64];

	snprintf(dir, sizeof(dir), "%s", under("/sys/class/rfkill"));
	char **e = kb_listdir(dir, NULL);
	for (char **s = e; s && *s; s++) {
		HwDev d = { 0 };
		snprintf(d.dir, sizeof(d.dir), "%.800s/%.100s", dir, *s);
		attr(d.dir, "type", v, sizeof(v));
		d.kind = !strcmp(v, "wlan")	   ? HW_WIFI
			 : !strcmp(v, "bluetooth") ? HW_BLUETOOTH
						   : HW_OTHER;
		int hard = attr_num(d.dir, "hard", 0) == 1;
		if (d.kind == HW_OTHER ||
		    (!hard && attr_num(d.dir, "soft", 0) != 1))
			continue;
		int seen = 0;
		for (int i = 0; i < g_ndev; i++)
			seen |= g_dev[i].kind == d.kind;
		if (seen)
			continue;
		kb_strlcpy(d.bus, "rfkill", sizeof(d.bus));
		kb_strlcpy(d.id, *s, sizeof(d.id));
		attr(d.dir, "name", d.name, sizeof(d.name));
		say_blocked(dev_push(&d), hard ? 2 : 1);
	}
	kb_strv_free(e);
}

static void add_batteries(void)
{
	char dir[1024], v[64], st[64];

	snprintf(dir, sizeof(dir), "%s", under("/sys/class/power_supply"));
	char **e = kb_listdir(dir, NULL);
	for (char **s = e; s && *s; s++) {
		HwDev d = { .kind = HW_BATTERY };
		snprintf(d.dir, sizeof(d.dir), "%.800s/%.100s", dir, *s);
		/* `Device` is a mouse's or a headset's own battery. */
		if (strcmp(attr(d.dir, "type", v, sizeof(v)), "Battery") ||
		    !strcmp(attr(d.dir, "scope", st, sizeof(st)), "Device") ||
		    attr_num(d.dir, "present", 1) == 0)
			continue;
		kb_strlcpy(d.bus, "power", sizeof(d.bus));
		kb_strlcpy(d.id, *s, sizeof(d.id));
		attr(d.dir, "manufacturer", v, sizeof(v));
		attr(d.dir, "model_name", st, sizeof(st));
		snprintf(d.name, sizeof(d.name), "%s%s%s", v,
			 *v && *st ? " " : "", st);
		if (!d.name[0])
			kb_strlcpy(d.name, *s, sizeof(d.name));
		long pct = attr_num(d.dir, "capacity", -1);
		long full = attr_num(d.dir, "energy_full", 0);
		long design = attr_num(d.dir, "energy_full_design", 0);
		if (full <= 0 || design <= 0) {
			full = attr_num(d.dir, "charge_full", 0);
			design = attr_num(d.dir, "charge_full_design", 0);
		}
		if (pct < 0)
			say(&d, V_FAULT, "It is present and its charge could "
					 "not be read.");
		else if (full > 0 && design > 0)
			say(&d, V_WORKS, "Charged to %ld %%. A full charge "
					 "holds %ld %% of what it held when "
					 "new.", pct, full * 100 / design);
		else
			say(&d, V_WORKS, "Charged to %ld %%.", pct);
		dev_push(&d);
	}
	kb_strv_free(e);
}

/* A failed load no listed device accounts for, once a port. */
static void add_loads(void)
{
	for (int i = 0; i < g_nload; i++) {
		HwLoad *l = &g_load[i];
		int seen = l->used || !l->port[0];
		for (int j = 0; j < g_ndev && !seen; j++)
			seen = !strcmp(g_dev[j].port, l->port) &&
			       !strcmp(g_dev[j].bus, "log");
		if (seen)
			continue;
		HwDev d = { .kind = HW_OTHER };
		kb_strlcpy(d.bus, "log", sizeof(d.bus));
		kb_strlcpy(d.id, l->dev, sizeof(d.id));
		kb_strlcpy(d.name, l->dev, sizeof(d.name));
		say_firmware(&d, l->port, l->file);
		dev_push(&d);
	}
}

/* A default route in either family: the machine can fetch a package. */
static int online(void)
{
	int up = 0;
	char *t = kb_read_whole(under("/proc/net/route"), NULL);
	for (char *l = t, *nl; l && *l; l = nl) {
		char ifn[32];
		unsigned dst, gw, fl, mask;
		int a, b, m;
		nl = strchr(l, '\n');
		if (nl)
			*nl++ = 0;
		if (sscanf(l, "%31s %x %x %x %d %d %d %x", ifn, &dst, &gw, &fl,
			   &a, &b, &m, &mask) == 8 &&
		    !dst && !mask && (fl & 1))
			up = 1;
	}
	free(t);
	t = kb_read_whole(under("/proc/net/ipv6_route"), NULL);
	for (char *l = t, *nl; l && *l; l = nl) {
		char dst[40], src[40], gw[40], ifn[32];
		unsigned dl, sl, met, ref, use, fl;
		nl = strchr(l, '\n');
		if (nl)
			*nl++ = 0;
		/* RTF_REJECT is the unreachable default every machine has. */
		if (sscanf(l, "%39s %x %39s %x %39s %x %x %x %x %31s", dst,
			   &dl, src, &sl, gw, &met, &ref, &use, &fl,
			   ifn) == 10 &&
		    !dl && (fl & 1) && !(fl & 0x200) && strcmp(ifn, "lo"))
			up = 1;
	}
	free(t);
	return up;
}

/* ── the report ────────────────────────────────────────────────────────── */

static int dev_cmp(const void *a, const void *b)
{
	const HwDev *x = a, *y = b;
	return x->kind != y->kind ? x->kind - y->kind : x->seq - y->seq;
}

/* What to do about missing firmware. With no network the package has to
 * come over another link, and a phone's is the one most people have. */
static void advise(int net, char *out, size_t n)
{
	char ports[256] = "";
	int wifi = 0;

	out[0] = 0;
	for (int i = 0; i < g_ndev; i++) {
		size_t l = strlen(ports);
		if (g_dev[i].verdict != V_FIRMWARE)
			continue;
		wifi |= g_dev[i].kind == HW_WIFI;
		if (!strstr(ports, g_dev[i].port))
			snprintf(ports + l, sizeof(ports) - l, "%s%s",
				 l ? ", " : "", g_dev[i].port);
	}
	if (!ports[0])
		return;
	if (net)
		snprintf(out, n, "Install the missing firmware (%s) with: "
				 "sudo kdos firmware sync", ports);
	else
		snprintf(out, n, "%s needs firmware this system does not "
				 "have (%s), and there is no network to fetch "
				 "it over. Connect an Ethernet cable, or a "
				 "phone by its USB cable with USB tethering "
				 "turned on, then run: sudo kdos firmware "
				 "sync", wifi ? "Wi-Fi" : "This computer",
			 ports);
}

/* A device and a battery name themselves, so a name is not trusted: a control
 * character would drive the terminal it is printed on, and one byte that is
 * not UTF-8 would make the whole JSON report unreadable. */
static void clean(char *s)
{
	static const unsigned least[] = { 0, 0, 0x80, 0x800, 0x10000 };
	unsigned char *r = (unsigned char *)s, *w = r;

	while (*r) {
		int n = *r < 0x80 ? 1 : (*r & 0xe0) == 0xc0 ? 2
		      : (*r & 0xf0) == 0xe0 ? 3 : (*r & 0xf8) == 0xf0 ? 4 : 0;
		unsigned cp = n == 1 ? *r : n ? *r & (0x7fu >> n) : 0;
		int i = 1;
		while (i < n && (r[i] & 0xc0) == 0x80)
			cp = cp << 6 | (r[i++] & 0x3fu);
		if (!n || i < n || cp < least[n] || cp > 0x10ffff ||
		    (cp >= 0xd800 && cp < 0xe000)) {
			*w++ = '?';
			r++;
			continue;
		}
		if (cp < 0x20 || (cp >= 0x7f && cp < 0xa0))
			*w++ = '?';
		else
			for (i = 0; i < n; i++)
				*w++ = r[i];
		r += n;
	}
	*w = 0;
}

static void json_field(KbBuf *b, const char *key, const char *v, int null)
{
	kb_buf_printf(b, ",\"%s\":", key);
	if (null && !*v)
		kb_buf_str(b, "null");
	else
		kb_json_str(b, v);
}

static void read_all(void)
{
	char p[700];

	kdt_fw_kver(g_kver, sizeof(g_kver));
	snprintf(p, sizeof(p), "%s/lib/modules/%s", kdt_fw_sysroot(), g_kver);
	g_aliases = kdt_fw_aliases(p);
	snprintf(p, sizeof(p), "/lib/modules/%s/modules.dep", g_kver);
	g_moddep = kb_read_whole(under(p), NULL);
	snprintf(p, sizeof(p), "/lib/modules/%s/modules.builtin", g_kver);
	g_modbuiltin = kb_read_whole(under(p), NULL);
	g_pciids = kb_read_whole(under("/usr/share/hwdata/pci.ids"), NULL);
	g_usbids = kb_read_whole(under("/usr/share/hwdata/usb.ids"), NULL);
	g_fprint = kb_read_whole(under("/usr/lib/udev/hwdb.d/"
				       "60-autosuspend-libfprint-2.hwdb"),
				 NULL);
	kdt_fw_map_load(&g_map, under(KDT_FW_MAP));
	g_klog = kdt_fw_klog(load_add, NULL);
}

int kdt_hardware_main(int argc, char **argv)
{
	int json = 0, all = 0;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--json")) {
			json = 1;
		} else if (!strcmp(argv[i], "--all")) {
			all = 1;
		} else {
			fprintf(stderr,
				"usage: kdos hardware [--json] [--all]\n");
			return 2;
		}
	}

	read_all();
	int seen = read_bus("pci", add_pci);
	seen += read_bus("usb", add_usb);
	seen += read_bus("sdio", add_sdio);
	seen += read_bus("platform", add_platform);
	seen += read_bus("i2c", add_i2c);
	if (!seen) {
		fprintf(stderr, "kdos hardware: no device could be read from "
				"%s\n", under("/sys/bus"));
		return 1;
	}
	for (int i = 0; i < g_ndev; i++)
		judge(&g_dev[i]);
	add_switches();
	add_batteries();
	add_loads();
	qsort(g_dev, (size_t)g_ndev, sizeof(*g_dev), dev_cmp);

	int net = online(), shown = 0;
	char advice[640];
	advise(net, advice, sizeof(advice));

	KbBuf b = { 0 };
	if (json)
		kb_buf_str(&b, "{\"devices\":[");
	for (int i = 0; i < g_ndev; i++) {
		HwDev *d = &g_dev[i];
		if (!all && d->kind == HW_OTHER && d->verdict != V_FIRMWARE)
			continue;
		if (!d->name[0])
			snprintf(d->name, sizeof(d->name), "%s %s", d->bus,
				 d->ids[0] ? d->ids : d->id);
		clean(d->name);
		clean(d->detail);
		if (!json) {
			const char *lv = VERDICT[d->verdict].level;
			kb_buf_printf(&b, "  %s %s: %s%s%s\n         %s\n",
				      !strcmp(lv, "ok")	    ? "[ ok ]"
				      : !strcmp(lv, "warn") ? "[warn]"
				      : !strcmp(lv, "note") ? "[note]"
							    : "[skip]",
				      KIND[d->kind].label, d->name,
				      d->driver[0] ? ", driver " : "",
				      d->driver, d->detail);
			continue;
		}
		kb_buf_str(&b, shown++ ? ",{\"kind\":" : "{\"kind\":");
		kb_json_str(&b, KIND[d->kind].id);
		json_field(&b, "label", KIND[d->kind].label, 0);
		json_field(&b, "bus", d->bus, 0);
		json_field(&b, "id", d->id, 0);
		json_field(&b, "ids", d->ids, 1);
		json_field(&b, "name", d->name, 0);
		json_field(&b, "driver", d->driver, 1);
		json_field(&b, "verdict", VERDICT[d->verdict].id, 0);
		json_field(&b, "level", VERDICT[d->verdict].level, 0);
		json_field(&b, "detail", d->detail, 0);
		json_field(&b, "port", d->port, 1);
		kb_buf_str(&b, "}");
	}
	if (json) {
		kb_buf_printf(&b, "],\"kernel_log\":%s,\"network\":%s",
			      g_klog ? "true" : "false",
			      net ? "true" : "false");
		json_field(&b, "advice", advice, 1);
		kb_buf_str(&b, "}\n");
	} else {
		if (advice[0])
			kb_buf_printf(&b, "\n%s\n", advice);
		if (!g_klog)
			fprintf(stderr, "kdos hardware: the kernel log was not "
					"readable; sudo kdos hardware reads "
					"it too\n");
		fputs("KDOS hardware\n\n", stdout);
	}
	fputs(b.p ? b.p : "", stdout);
	kb_buf_free(&b);

	kdt_fw_aliases_free();
	kdt_fw_map_free(&g_map);
	free(g_moddep);
	free(g_modbuiltin);
	free(g_pciids);
	free(g_usbids);
	free(g_fprint);
	free(g_load);
	free(g_dev);
	return 0;
}
