/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core — the KDOS systems a repair finds on this machine's disks
 *
 * A repair installs nothing and formats nothing that holds a file. This half
 * only reads: every root filesystem is mounted read-only and without its
 * journal replayed, what it says of itself is copied out, and it is let go.
 * The steps that write are install.c's, on the one system chosen here.
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "kinstall-core.h"

#define LOOK_DIR "/run/kinstall/look"

KiFound ki_found[KI_MAX_FOUND];
int ki_nfound;
char ki_locked[KI_MAX_FOUND][64];
int ki_nlocked;

/* The value of `key` in shell-style text, its quotes taken off. */
static int sh_value(const char *text, const char *key, char *out, size_t n)
{
	size_t kl = strlen(key);

	out[0] = 0;
	for (const char *l = text; l && *l; l = strchr(l, '\n')) {
		const char *v, *e;

		while (*l == '\n')
			l++;
		if (strncmp(l, key, kl) || l[kl] != '=')
			continue;
		v = l + kl + 1;
		e = v + strcspn(v, "\n");
		if (e > v + 1 && (*v == '"' || *v == '\'') && e[-1] == *v) {
			v++;
			e--;
		}
		if ((size_t)(e - v) >= n)
			e = v + n - 1;
		memcpy(out, v, (size_t)(e - v));
		out[e - v] = 0;
		return 1;
	}
	return 0;
}

static int ends_with(const char *s, const char *tail)
{
	size_t a = strlen(s), b = strlen(tail);

	return a >= b && !strcmp(s + a - b, tail);
}

static char *root_file(const char *root, const char *file)
{
	char p[PATH_MAX];

	snprintf(p, sizeof(p), "%s%s", root, file);
	return kb_read_all(p, NULL);
}

/* The accounts a person logs in as: 1000 and up, short of nobody, with a
 * shell that is one. The same rule the login screen lists users by. */
static void read_users(const char *root, KiFound *f)
{
	char *t = root_file(root, "/etc/passwd"), *save = NULL;

	f->nuser = 0;
	for (char *l = t ? strtok_r(t, "\n", &save) : NULL;
	     l && f->nuser < KI_FOUND_USERS; l = strtok_r(NULL, "\n", &save)) {
		char name[KI_USERNAME_MAX + 2], shell[128] = "";
		unsigned uid;

		if (sscanf(l, "%33[^:]:%*[^:]:%u:%*u:%*[^:]:%*[^:]:%127s", name,
			   &uid, shell) < 2 &&
		    sscanf(l, "%33[^:]:%*[^:]:%u:", name, &uid) != 2)
			continue;
		if (uid < 1000 || uid >= 65000 ||
		    strlen(name) > KI_USERNAME_MAX)
			continue;
		if (strrchr(l, ':'))
			kb_strlcpy(shell, strrchr(l, ':') + 1, sizeof(shell));
		if (ends_with(shell, "/nologin") ||
		    ends_with(shell, "/false"))
			continue;
		kb_strlcpy(f->user[f->nuser++], name, sizeof(f->user[0]));
	}
	free(t);
}

int ki_found_read(const char *root, KiFound *f, int slot)
{
	char id[32], p[PATH_MAX], *t;
	struct stat st;

	t = root_file(root, "/etc/os-release");
	if (!t)
		t = root_file(root, "/usr/lib/os-release");
	if (!t)
		return 0;
	sh_value(t, "ID", id, sizeof(id));
	if (strcmp(id, "kdos")) {
		free(t);
		return 0;
	}
	if (!sh_value(t, "PRETTY_NAME", f->name[slot], sizeof(f->name[slot])))
		kb_strlcpy(f->name[slot], "KDOS", sizeof(f->name[slot]));
	free(t);
	f->ready[slot] = 1;
	/* Written on a root's first confirmed boot (kdos-bootctl), so the slot
	 * whose mark is the later one is the slot confirmed last. */
	snprintf(p, sizeof(p), "%s/var/lib/kdos/loaders-searched", root);
	f->confirmed[slot] = stat(p, &st) ? 0 : (long long)st.st_mtime;
	snprintf(p, sizeof(p), "%s" KI_TABLE_KEPT, root);
	f->beside |= kb_path_exists(p);

	/* What both slots share is read from the slot confirmed last. */
	if (slot && f->ready[0] && f->confirmed[0] >= f->confirmed[1])
		return 1;
	snprintf(p, sizeof(p), "%s/etc/hostname", root);
	if (kb_read_line_file(p, f->host, sizeof(f->host)) < 0)
		f->host[0] = 0;
	snprintf(p, sizeof(p), "%s/etc/keymap", root);
	if (kb_read_line_file(p, f->keymap, sizeof(f->keymap)) < 0 ||
	    !ki_keymap_name_ok(f->keymap))
		f->keymap[0] = 0;
	snprintf(p, sizeof(p), "%s/etc/kdos/accent", root);
	if (kb_read_line_file(p, f->accent, sizeof(f->accent)) < 0 ||
	    !kcol_find(f->accent))
		f->accent[0] = 0;
	f->esp_uuid[0] = 0;
	t = root_file(root, "/etc/fstab");
	for (char *save = NULL, *l = t ? strtok_r(t, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save)) {
		char dev[96], dir[96];

		if (sscanf(l, "%95s %95s", dev, dir) == 2 &&
		    !strcmp(dir, "/boot/efi") && !strncmp(dev, "UUID=", 5))
			kb_strlcpy(f->esp_uuid, dev + 5, sizeof(f->esp_uuid));
	}
	free(t);
	read_users(root, f);
	return 1;
}

