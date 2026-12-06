/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   loaders.c — other systems' EFI loaders, as Limine chainload entries
 *
 *   kdos-bootctl loaders [--print] [<limine.conf>]
 *
 * Every EFI system partition this machine can see is searched for the loader
 * of another system, and each one found becomes an entry of the boot menu:
 *
 *     /Windows Boot Manager
 *         comment: Another system on this computer
 *         protocol: efi
 *         path: boot():/EFI/Microsoft/Boot/bootmgfw.efi
 *
 * THE ENTRIES ARE LIMINE 12.9.0's SYNTAX, and nothing newer: a machine
 * installed from v0.2 keeps that Limine on its ESP for good, and this menu is
 * rewritten there. `protocol: efi` and `path:` with a `boot()` or `guid()`
 * resource are all 12.9.0 reads; it hides an efi entry on a BIOS boot by
 * itself, so the entries need no `if_fw_type`.
 *
 * WHERE A LOADER IS: on the ESP that holds limine.conf, `boot():`, the
 * partition the config was read from. On any other ESP, `guid(<partition
 * GUID>):`, the GPT partition's unique GUID, which Limine matches for a FAT
 * volume because FAT carries no filesystem GUID of its own. An ESP on an MBR
 * disk has no such GUID and is not searched.
 *
 * WHAT IS A LOADER: EFI/Microsoft/Boot/bootmgfw.efi, and in every other
 * directory under EFI/ the first of shimx64.efi, grubx64.efi,
 * systemd-bootx64.efi and refind_x64.efi. EFI/BOOT is the firmware's
 * fallback and on KDOS's own ESP is Limine itself; EFI/kdos is KDOS's. Names
 * are matched without regard to case, as FAT does, and written as the
 * directory holds them, since Limine matches a long FAT name case
 * sensitively. A name holding anything but letters, digits and . _ + - is
 * passed over: it would have to survive a config line and a menu title.
 *
 * THE ENTRIES ARE KNOWN BY THEIR COMMENT, LD_MARK below, and are the only
 * entries this rewrites: each run drops every entry carrying it and puts the
 * new set after the last /KDOS entry, so `default_entry`, which counts from
 * the top, still lands on a /KDOS entry, and the A/B menu rewrite, which
 * keeps every entry it does not own, carries them as they are.
 *
 * OTHER ESPs ARE MOUNTED READ-ONLY, one at a time, at a directory of this
 * run's own under /run, and unmounted before the next. KDOS_BOOTCTL_ESPS
 * stands in for the search: `<guid>=<dir>[,<guid>=<dir>...]`, each directory
 * the root of an ESP, and nothing is mounted. Empty, no other ESP is looked
 * at.
 * ---------------------------------
 */

#include <ctype.h>
#include <stdarg.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

#include "kdos-tools.h"

#define LD_MARK "Another system on this computer"
#define LD_MAX 16

typedef struct {
	char title[96];
	char path[PATH_MAX];
} Loader;

static int name_ok(const char *s)
{
	if (!*s)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && !strchr("._+-", *s))
			return 0;
	return 1;
}

/* The entry of `dir` whose name is `want` without regard to case, into
 * `out` as the directory spells it. */
static int find_ci(const char *dir, const char *want, char *out, size_t n)
{
	DIR *d = opendir(dir);
	struct dirent *e;
	int rc = -1;

	if (!d)
		return -1;
	while ((e = readdir(d)))
		if (!strcasecmp(e->d_name, want) && name_ok(e->d_name)) {
			kb_strlcpy(out, e->d_name, n);
			rc = 0;
			break;
		}
	closedir(d);
	return rc;
}