/* Mounted read-only with no journal replay, read, and let go. A filesystem
 * something else has mounted is read where it is; the root this program runs
 * from is not a system to repair from itself. 1 for a KDOS root, 0 for
 * anything else, -1 for the running one. */
static int look(const char *dev, const char *fstype, const char *at,
		KiFound *f, int slot)
{
	/* `ro` alone still replays the journal, which writes: under a session
	 * that hibernated with the filesystem mounted, that damages it. */
	const char *opt = !strcmp(fstype, "ext4")    ? "ro,noload"
			  : !strcmp(fstype, "btrfs") ? "ro,rescue=nologreplay"
						     : "ro,norecovery";
	KbArgv m = {0}, u = {0};
	int hit;

	if (at[0])
		return !strcmp(at, "/") ? -1 : ki_found_read(at, f, slot);
	kb_mkdir_p(LOOK_DIR);
	kb_argv_add(&m, "mount");
	kb_argv_add(&m, "-t");
	kb_argv_add(&m, fstype);
	kb_argv_add(&m, "-o");
	kb_argv_add(&m, opt);
	kb_argv_add(&m, dev);
	kb_argv_add(&m, LOOK_DIR);
	kb_argv_end(&m);
	if (kb_run(&m) != 0)
		return 0;
	hit = ki_found_read(LOOK_DIR, f, slot);
	kb_argv_add(&u, "umount");
	kb_argv_add(&u, LOOK_DIR);
	kb_argv_end(&u);
	kb_run(&u);
	return hit;
}

static int root_fs(const char *t)
{
	return !strcmp(t, "ext4") || !strcmp(t, "xfs") || !strcmp(t, "btrfs") ||
	       !strcmp(t, "f2fs");
}

/* The disk a device stands on, and the encrypted partition under it. */
static void found_under(KiFound *f, const char *kname)
{
	for (int i = 0; i < ki_ndisk; i++) {
		const Disk *d = &ki_disk[i];

		if (!ki_dev_on_disk(kname, d->name))
			continue;
		kb_strlcpy(f->disk, d->path, sizeof(f->disk));
		for (int k = 0; k < d->nparts; k++)
			if (!strcmp(d->part[k].fstype, "crypto_LUKS") &&
			    ki_dev_on_disk(kname, d->part[k].name))
				kb_strlcpy(f->luks, d->part[k].path,
					   sizeof(f->luks));
		return;
	}
}

static KiFound *found_new(void)
{
	KiFound *f;

	if (ki_nfound >= KI_MAX_FOUND)
		return NULL;
	f = &ki_found[ki_nfound];
	memset(f, 0, sizeof(*f));
	return f;
}

static void found_plain(const char *path, const char *kname, const Part *p)
{
	KiFound *f = found_new();

	if (!f || !root_fs(p->fstype) || p->remap[0] ||
	    look(path, p->fstype, p->mountpoint, f, 0) <= 0)
		return;
	kb_strlcpy(f->root[0], path, sizeof(f->root[0]));
	kb_strlcpy(f->uuid[0], p->uuid, sizeof(f->uuid[0]));
	found_under(f, kname);
	ki_nfound++;
}

static void luks_name(int i, char *out, size_t n)
{
	snprintf(out, n, i > 1 ? KI_LUKS_NAME "%d" : KI_LUKS_NAME, i);
}

/*
 * THE CONTAINERS THE PASSPHRASE OPENS ARE LEFT OPEN, the first under the name
 * the installed system uses for its own and the rest numbered after it,
 * because the steps that follow work inside them; Finish closes the one repaired. One the passphrase does not
 * open is listed as locked, so a front end asks for it.
 */
static void unlock_all(void)
{
	int opened = 0, at = 1;

	ki_nlocked = 0;
	for (int i = 0; i < ki_ndisk; i++)
		for (int k = 0; k < ki_disk[i].nparts; k++) {
			Part *p = &ki_disk[i].part[k];
			KbArgv a = {0};
			char name[32], node[64];

			if (strcmp(p->fstype, "crypto_LUKS") || p->held)
				continue;
			/* The first name nothing has: an earlier scan, with
			 * another passphrase, may have opened some. */
			for (;; at++) {
				luks_name(at, name, sizeof(name));
				snprintf(node, sizeof(node), "/dev/mapper/%s",
					 name);
				if (at >= KI_MAX_FOUND || !kb_path_exists(node))
					break;
			}
			kb_argv_add(&a, "cryptsetup");
			kb_argv_add(&a, "open");
			kb_argv_add(&a, "--key-file=-");
			kb_argv_add(&a, p->path);
			kb_argv_add(&a, name);
			kb_argv_end(&a);
			if (cfg.luks_pass[0] && !kb_path_exists(node) &&
			    kb_have_prog("cryptsetup") &&
			    kb_run_feed(&a, cfg.luks_pass,
					strlen(cfg.luks_pass)) == 0) {
				opened++;
				continue;
			}
			if (ki_nlocked < KI_MAX_FOUND)
				kb_strlcpy(ki_locked[ki_nlocked++], p->path,
					   sizeof(ki_locked[0]));
		}
	if (opened) {
		ki_lvm_reactivate();
		probe_disks();
	}
}

int ki_repair_scan(void)
{
	char mapped[PATH_MAX];

	ki_nfound = 0;
	unlock_all();
	for (int i = 0; i < ki_ndisk; i++)
		for (int k = 0; k < ki_disk[i].nparts; k++)
			found_plain(ki_disk[i].part[k].path,
				    ki_disk[i].part[k].name,
				    &ki_disk[i].part[k]);
	/* One root inside a container with no volume group. */
	for (int i = 1; i <= KI_MAX_FOUND; i++) {
		char name[32], node[64];
		Part p;

		luks_name(i, name, sizeof(name));
		snprintf(node, sizeof(node), "/dev/mapper/%s", name);
		if (!realpath(node, mapped))
			continue;
		probe_part(node, &p);
		found_plain(node, kb_basename(mapped), &p);
	}
	/* The slots, a group at a time: slot A is where a group's system is
	 * first looked for, and slot B alone is still one when A is lost. */
	for (int i = 0; i < ki_nlv; i++) {
		const Lv *a = &ki_lv[i], *b = NULL, *home = NULL;
		KiFound *f = found_new();
		int ga, gb = 0;

		if (!f || strcmp(a->lv, KI_LV_A))
			continue;
		for (int k = 0; k < ki_nlv; k++) {
			if (strcmp(ki_lv[k].vg, a->vg))
				continue;
			if (!strcmp(ki_lv[k].lv, KI_LV_B))
				b = &ki_lv[k];
			if (!strcmp(ki_lv[k].lv, KI_LV_HOME))
				home = &ki_lv[k];
		}
		ga = root_fs(a->fstype)
			     ? look(a->path, a->fstype, a->mountpoint, f, 0) : 0;
		if (b && root_fs(b->fstype) && ga >= 0)
			gb = look(b->path, b->fstype, b->mountpoint, f, 1);
		if (ga < 0 || gb < 0 || (!ga && !gb))
			continue;
		kb_strlcpy(f->root[0], a->path, sizeof(f->root[0]));
		kb_strlcpy(f->uuid[0], a->uuid, sizeof(f->uuid[0]));
		if (b) {
			kb_strlcpy(f->root[1], b->path, sizeof(f->root[1]));
			kb_strlcpy(f->uuid[1], b->uuid, sizeof(f->uuid[1]));
		}
		if (home)
			kb_strlcpy(f->home, home->path, sizeof(f->home));
		found_under(f, a->dm);
		ki_nfound++;
	}
	return ki_nfound;
}