static int is_file(const char *p)
{
	struct stat st;
	return stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

static int cmp_str(const void *a, const void *b)
{
	return strcasecmp(*(char *const *)a, *(char *const *)b);
}

/* The name a vendor directory's system goes by in the menu. */
static void vendor_title(const char *dir, char *out, size_t n)
{
	static const char *const names[][2] = {
		{ "ubuntu", "Ubuntu" }, { "debian", "Debian" },
		{ "fedora", "Fedora" }, { "opensuse", "openSUSE" },
		{ "centos", "CentOS" }, { "redhat", "Red Hat" },
		{ "arch", "Arch Linux" }, { "manjaro", "Manjaro" },
		{ "pop", "Pop!_OS" }, { "neon", "KDE neon" },
		{ "linuxmint", "Linux Mint" }, { "elementary", "elementary OS" },
		{ "gentoo", "Gentoo" }, { "void", "Void Linux" },
		{ "systemd", "Linux Boot Manager" }, { "refind", "rEFInd" },
		{ "freebsd", "FreeBSD" }, { NULL, NULL }
	};
	for (int i = 0; names[i][0]; i++)
		if (!strcasecmp(dir, names[i][0])) {
			kb_strlcpy(out, names[i][1], n);
			return;
		}
	kb_strlcpy(out, dir, n);
}

/* snprintf that fails on a cut: a cut path names another file. */
__attribute__((format(printf, 3, 4)))
static int fit(char *out, size_t n, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int w = vsnprintf(out, n, fmt, ap);
	va_end(ap);
	return w < 0 || (size_t)w >= n ? -1 : 0;
}

/* The loader in the vendor directory `v` of `efidir`, as a path relative to
 * the ESP (`efi` is how the ESP spells EFI) and the title its system goes by;
 * -1 when it holds none. */
static int vendor_loader(const char *efidir, const char *efi, const char *v,
			 char *rel, size_t reln, char *title, size_t tn)
{
	static const char *const files[] = {
		"shimx64.efi", "grubx64.efi", "systemd-bootx64.efi",
		"refind_x64.efi", NULL
	};
	char p[PATH_MAX], full[PATH_MAX], sub[NAME_MAX + 1], f[NAME_MAX + 1];

	if (fit(p, sizeof(p), "%s/%s", efidir, v))
		return -1;
	if (!strcasecmp(v, "Microsoft")) {
		if (find_ci(p, "Boot", sub, sizeof(sub)) ||
		    fit(p, sizeof(p), "%s/%s/%s", efidir, v, sub) ||
		    find_ci(p, "bootmgfw.efi", f, sizeof(f)) ||
		    fit(full, sizeof(full), "%s/%s", p, f) || !is_file(full) ||
		    fit(rel, reln, "%s/%s/%s/%s", efi, v, sub, f))
			return -1;
		kb_strlcpy(title, "Windows Boot Manager", tn);
		return 0;
	}
	for (int k = 0; files[k]; k++)
		if (!find_ci(p, files[k], f, sizeof(f)) &&
		    !fit(full, sizeof(full), "%s/%s", p, f) && is_file(full) &&
		    !fit(rel, reln, "%s/%s/%s", efi, v, f)) {
			vendor_title(v, title, tn);
			return 0;
		}
	return -1;
}

/* Every loader on the ESP at `root`, each path led by `res` (`boot()` or
 * `guid(...)`), with `suffix` after each title. Vendor directories are taken
 * in name order, so two runs over one ESP write one menu. */
static void scan_esp(const char *root, const char *res, const char *suffix,
		     Loader *out, int *count)
{
	char efi[16], efidir[PATH_MAX];
	char *names[256];
	int nn = 0;

	if (find_ci(root, "EFI", efi, sizeof(efi)) != 0 ||
	    fit(efidir, sizeof(efidir), "%s/%s", root, efi))
		return;
	DIR *d = opendir(efidir);
	if (!d)
		return;
	struct dirent *e;
	while ((e = readdir(d)) && nn < 256) {
		if (e->d_name[0] == '.' || !name_ok(e->d_name) ||
		    !strcasecmp(e->d_name, "BOOT") ||
		    !strcasecmp(e->d_name, "kdos"))
			continue;
		if ((names[nn] = strdup(e->d_name)))
			nn++;
	}
	closedir(d);
	qsort(names, (size_t)nn, sizeof(*names), cmp_str);

	for (int i = 0; i < nn && *count < LD_MAX; i++) {
		char title[64], rel[PATH_MAX];
		Loader *l = &out[*count];

		if (vendor_loader(efidir, efi, names[i], rel, sizeof(rel),
				  title, sizeof(title)) ||
		    fit(l->title, sizeof(l->title), "%s%s", title, suffix) ||
		    fit(l->path, sizeof(l->path), "%s:/%s", res, rel))
			continue;
		(*count)++;
	}
	for (int i = 0; i < nn; i++)
		free(names[i]);
}

static uint64_t le(const unsigned char *p, int n)
{
	uint64_t v = 0;
	while (n--)
		v = v << 8 | p[n];
	return v;
}

/* A GPT GUID as stored, in its text form: the first three fields are
 * little-endian. */
static void guid_text(const unsigned char *g, char *out, size_t n)
{
	snprintf(out, n,
		 "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
		 (unsigned)le(g, 4), (unsigned)le(g + 4, 2),
		 (unsigned)le(g + 6, 2), g[8], g[9], g[10], g[11], g[12],
		 g[13], g[14], g[15]);
}

/* Partition `number` of `disk`: 1 when it is a GPT EFI system partition,
 * with its unique GUID in `guid`. */
static int gpt_esp(const char *disk, unsigned number, char *guid, size_t n)
{
	static const unsigned char esp_type[16] = {
		0x28, 0x73, 0x2a, 0xc1, 0x1f, 0xf8, 0xd2, 0x11,
		0xba, 0x4b, 0x00, 0xa0, 0xc9, 0x3e, 0xc9, 0x3b
	};
	unsigned char h[92], e[128];
	int fd = open(disk, O_RDONLY | O_CLOEXEC), rc = 0;

	if (fd < 0 || !number)
		goto out;
	for (unsigned lbs = 512; lbs <= 4096; lbs *= 8) {
		if (pread(fd, h, sizeof(h), lbs) != (ssize_t)sizeof(h) ||
		    memcmp(h, "EFI PART", 8))
			continue;
		uint64_t at = le(h + 72, 8);
		uint32_t cnt = (uint32_t)le(h + 80, 4);
		uint32_t esz = (uint32_t)le(h + 84, 4);
		if (number > cnt || esz < sizeof(e) || esz > 4096 ||
		    pread(fd, e, sizeof(e), (off_t)(at * lbs +
			    (uint64_t)(number - 1) * esz)) != (ssize_t)sizeof(e))
			break;
		if (!memcmp(e, esp_type, 16)) {
			guid_text(e + 16, guid, n);
			rc = 1;
		}
		break;
	}
out:
	if (fd >= 0)
		close(fd);
	return rc;
}

typedef struct {
	char guid[40];
	char dev[PATH_MAX];
} OtherEsp;

static int cmp_esp(const void *a, const void *b)
{
	return strcmp(((const OtherEsp *)a)->guid, ((const OtherEsp *)b)->guid);
}

/* Every GPT ESP but the one `own` is on, from /sys/class/block. */
static int other_esps(dev_t own, OtherEsp *out, int cap)
{
	DIR *d = opendir("/sys/class/block");
	struct dirent *e;
	int n = 0;

	if (!d)
		return 0;
	while ((e = readdir(d)) && n < cap) {
		char p[PATH_MAX], v[32] = "", real[PATH_MAX];
		unsigned ma, mi;

		if (e->d_name[0] == '.')
			continue;
		if (fit(p, sizeof(p), "/sys/class/block/%s/partition", e->d_name) ||
		    kb_read_file(p, v, sizeof(v)) <= 0)
			continue;
		unsigned number = (unsigned)atoi(v);
		if (fit(p, sizeof(p), "/sys/class/block/%s/dev", e->d_name) ||
		    kb_read_file(p, v, sizeof(v)) <= 0 ||
		    sscanf(v, "%u:%u", &ma, &mi) != 2 ||
		    makedev(ma, mi) == own)
			continue;
		if (fit(p, sizeof(p), "/sys/class/block/%s", e->d_name) ||
		    !realpath(p, real))
			continue;
		char *slash = strrchr(real, '/');
		if (!slash)
			continue;
		*slash = 0;
		slash = strrchr(real, '/');
		char disk[PATH_MAX];
		if (fit(disk, sizeof(disk), "/dev/%s", slash ? slash + 1 : real) ||
		    fit(out[n].dev, sizeof(out[n].dev), "/dev/%s", e->d_name) ||
		    !gpt_esp(disk, number, out[n].guid, sizeof(out[n].guid)))
			continue;
		n++;
	}
	closedir(d);
	qsort(out, (size_t)n, sizeof(*out), cmp_esp);
	return n;
}

/* The loaders on every ESP but `esp`'s own, which `scan_esp` has read. */
static void scan_others(const char *esp, Loader *out, int *count)
{
	const char *fx = getenv("KDOS_BOOTCTL_ESPS");
	char res[64], suffix[48];

	if (fx) {
		char *list = strdup(fx), *save = NULL;
		for (char *t = strtok_r(list, ",", &save); t;
		     t = strtok_r(NULL, ",", &save)) {
			char *eq = strchr(t, '=');
			if (!eq)
				continue;
			*eq = 0;
			if (!fit(res, sizeof(res), "guid(%s)", t) &&
			    !fit(suffix, sizeof(suffix), " (partition %.8s)", t))
				scan_esp(eq + 1, res, suffix, out, count);
		}
		free(list);
		return;
	}

	struct stat st;
	OtherEsp found[32];
	if (stat(esp, &st) != 0)
		return;
	int n = other_esps(st.st_dev, found, 32);
	for (int i = 0; i < n; i++) {
		char dir[] = "/run/kdos-esp.XXXXXX";
		if (!mkdtemp(dir))
			return;
		if (!fit(res, sizeof(res), "guid(%s)", found[i].guid) &&
		    !fit(suffix, sizeof(suffix), " (partition %.8s)",
			 found[i].guid) &&
		    mount(found[i].dev, dir, "vfat",
			  MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOEXEC,
			  "") == 0) {
			scan_esp(dir, res, suffix, out, count);
			umount2(dir, MNT_DETACH);
		}
		rmdir(dir);
	}
}

int kdt_loaders_block(const char *esp, KbBuf *b)
{
	Loader l[LD_MAX];
	int n = 0;

	scan_esp(esp, "boot()", "", l, &n);
	scan_others(esp, l, &n);
	for (int i = 0; i < n; i++)
		kb_buf_printf(b,
			      "%s/%s\n"
			      "    comment: " LD_MARK "\n"
			      "    protocol: efi\n"
			      "    path: %s\n",
			      i ? "\n" : "", l[i].title, l[i].path);
	kb_buf_str(b, "");
	return n;
}

/* One unit of a limine.conf: a top-level line and the indented and blank
 * lines after it. */
typedef struct {
	const char *p;
	size_t n;
	int entry;	/* starts with '/' */
	int kdos;	/* a /KDOS entry */
	int ours;	/* carries LD_MARK */
} Unit;

static int unit_next(const char **cur, Unit *u)
{
	const char *s = *cur;

	if (!*s)
		return 0;
	memset(u, 0, sizeof(*u));
	u->p = s;
	u->entry = s[0] == '/';
	u->kdos = !strncmp(s, "/KDOS", 5);
	const char *nl = strchr(s, '\n');
	s = nl ? nl + 1 : s + strlen(s);
	/* An entry takes its indented lines and the blank ones after them; any
	 * other top-level line is a unit of its own. */
	while (u->entry && *s && (*s == ' ' || *s == '\t' || *s == '\n' ||
				 *s == '\r')) {
		const char *v = s;
		while (*v == ' ' || *v == '\t')
			v++;
		nl = strchr(s, '\n');
		size_t len = nl ? (size_t)(nl - v) : strlen(v);
		if (len >= 9 + strlen(LD_MARK) && !strncmp(v, "comment: ", 9) &&
		    !strncmp(v + 9, LD_MARK, strlen(LD_MARK)))
			u->ours = 1;
		s = nl ? nl + 1 : s + strlen(s);
	}
	u->n = (size_t)(s - u->p);
	*cur = s;
	return 1;
}

static int ends_blank(const KbBuf *b)
{
	return b->n == 0 || (b->n >= 2 && b->p[b->n - 1] == '\n' &&
			     b->p[b->n - 2] == '\n');
}

void kdt_loaders_merge(const char *conf, const char *block, KbBuf *out)
{
	const char *cur = conf;
	Unit u;
	int last = -1, i = 0;

	while (unit_next(&cur, &u)) {
		if (u.kdos)
			last = i;
		i++;
	}
	if (last < 0)
		last = i - 1;
	cur = conf;
	i = 0;
	int placed = !*block;
	while (unit_next(&cur, &u)) {
		if (!u.ours) {
			if (placed == 2) {
				if (!ends_blank(out))
					kb_buf_str(out, "\n");
				placed = 1;
			}
			kb_buf_add(out, u.p, u.n);
		}
		if (i == last && !placed) {
			if (out->n && out->p[out->n - 1] != '\n')
				kb_buf_str(out, "\n");
			if (!ends_blank(out))
				kb_buf_str(out, "\n");
			kb_buf_str(out, block);
			placed = 2;
		}
		i++;
	}
	if (!placed) {
		if (out->n && out->p[out->n - 1] != '\n')
			kb_buf_str(out, "\n");
		if (!ends_blank(out))
			kb_buf_str(out, "\n");
		kb_buf_str(out, block);
	}
	kb_buf_str(out, "");
}