const KiFound *ki_repair_pick(char *err, size_t n)
{
	if (!ki_nfound) {
		if (ki_nlocked)
			snprintf(err, n, "%s is encrypted, and %s", ki_locked[0],
				 cfg.luks_pass[0]
					 ? "the passphrase does not open it"
					 : "its passphrase was not given");
		else
			snprintf(err, n, "no KDOS system was found on this "
					 "machine's disks");
		return NULL;
	}
	if (!cfg.part_root[0]) {
		if (ki_nfound == 1)
			return &ki_found[0];
		snprintf(err, n, "%d KDOS systems were found; name the root of "
				 "the one to repair", ki_nfound);
		return NULL;
	}
	for (int i = 0; i < ki_nfound; i++)
		if (!strcmp(ki_found[i].root[0], cfg.part_root) ||
		    !strcmp(ki_found[i].root[1], cfg.part_root))
			return &ki_found[i];
	snprintf(err, n, "%s holds no KDOS system", cfg.part_root);
	return NULL;
}

int ki_repair_check(char *err, size_t n)
{
	const KiFound *f;

	if (!cfg.repair) {
		snprintf(err, n, "nothing was chosen to repair");
		return 1;
	}
	if (!(f = ki_repair_pick(err, n)))
		return 1;
	if (cfg.repair & KI_REPAIR_PASSWORD) {
		int known = 0;

		for (int i = 0; i < f->nuser; i++)
			known |= !strcmp(f->user[i], cfg.username);
		if (!known) {
			snprintf(err, n, "%s has no account '%s'", f->name[0][0]
				 ? f->name[0] : f->name[1], cfg.username);
			return 1;
		}
		if (ki_length_check(KI_LONG_PASSWORD, err, n))
			return 1;
		if (!cfg.userpass[0]) {
			snprintf(err, n, "set a new password for %s",
				 cfg.username);
			return 1;
		}
		if (strcmp(cfg.userpass, cfg.userpass2)) {
			snprintf(err, n, "the two passwords do not match");
			return 1;
		}
	}
	return 0;
}

int ki_repair_slot(const KiFound *f)
{
	if (!f->ready[0] || !f->ready[1])
		return f->ready[0] ? 0 : 1;
	return f->confirmed[1] > f->confirmed[0];
}

int ki_repair_state(const char *esp, const KiFound *f, int *active)
{
	char p[PATH_MAX], v[2][64] = { "", "" }, *t, *save = NULL;
	int act = -1;

	snprintf(p, sizeof(p), "%s/EFI/kdos/bootstate", esp);
	t = kb_read_all(p, NULL);
	for (char *l = t ? strtok_r(t, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save)) {
		char k[32], val[64] = "";

		if (sscanf(l, " %31[a-z_] = %63s", k, val) < 1)
			continue;
		if (!strcmp(k, "slot_a"))
			kb_strlcpy(v[0], val, sizeof(v[0]));
		else if (!strcmp(k, "slot_b"))
			kb_strlcpy(v[1], val, sizeof(v[1]));
		else if (!strcmp(k, "active"))
			act = !strcmp(val, "a") ? 0 : !strcmp(val, "b") ? 1 : -1;
	}
	free(t);
	/* A record of other filesystems, or whose active slot is no system,
	 * starts nothing: it is written again rather than believed. */
	if (act < 0 || !f->ready[act] || strcmp(v[act], f->uuid[act]))
		return 0;
	if (f->ready[!act] && strcmp(v[!act], f->uuid[!act]))
		return 0;
	*active = act;
	return 1;
}

int ki_repair_menu_ok(const char *esp, const KiFound *f)
{
	char p[PATH_MAX], *t, *save = NULL;
	int ours = 0, ok = 0;

	snprintf(p, sizeof(p), "%s/limine.conf", esp);
	t = kb_read_all(p, NULL);
	for (char *l = t ? strtok_r(t, "\n", &save) : NULL; l && !ok;
	     l = strtok_r(NULL, "\n", &save)) {
		if (l[0] == '/')
			ours = !strncmp(l, "/KDOS", 5);
		if (!ours || !strstr(l, "cmdline:"))
			continue;
		for (int i = 0; i < 2; i++)
			ok |= f->ready[i] && f->uuid[i][0] &&
			      strstr(l, "root=UUID=") &&
			      strstr(l, f->uuid[i]) != NULL;
	}
	free(t);
	return ok;
}

int ki_repair_esp(const KiFound *f, char *path, size_t n, int *format,
		  char *err, size_t en)
{
	const Disk *d = disk_by_path(f->disk);
	const Part *only = NULL;
	int nesp = 0;

	*format = 0;
	path[0] = 0;
	/* Its own disk's first: a copy of the disk carries the same UUID. */
	for (int own = 1; f->esp_uuid[0] && own >= 0; own--)
		for (int i = 0; i < ki_ndisk; i++)
			for (int k = 0; k < ki_disk[i].nparts; k++) {
				const Part *p = &ki_disk[i].part[k];

				if ((&ki_disk[i] == d) != own || p->remap[0] ||
				    strcasecmp(p->uuid, f->esp_uuid))
					continue;
				kb_strlcpy(path, p->path, n);
				return 0;
			}
	for (int k = 0; d && k < d->nparts; k++)
		if (d->part[k].is_esp && !d->part[k].remap[0] &&
		    (!d->part[k].fstype[0] ||
		     !strcmp(d->part[k].fstype, "vfat"))) {
			only = &d->part[k];
			nesp++;
		}
	if (nesp != 1) {
		snprintf(err, en, nesp ? "%s has %d EFI system partitions and "
					 "none of them is this system's"
				       : "%s has no EFI system partition",
			 f->disk, nesp);
		return -1;
	}
	kb_strlcpy(path, only->path, n);
	*format = !only->fstype[0];
	return 0;
}

int ki_repair_blank(const char *dev)
{
	unsigned char b[4096];
	int fd = open(dev, O_RDONLY | O_CLOEXEC), blank = 0;

	if (fd < 0)
		return 0;
	for (int i = 0; i < 256; i++) {
		blank = read(fd, b, sizeof(b)) == (ssize_t)sizeof(b);
		for (size_t k = 0; blank && k < sizeof(b); k++)
			blank = !b[k];
		if (!blank)
			break;
	}
	close(fd);
	return blank;
}

/* A file of the installed system replaced whole, its owner and mode kept. It
 * is someone's machine rather than a new install: a write that ends half way,
 * on a full disk say, must leave the old file. */
static int replace_file(const char *path, const char *data)
{
	char tmp[PATH_MAX];
	struct stat st;
	size_t n = strlen(data), off = 0;
	int fd, e;

	if ((size_t)snprintf(tmp, sizeof(tmp), "%s.kinstall", path) >=
		    sizeof(tmp) || stat(path, &st) < 0)
		return -1;
	unlink(tmp);
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
	if (fd < 0)
		return -1;
	while (off < n) {
		ssize_t w = write(fd, data + off, n - off);

		if (w < 0 && errno == EINTR)
			continue;
		if (w <= 0)
			break;
		off += (size_t)w;
	}
	if (off < n || fchown(fd, st.st_uid, st.st_gid) < 0 ||
	    fchmod(fd, st.st_mode & 07777) < 0 || fsync(fd) < 0) {
		e = errno;
		close(fd);
		unlink(tmp);
		errno = e;
		return -1;
	}
	if (close(fd) < 0 || rename(tmp, path) < 0) {
		e = errno;
		unlink(tmp);
		errno = e;
		return -1;
	}
	return 0;
}

int ki_repair_shadow(const char *root, const char *user, const char *hash)
{
	size_t ul = strlen(user);
	char path[PATH_MAX], *t, *save = NULL;
	KbBuf out = {0};
	int hit = 0;

	snprintf(path, sizeof(path), "%s/etc/shadow", root);
	if (!(t = kb_read_all(path, NULL)))
		return -1;
	for (char *l = strtok_r(t, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		if (!strncmp(l, user, ul) && l[ul] == ':') {
			char *rest = strchr(l + ul + 1, ':');

			rest = rest ? strchr(rest + 1, ':') : NULL;
			kb_buf_printf(&out, "%s:%s:%ld%s\n", user, hash,
				      (long)(time(NULL) / 86400),
				      rest ? rest : ":0:99999:7:::");
			hit = 1;
			continue;
		}
		kb_buf_printf(&out, "%s\n", l);
	}
	explicit_bzero(t, strlen(t));
	free(t);
	if (hit && !cfg.dry_run && replace_file(path, out.p) < 0)
		hit = -1;
	kb_buf_free(&out);
	return hit;
}

int ki_repair_fstab(const char *root, const char *uuid)
{
	char path[PATH_MAX], dir[96], dev[96], *t, *save = NULL;
	KbBuf out = {0};
	int hit = 0;

	snprintf(path, sizeof(path), "%s/etc/fstab", root);
	if (!(t = kb_read_all(path, NULL)))
		return errno == ENOENT ? 0 : -1;
	for (char *l = strtok_r(t, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		if (l[0] != '#' && sscanf(l, "%95s %95s", dev, dir) == 2 &&
		    !strcmp(dir, "/boot/efi")) {
			kb_buf_printf(&out, "UUID=%s%s\n", uuid,
				      strstr(l, dev) + strlen(dev));
			hit = 1;
			continue;
		}
		kb_buf_printf(&out, "%s\n", l);
	}
	free(t);
	if (hit && !cfg.dry_run && replace_file(path, out.p) < 0)
		hit = -1;
	kb_buf_free(&out);
	return hit;
}

int ki_repair_unsave(const char *esp)
{
	char p[PATH_MAX];
	int fd, rc;

	snprintf(p, sizeof(p), "%s/EFI/kdos/hibernate", esp);
	if (unlink(p) < 0)
		return errno == ENOENT || errno == ENOTDIR ? 0 : -1;
	/* On the disk before anything else is written there: a power cut in
	 * between must not find the note beside a changed filesystem. */
	fd = open(esp, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	rc = syncfs(fd);
	close(fd);
	return rc < 0 ? -1 : 1;
}

/* ── kinstall --dump repair ────────────────────────────────────────────── */

void ki_repair_dump(int json)
{
	KbBuf b = {0};

	if (!json) {
		for (int i = 0; i < ki_nfound; i++) {
			const KiFound *f = &ki_found[i];

			printf("%s  %s%s%s\n", f->root[f->ready[0] ? 0 : 1],
			       f->name[ki_repair_slot(f)],
			       f->host[0] ? ", " : "", f->host);
			for (int k = 0; k < 2 && f->root[1][0]; k++)
				printf("    slot %c   %s\n", 'a' + k,
				       f->ready[k] ? f->name[k]
						   : "holds no system");
			for (int k = 0; k < f->nuser; k++)
				printf("    account  %s\n", f->user[k]);
		}
		for (int i = 0; i < ki_nlocked; i++)
			printf("%s  encrypted; luks_passphrase opens it\n",
			       ki_locked[i]);
		if (!ki_nfound && !ki_nlocked)
			printf("no KDOS system was found on this machine's "
			       "disks\n");
		return;
	}
	kb_buf_str(&b, "{\n  \"systems\": [");
	for (int i = 0; i < ki_nfound; i++) {
		const KiFound *f = &ki_found[i];

		kb_buf_printf(&b, "%s\n    {\"root\": ", i ? "," : "");
		kb_json_str(&b, f->root[f->ready[0] ? 0 : 1]);
		kb_buf_str(&b, ", \"disk\": ");
		kb_json_str(&b, f->disk);
		kb_buf_str(&b, ", \"name\": ");
		kb_json_str(&b, f->name[ki_repair_slot(f)]);
		kb_buf_str(&b, ", \"hostname\": ");
		kb_json_str(&b, f->host);
		kb_buf_printf(&b, ", \"slots\": %d, \"encrypted\": %s, "
				  "\"users\": [", f->root[1][0] ? 2 : 1,
			      f->luks[0] ? "true" : "false");
		for (int k = 0; k < f->nuser; k++) {
			kb_buf_str(&b, k ? ", " : "");
			kb_json_str(&b, f->user[k]);
		}
		kb_buf_str(&b, "]}");
	}
	kb_buf_str(&b, ki_nfound ? "\n  ],\n  \"locked\": [" : "],\n  \"locked\": [");
	for (int i = 0; i < ki_nlocked; i++) {
		kb_buf_str(&b, i ? ", " : "");
		kb_json_str(&b, ki_locked[i]);
	}
	kb_buf_str(&b, "]\n}\n");
	fwrite(b.p, 1, b.n, stdout);
	kb_buf_free(&b);
}
