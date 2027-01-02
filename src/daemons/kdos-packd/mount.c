/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   the mount routes, and a box's root filesystem
 * ---------------------------------
 *
 * TWO ROUTES TO ONE MOUNT, AND WHICH ONE YOU GET DEPENDS ON THE KERNEL.
 * With CONFIG_EROFS_FS_BACKED_BY_FILE the kernel takes a regular file as the
 * source directly and there is no loop device at all; without it, mount(2)
 * answers ENOTBLK or EINVAL and the pack goes through a loop device. The
 * format does not care which — the trailing footer is invisible to both — so
 * the daemon tries
 * the cheap one, remembers the answer, and `status` reports it. A person
 * debugging a failed mount needs to know which one they are on.
 *
 * THE LOOP DEVICE IS SET UP WITH IOCTLS, NOT BY EXEC'ING losetup. This is a
 * root daemon; every process it starts is a process running as root, and the
 * output of losetup would then have to be parsed to learn the device name.
 * Two ioctls and no child is smaller than that in every direction.
 *
 * WHY MOUNTING AS ROOT IS THE WHOLE POINT: a ROOTLESS unpack records overlay
 * whiteouts and opaque markers in `trusted.overlay.*`, which the rootless
 * runtime cannot then read — that is the trap that forced the appbox image to
 * be flattened to one layer. This daemon is root, so the markers are real,
 * layering works, and an app pack may legitimately delete a file its base
 * provides. Measured: testing/notes/packs-w0.txt.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdarg.h>
#include <linux/loop.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
#include <sys/vfs.h>
#include <sys/xattr.h>
#include <unistd.h>

#include "kbase.h"
#include "ksig.h"
#include "packd.h"

#ifndef OVERLAYFS_SUPER_MAGIC
#define OVERLAYFS_SUPER_MAGIC 0x794c7630
#endif
#ifndef TMPFS_MAGIC
#define TMPFS_MAGIC 0x01021994
#endif
#ifndef EXT4_SUPER_MAGIC
#define EXT4_SUPER_MAGIC 0xEF53
#endif
#ifndef BTRFS_SUPER_MAGIC
#define BTRFS_SUPER_MAGIC 0x9123683E
#endif
#ifndef XFS_SUPER_MAGIC
#define XFS_SUPER_MAGIC 0x58465342
#endif
#ifndef F2FS_SUPER_MAGIC
#define F2FS_SUPER_MAGIC 0xF2F52010
#endif

/* The new mount API's values (linux/mount.h), under names of our own: glibc
 * declares the same names as enumerators in sys/mount.h. */
#define KD_FSOPEN_CLOEXEC 1u
#define KD_FSMOUNT_CLOEXEC 1u
#define KD_FSCONFIG_SET_STRING 1u
#define KD_FSCONFIG_CMD_CREATE 6u

KdRoute kd_route = KD_ROUTE_UNKNOWN;
KdBox kd_box[KD_BOXES];
int kd_nbox;

const char *kd_route_name(void)
{
	switch (kd_route) {
	case KD_ROUTE_FILE: return "file-backed";
	case KD_ROUTE_LOOP: return "loop device";
	default:            return "not yet used";
	}
}

/*
 * An overlay upperdir may NOT sit on overlayfs — measured, and the kernel says
 * so only at mount time, which is too late to choose. So the question is asked
 * of the filesystem instead, the same way kdos-appbox already asks it to pick
 * a container storage driver.
 */
int kd_fs_takes_upper(const char *path)
{
	struct statfs s;

	if (statfs(path, &s) != 0)
		return 0;
	switch ((unsigned long)s.f_type) {
	case EXT4_SUPER_MAGIC:
	case BTRFS_SUPER_MAGIC:
	case XFS_SUPER_MAGIC:
	case F2FS_SUPER_MAGIC:
	case TMPFS_MAGIC:
		return 1;
	default:
		/* overlayfs, squashfs, iso9660, and anything else this build
		 * has not been shown to work on: refused rather than guessed
		 * at, because the failure is silent data loss. */
		return 0;
	}
}

/* ── the loop route ────────────────────────────────────────────────────── */

/*
 * A loop device over `file`, its path in `node`: an open descriptor of it, or
 * -1. THE CALLER CLOSES IT AFTER ITS mount(2), never before:
 * LO_FLAGS_AUTOCLEAR empties the device at its last close, so between a close
 * and the mount only a program that happens to hold it (udev's probe) keeps
 * the pack there, and without one the mount finds no filesystem.
 */
static int loop_attach(const char *file, char *node, size_t n)
{
	int ctl, fd, dev = -1, num;

	fd = open(file, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;

	ctl = open("/dev/loop-control", O_RDWR | O_CLOEXEC);
	if (ctl < 0) {
		close(fd);
		return -1;
	}
	num = ioctl(ctl, LOOP_CTL_GET_FREE);
	close(ctl);
	if (num < 0) {
		close(fd);
		return -1;
	}
	snprintf(node, n, "/dev/loop%d", num);
	dev = open(node, O_RDONLY | O_CLOEXEC);
	if (dev < 0) {
		close(fd);
		return -1;
	}

	/*
	 * READ-ONLY on the loop device as well as on the mount. A pack is never
	 * modified in place — an update replaces the FILE — and a writable loop
	 * behind a read-only mount is a way for that to stop being true. One
	 * ioctl sets the file and the flags, so no reader sees the device with
	 * the one and not the other.
	 */
	struct loop_config cfg;
	memset(&cfg, 0, sizeof(cfg));
	cfg.fd = (unsigned)fd;
	cfg.info.lo_flags = LO_FLAGS_READ_ONLY | LO_FLAGS_AUTOCLEAR;
	kb_strlcpy((char *)cfg.info.lo_file_name, file, LO_NAME_SIZE);
	if (ioctl(dev, LOOP_CONFIGURE, &cfg) < 0) {
		int e = errno;

		close(dev);
		close(fd);
		errno = e;
		return -1;
	}
	close(fd);
	return dev;
}

/* ── mounting a pack ───────────────────────────────────────────────────── */

int kd_mount(int idx, char *msg, size_t n)
{
	KdPack *p = &kd_pack[idx];
	char dir[KD_PATH * 2];
	unsigned long flags = MS_RDONLY | MS_NOSUID | MS_NODEV;
	char node[64];
	int dev;

	if (p->mnt[0]) {
		snprintf(msg, n, "%s", p->mnt);
		return 0;
	}

	/*
	 * A PACK ON THE MEDIUM HAS NEVER BEEN VERIFIED; ONE IN THE STORE WAS
	 * VERIFIED WHEN IT WAS WRITTEN. `install` hashes what it moves in and
	 * only root can write the store afterwards, so re-hashing a 620 MB base
	 * on every mount would buy nothing and cost a full read of a file the
	 * kernel was about to read lazily. The medium is the other case
	 * entirely — `kdos app install` mounts straight off ISO9660 without a
	 * copy, so this is the only place that file is ever checked.
	 *
	 * Stated cost: every mount of a medium pack reads it once, which on a
	 * slow stick is seconds; a pack already mounted returns above and is
	 * not read again. The alternative is mounting bytes nobody
	 * looked at.
	 */
	if (p->origin == KD_ORIGIN_MEDIUM && !kd_fixture_trust) {
		KpkPack chk;
		KsigRing ring = {0};
		char who[KSIG_ID_HEX];
		KpkSigState sig;

		if (kpk_open(p->file, &chk) != 0) {
			snprintf(msg, n, "%s: unreadable on the medium", p->meta.id);
			return -1;
		}
		ksig_ring_load(&ring, KD_KEYS);
		sig = kpk_verify(&chk, &ring, who);
		/*
		 * KPK_SIG_NOKEY is refused with the other two: an empty ring
		 * permits no signed pack. It gets its own sentence because
		 * "bad signature" would send a reader to inspect the pack when
		 * the missing thing is the key. Note the asymmetry it leaves
		 * standing: KPK_SIG_NONE mounts, so a pack that is signed and
		 * uncheckable is treated more harshly than the same pack with
		 * no block at all. Loosening that is a policy decision about
		 * what unattributed means, not a bug fix.
		 */
		if (sig == KPK_SIG_HASH || sig == KPK_SIG_BAD ||
		    sig == KPK_SIG_NOKEY) {
			snprintf(msg, n, "%s: %s", p->meta.id,
				 kpk_sig_state_name(sig));
			return -1;
		}
	}

	snprintf(dir, sizeof(dir), "%s/%s", kd_mnt_dir(), p->meta.id);

	/*
	 * A DATA PACK IS MOUNTED noexec AND IS NEVER COMPOSED INTO A BOX ROOT.
	 * A data pack that ships a binary cannot run it — that is the rule that
	 * makes "there is no script near an untrusted artefact" true rather
	 * than merely intended.
	 */
	if (p->meta.kind == KPK_KIND_DATA)
		flags |= MS_NOEXEC;

	if (kd_fixture) {
		snprintf(msg, n, "%s -> %s (%s)", p->meta.id, dir,
			 p->meta.kind == KPK_KIND_DATA ? "ro,nosuid,nodev,noexec"
						       : "ro,nosuid,nodev");
		kb_strlcpy(p->mnt, dir, sizeof(p->mnt));
		return 0;
	}

	if (kb_mkdir_p(dir) != 0) {
		snprintf(msg, n, "cannot make %s", dir);
		return -1;
	}

	if (kd_route != KD_ROUTE_LOOP &&
	    mount(p->file, dir, "erofs", flags, NULL) == 0) {
		kd_route = KD_ROUTE_FILE;
	} else {
		if (kd_route == KD_ROUTE_UNKNOWN && errno != ENOTBLK &&
		    errno != EINVAL) {
			snprintf(msg, n, "%s: %s", p->meta.id, strerror(errno));
			rmdir(dir);
			return -1;
		}
		dev = loop_attach(p->file, node, sizeof(node));
		if (dev < 0) {
			snprintf(msg, n, "%s: no loop device (%s)", p->meta.id,
				 strerror(errno));
			rmdir(dir);
			return -1;
		}
		if (mount(node, dir, "erofs", flags, NULL) != 0) {
			snprintf(msg, n, "%s: %s", p->meta.id, strerror(errno));
			close(dev);
			rmdir(dir);
			return -1;
		}
		close(dev);
		kd_route = KD_ROUTE_LOOP;
	}

	kb_strlcpy(p->mnt, dir, sizeof(p->mnt));
	kd_log("mounted %s at %s (%s)", p->meta.id, dir, kd_route_name());
	snprintf(msg, n, "%s", dir);
	return 0;
}

int kd_unmount(int idx, char *msg, size_t n)
{
	KdPack *p = &kd_pack[idx];

	if (!p->mnt[0]) {
		snprintf(msg, n, "%s is not mounted", p->meta.id);
		return -1;
	}
	/*
	 * REFERENCE COUNTED, because two boxes legitimately share a runtime.
	 * Unmounting rt-gtk because one of them stopped would pull the
	 * lowerdir out from under the other, and the symptom is every path in
	 * a running application going ENOENT.
	 */
	if (p->refs) {
		snprintf(msg, n, "%s is used by %d box(es)", p->meta.id, p->refs);
		return -1;
	}
	if (!kd_fixture && umount2(p->mnt, 0) != 0) {
		snprintf(msg, n, "%s: %s", p->meta.id, strerror(errno));
		return -1;
	}
	if (!kd_fixture) {
		/* The loop device cleared itself with the unmount, and its
		 * number may be another program's by now. */
		rmdir(p->mnt);
	}
	snprintf(msg, n, "%s", p->mnt);
	p->mnt[0] = 0;
	return 0;
}

/* /proc/mounts writes a space, a tab, a newline and a backslash in a path as
 * a three-digit octal escape; anything else is the byte itself. */
static void mounts_unescape(char *s)
{
	char *o = s;

	for (; *s; s++) {
		if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' &&
		    s[2] >= '0' && s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
			*o++ = (char)((s[1] - '0') * 64 + (s[2] - '0') * 8 +
				      (s[3] - '0'));
			s += 3;
		} else {
			*o++ = *s;
		}
	}
	*o = 0;
}

/* One /proc/mounts line split in place into its source, mount point, type
 * and options. */
static int mounts_fields(char *line, char **src, char **dir, char **type,
			 char **opts)
{
	char *save = NULL;

	*src = strtok_r(line, " ", &save);
	if (!*src)
		return -1;
	*dir = strtok_r(NULL, " ", &save);
	*type = strtok_r(NULL, " ", &save);
	*opts = strtok_r(NULL, " ", &save);
	if (!*dir || !*type || !*opts)
		return -1;
	mounts_unescape(*dir);
	mounts_unescape(*opts);
	return 0;
}

/* The value of `key=` in a comma-separated option string, copied out. */
static int mount_opt(const char *opts, const char *key, char *out, size_t n)
{
	size_t kl = strlen(key);

	for (const char *o = opts; o && *o; o = strchr(o, ','), o = o ? o + 1 : NULL) {
		if (!strncmp(o, key, kl) && o[kl] == '=') {
			size_t len = strcspn(o + kl + 1, ",");

			if (len >= n)
				return -1;
			memcpy(out, o + kl + 1, len);
			out[len] = 0;
			return 0;
		}
	}
	return -1;
}

/*
 * A BOX COMPOSED BEFORE A RESTART IS COMPOSED STILL: its overlay at
 * /run/user/<uid>/kdos/boxes/<box>/root names its packs in `lowerdir`, and
 * the box and the references it holds on each pack are rebuilt from that.
 * A daemon that dropped them would answer `status` with no box while boxes
 * run, let `remove`, `rollback` and `install` take a pack a running box
 * reads, and mount a second overlay over the first's upper at the box's next
 * start, which the kernel refuses with EBUSY. A stack that names a mount this
 * daemon does not hold is left out and logged: its references cannot be
 * counted against a pack the table lacks.
 */
static int box_layer(const char *box, uid_t uid, const char **base, char *rel,
		     size_t cap);
__attribute__((format(printf, 3, 4)))
static int path_fmt(char *out, size_t cap, const char *fmt, ...);

static void adopt_box(const char *dir, const char *opts)
{
	const char *base = kd_mnt_dir();
	size_t bl = strlen(base);
	char name[64], lower[KD_PATH * 2], upper[KD_PATH];
	int stack[KD_STACK], nst = 0;
	unsigned uid;
	int off = 0;
	KdBox *b;

	if (sscanf(dir, "/run/user/%u/kdos/boxes/%63[^/]/root%n", &uid, name,
		   &off) != 2 || dir[off] || !kd_id_ok(name))
		return;
	if (mount_opt(opts, "lowerdir", lower, sizeof(lower)) != 0 ||
	    mount_opt(opts, "upperdir", upper, sizeof(upper)) != 0)
		return;
	if (kd_box_find(name, (uid_t)uid) >= 0 || kd_nbox >= KD_BOXES)
		return;
	/* lowerdir is highest priority first; the stack is kept in the
	 * solve's order, dependencies first, so it is filled from the end. */
	{
		char *save = NULL;
		int ids[KD_STACK], n = 0;

		for (char *l = strtok_r(lower, ":", &save); l;
		     l = strtok_r(NULL, ":", &save)) {
			int i = -1;

			if (n < KD_STACK && !strncmp(l, base, bl) && l[bl] == '/')
				i = kd_find(l + bl + 1);
			if (i < 0 || !kd_pack[i].mnt[0]) {
				kd_log("%s: its overlay names %s, which is not a "
				       "pack mounted here — not adopted", name, l);
				return;
			}
			ids[n++] = i;
		}
		for (int k = n - 1; k >= 0; k--)
			stack[nst++] = ids[k];
	}
	if (!nst)
		return;

	b = &kd_box[kd_nbox];
	memset(b, 0, sizeof(*b));
	kb_strlcpy(b->name, name, sizeof(b->name));
	kb_strlcpy(b->merged, dir, sizeof(b->merged));
	kb_strlcpy(b->upper, upper, sizeof(b->upper));
	(void)!mount_opt(opts, "workdir", b->work, sizeof(b->work));
	b->uid = (uid_t)uid;
	b->nstack = nst;
	memcpy(b->stack, stack, sizeof(stack[0]) * (size_t)nst);
	b->ephemeral = !strncmp(upper, "/run/user/", 10);
	/* An overlay kd_box_mount made names its upper and work by the
	 * descriptors it mounted through, so the box's own layout says where
	 * they are. */
	if (!strncmp(upper, "/proc/self/fd/", 14)) {
		const char *ubase;
		char urel[KD_PATH];
		int persistent = box_layer(name, (uid_t)uid, &ubase, urel,
					   sizeof(urel));

		if (persistent < 0 ||
		    path_fmt(b->upper, sizeof(b->upper), "%s/%s/upper", ubase,
			     urel) != 0 ||
		    path_fmt(b->work, sizeof(b->work), "%s/%s/work", ubase,
			     urel) != 0)
			b->upper[0] = b->work[0] = 0;
		b->ephemeral = persistent <= 0;
	}
	for (int i = 0; i < nst; i++)
		kd_pack[stack[i]].refs++;
	kd_nbox++;
	kd_log("adopted box %s of uid %u, already composed from %d pack(s)",
	       name, uid, nst);
}

/*
 * The daemon can be restarted while boxes are running, so the table is rebuilt
 * from what is actually mounted: the packs first, then every box's overlay
 * over them. A daemon that forgot would unmount a live box's own root the
 * first time somebody asked it to tidy up. `path` is /proc/mounts, or a copy
 * of one for the fixture.
 */
void kd_adopt_from(const char *path)
{
	size_t len = 0;
	char *mounts = kb_read_all(path, &len);
	char *copy, *line, *save;
	const char *base = kd_mnt_dir();
	size_t bl = strlen(base);

	if (!mounts)
		return;
	copy = kb_strdup(mounts);
	for (line = strtok_r(mounts, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *src, *dir, *type, *opts;
		int i;

		if (mounts_fields(line, &src, &dir, &type, &opts) != 0)
			continue;
		if (strncmp(dir, base, bl) || dir[bl] != '/')
			continue;
		i = kd_find(dir + bl + 1);
		if (i >= 0) {
			kb_strlcpy(kd_pack[i].mnt, dir, sizeof(kd_pack[i].mnt));
			/* The route is the one the live mount came by: its
			 * source is the loop device or the pack file. Left
			 * unknown, `status` says no pack has been mounted
			 * while packs are. The loop device clears itself on
			 * the last unmount (LO_FLAGS_AUTOCLEAR), so its number
			 * is recorded nowhere. */
			kd_route = !strncmp(src, "/dev/loop", 9) ? KD_ROUTE_LOOP
							      : KD_ROUTE_FILE;
			kd_log("adopted %s, already mounted (%s)",
			       kd_pack[i].meta.id, kd_route_name());
		}
	}
	for (line = strtok_r(copy, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *src, *dir, *type, *opts;

		if (mounts_fields(line, &src, &dir, &type, &opts) == 0 &&
		    !strcmp(type, "overlay"))
			adopt_box(dir, opts);
	}
	free(copy);
	free(mounts);
}

void kd_adopt(void)
{
	kd_adopt_from("/proc/mounts");
}

/* ── composing a box's root ────────────────────────────────────────────── */

/* A box is a name AND its user's uid: two users may each have a box of one
 * name, and each is its own overlay under its own runtime directory. */
int kd_box_find(const char *name, uid_t uid)
{
	for (int i = 0; i < kd_nbox; i++)
		if (!strcmp(kd_box[i].name, name) && kd_box[i].uid == uid)
			return i;
	return -1;
}

static const char *run_dir(uid_t uid)
{
	static char b[KD_PATH];
	snprintf(b, sizeof(b), "/run/user/%u", (unsigned)uid);
	return b;
}

/*
 * The caller's own home, from the password database rather than from
 * /home/<name>: a box's upper follows the user, and this is the one process
 * that must not guess where that is. KDOS_PACK_HOME moves it for the fixture,
 * which is how the live-stick fallback gets tested on a machine that is not a
 * live stick.
 */
static const char *home_of(uid_t uid)
{
	static char b[KD_PATH];
	const char *h = getenv("KDOS_PACK_HOME");
	struct passwd *pw;

	if (h && *h) {
		kb_strlcpy(b, h, sizeof(b));
		return b;
	}
	pw = getpwuid(uid);
	if (pw && pw->pw_dir && pw->pw_dir[0]) {
		kb_strlcpy(b, pw->pw_dir, sizeof(b));
		return b;
	}
	snprintf(b, sizeof(b), "/run/user/%u", (unsigned)uid);
	return b;
}

/*
 * A TRUNCATED PATH IS REFUSED, NOT SHORTENED. These build a box's upper and
 * merged directories; a silently cut path is a box whose writes land somewhere
 * else, which is the one failure in this file that loses somebody's work
 * rather than merely failing.
 */
__attribute__((format(printf, 3, 4)))
static int path_fmt(char *out, size_t cap, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(out, cap, fmt, ap);
	va_end(ap);
	return (n < 0 || (size_t)n >= cap) ? -1 : 0;
}

/*
 * Where a box's layer directory is: under the home's
 * .local/share/kdos/boxes when the home's filesystem takes an upper, else
 * under the runtime directory's kdos/boxes. Answers 1 for the home, 0 for
 * the runtime directory, -1 for a path too long; `*base` is the home or the
 * runtime directory, `rel` the rest.
 */
static int box_layer(const char *box, uid_t uid, const char **base, char *rel,
		     size_t cap)
{
	const char *home = home_of(uid);
	int persistent = kd_fs_takes_upper(home);

	*base = persistent ? home : run_dir(uid);
	if (path_fmt(rel, cap, "%s/%s",
		     persistent ? ".local/share/kdos/boxes" : "kdos/boxes",
		     box) != 0)
		return -1;
	return persistent;
}

static gid_t gid_of(uid_t uid)
{
	struct passwd *pw = getpwuid(uid);

	return pw ? pw->pw_gid : (gid_t)-1;
}

/*
 * EVERY DIRECTORY THIS DAEMON MAKES UNDER A USER'S HOME OR RUNTIME DIRECTORY
 * BELONGS TO THAT USER, the whole chain from `base` down, not only its last
 * component. A box's layer directory, ~/.local/share/kdos/boxes/<box>, is
 * where kdos-appbox makes the box's private ~/.local/bin and home as the
 * user; left root's, neither can be made, and the box then runs over the
 * host's ~/.local/bin, where a command it writes lands on the host's PATH.
 *
 * The walk is openat() with O_NOFOLLOW, one component at a time: the tree
 * is the user's, and a component they replaced with a link must not take a
 * mkdir or a chown made as root anywhere else. A component this daemon's
 * uid owns is handed to `uid`, whoever made it; one owned by anybody else is
 * left as it is. `create` 0 makes
 * nothing and answers 1 at the first component that is not there. `out`,
 * when not NULL, receives the last component's descriptor.
 */
int kd_user_dir(const char *base, const char *rel, uid_t uid, gid_t gid,
		int create, int *out, char *msg, size_t n)
{
	char comp[KD_PATH];
	const char *s = rel;
	uid_t self = geteuid();
	int fd = open(base, O_RDONLY | O_DIRECTORY | O_CLOEXEC);

	if (fd < 0) {
		snprintf(msg, n, "%s: %s", base, strerror(errno));
		return -1;
	}
	while (*s) {
		size_t len = strcspn(s, "/");
		struct stat st;
		int nfd;

		if (!len) {
			s++;
			continue;
		}
		if (len >= sizeof(comp) || (len == 1 && s[0] == '.') ||
		    (len == 2 && s[0] == '.' && s[1] == '.')) {
			snprintf(msg, n, "%s: not a plain path below %s", rel,
				 base);
			close(fd);
			return -1;
		}
		memcpy(comp, s, len);
		comp[len] = 0;
		s += len;
		if (create && mkdirat(fd, comp, 0755) != 0 && errno != EEXIST) {
			snprintf(msg, n, "cannot make %s in %s: %s", comp, base,
				 strerror(errno));
			close(fd);
			return -1;
		}
		nfd = openat(fd, comp, O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
				       O_CLOEXEC);
		close(fd);
		if (nfd < 0) {
			if (!create && errno == ENOENT)
				return 1;
			snprintf(msg, n, "%s/%s: not a directory of its own (%s)",
				 base, rel, strerror(errno));
			return -1;
		}
		fd = nfd;
		if (fstat(fd, &st) == 0 && st.st_uid == self && self != uid &&
		    fchown(fd, uid, gid) != 0) {
			snprintf(msg, n, "cannot give %s in %s to uid %u: %s", comp,
				 base, (unsigned)uid, strerror(errno));
			close(fd);
			return -1;
		}
	}
	if (out)
		*out = fd;
	else
		close(fd);
	return 0;
}

/*
 * The layer directories of one user's boxes, and the chain above them, that
 * root owns, given back to the user at start: kdos-appbox, running as the
 * user, cannot make a box's bin and home in a directory root owns, and the
 * box would then run over the host's ~/.local/bin. Answers how many it
 * changed.
 */
int kd_repair_home(const char *home, uid_t uid, gid_t gid)
{
	char msg[256];
	struct dirent *e;
	uid_t self = geteuid();
	int fd = -1, fixed = 0;
	DIR *d;

	if (self == uid ||
	    kd_user_dir(home, ".local/share/kdos/boxes", uid, gid, 0, &fd, msg,
			sizeof(msg)) != 0)
		return 0;
	d = fdopendir(fd);
	if (!d) {
		close(fd);
		return 0;
	}
	while ((e = readdir(d))) {
		struct stat st;
		int bfd;

		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		bfd = openat(dirfd(d), e->d_name, O_RDONLY | O_DIRECTORY |
						  O_NOFOLLOW | O_CLOEXEC);
		if (bfd < 0)
			continue;
		if (fstat(bfd, &st) == 0 && st.st_uid == self &&
		    fchown(bfd, uid, gid) == 0)
			fixed++;
		close(bfd);
	}
	closedir(d);
	return fixed;
}

/* Every account with a login's uid range and a home of its own: run once,
 * at start. */
void kd_repair_homes(void)
{
	struct passwd *pw;

	setpwent();
	while ((pw = getpwent())) {
		int fixed;

		if (pw->pw_uid < 1000 || pw->pw_uid >= 60000 || !pw->pw_dir ||
		    pw->pw_dir[0] != '/')
			continue;
		fixed = kd_repair_home(pw->pw_dir, pw->pw_uid, pw->pw_gid);
		if (fixed)
			kd_log("gave %d box director%s back to %s", fixed,
			       fixed == 1 ? "y" : "ies", pw->pw_name);
	}
	endpwent();
}

void (*kd_before_mount)(void);
const char *kd_ovl_defaults;

/*
 * A LAYER MADE UNDER THE KERNEL'S DEFAULTS IS MADE WHOLE BEFORE IT IS MOUNTED
 * WITH `metacopy=off`. A box mounted with metacopy on (the KDOS kernel's
 * default, and every box mount KDOS v0.2 made) leaves a chmod, chown, touch,
 * setxattr, link or rename of a pack's file as a sparse upper file marked
 * trusted.overlay.metacopy, whose data is still the pack's. A metacopy=off
 * mount refuses to look such a file up at all, so the box gets EPERM on it.
 * The upper is walked through the descriptor the mount walk took, without
 * following a link; when it holds a marked file, the layer is mounted once
 * more with metacopy on, as a detached mount nothing else can see, and each
 * marked file is opened for writing through it, which makes overlayfs copy
 * its data up and drop the mark, and the file's access and modification
 * times are set back to what it showed before, which that copy-up moves to
 * the moment of the conversion. Only regular files are opened, never
 * truncated. A file whose pack data cannot be found any longer stays as it
 * is and is counted in the log line.
 */
#define KD_META_DEPTH 128

static void meta_walk(int ufd, int mfd, int depth, unsigned *found,
		      unsigned *bad)
{
	struct dirent *e;
	struct stat st;
	DIR *d;
	int dfd = dup(ufd);

	if (dfd < 0)
		return;
	if (!(d = fdopendir(dfd))) {
		close(dfd);
		return;
	}
	/* A duplicate shares the offset, which the first walk left at the end. */
	rewinddir(d);
	while ((e = readdir(d))) {
		const char *nm = e->d_name;
		int f, cu, cm;

		if (!strcmp(nm, ".") || !strcmp(nm, ".."))
			continue;
		if (fstatat(ufd, nm, &st, AT_SYMLINK_NOFOLLOW) != 0)
			continue;
		if (S_ISDIR(st.st_mode)) {
			if (depth >= KD_META_DEPTH)
				continue;
			cu = openat(ufd, nm, O_RDONLY | O_DIRECTORY |
					     O_NOFOLLOW | O_CLOEXEC);
			cm = mfd < 0 ? -1 :
			     openat(mfd, nm, O_RDONLY | O_DIRECTORY |
					     O_NOFOLLOW | O_CLOEXEC);
			if (cu >= 0 && (mfd < 0 || cm >= 0))
				meta_walk(cu, cm, depth + 1, found, bad);
			if (cu >= 0)
				close(cu);
			if (cm >= 0)
				close(cm);
			if (mfd < 0 && *found)
				break;
			continue;
		}
		if (!S_ISREG(st.st_mode))
			continue;
		f = openat(ufd, nm, O_RDONLY | O_NOFOLLOW | O_NONBLOCK |
				    O_CLOEXEC);
		if (f < 0)
			continue;
		if (fgetxattr(f, "trusted.overlay.metacopy", NULL, 0) < 0) {
			close(f);
			continue;
		}
		close(f);
		(*found)++;
		if (mfd < 0)
			break;
		if (fstatat(mfd, nm, &st, AT_SYMLINK_NOFOLLOW) != 0 ||
		    !S_ISREG(st.st_mode) ||
		    (f = openat(mfd, nm, O_WRONLY | O_NOFOLLOW | O_NONBLOCK |
					 O_CLOEXEC)) < 0) {
			(*bad)++;
			continue;
		}
		{
			const struct timespec t[2] = { st.st_atim, st.st_mtim };
			(void)!futimens(f, t);
		}
		close(f);
	}
	closedir(d);
}

static int fs_string(int fs, const char *key, const char *val)
{
	return (int)syscall(SYS_fsconfig, fs, KD_FSCONFIG_SET_STRING, key, val,
			    0);
}

static void meta_whole(const char *box, const char *lower, int up, int wk)
{
	char upath[32], wpath[32];
	unsigned found = 0, bad = 0;
	int fs, mnt = -1;

	meta_walk(up, -1, 0, &found, &bad);
	if (!found)
		return;
	snprintf(upath, sizeof(upath), "/proc/self/fd/%d", up);
	snprintf(wpath, sizeof(wpath), "/proc/self/fd/%d", wk);
	fs = (int)syscall(SYS_fsopen, "overlay", KD_FSOPEN_CLOEXEC);
	if (fs < 0 || fs_string(fs, "lowerdir", lower) != 0 ||
	    fs_string(fs, "upperdir", upath) != 0 ||
	    fs_string(fs, "workdir", wpath) != 0 ||
	    fs_string(fs, "index", "off") != 0 ||
	    fs_string(fs, "redirect_dir", "on") != 0 ||
	    fs_string(fs, "metacopy", "on") != 0 ||
	    syscall(SYS_fsconfig, fs, KD_FSCONFIG_CMD_CREATE, NULL, NULL,
		    0) != 0 ||
	    (mnt = (int)syscall(SYS_fsmount, fs, KD_FSMOUNT_CLOEXEC, 0)) < 0) {
		kd_log("%s: cannot mount its layer to copy up metadata-only "
		       "files: %s", box, strerror(errno));
		if (fs >= 0)
			close(fs);
		return;
	}
	close(fs);
	found = 0;
	meta_walk(up, mnt, 0, &found, &bad);
	close(mnt);
	if (bad)
		kd_log("%s: %u of %u metadata-only file(s) could not be copied "
		       "up and stay unreadable", box, bad, found);
	else
		kd_log("%s: copied up %u metadata-only file(s)", box, found);
}

/*
 * The upper is where the box's writes land and the merged tree is entered by
 * a rootless container running as the caller: both, and every directory made
 * to hold them, are the caller's. `ubase`/`urel` name the box's layer
 * directory, `rbase` the runtime directory its root goes under.
 *
 * THE MOUNT GOES THROUGH THE DESCRIPTORS THE WALK TOOK, as /proc/self/fd/<n>
 * for the target, the upper and the work directory, never through the path
 * again. Every directory in both paths is the user's, so between the walk and
 * the mount they may swap one for a link: a target resolved from text would
 * put the overlay over /etc with an upper they write, and a work directory
 * resolved from text would have the kernel empty another directory's `work`.
 * mountinfo shows the target by its real path and the upper and work as the
 * descriptor names, so adopt_box finds the upper from the box, not from them.
 *
 * THE UPPER KEEPS AS LITTLE AS IT CAN IN WHAT A USER NAMESPACE CANNOT COPY.
 * kdos-box snapshots, rolls back and clones the upper with `podman unshare
 * cp -a`, which cannot read or write overlay's trusted.* attributes, and a
 * rollback swaps the copy in for the directory itself. So the mount turns
 * off what the KDOS kernel turns on by default and keeps in those
 * attributes: `index` records the upper's file handle in work/index, and the
 * copy swapped in is refused as stale until root deletes it; `metacopy`
 * makes a chmod or chown of a pack's file an empty sparse upper file, which
 * reads back as zeros once its attribute is lost; `redirect_dir` makes a
 * renamed pack directory an empty upper one whose contents come back only
 * through its attribute. With none of them written, a metadata change copies
 * the whole file up and a renamed pack directory is EXDEV, which mv answers
 * by copying it. Redirects are still followed (`follow`, not `off`): a layer
 * that already holds one keeps reading its renamed directory. The opaque
 * mark on a directory deleted and made again has no such switch, and a copy
 * loses it (known-gaps.md).
 */
int kd_box_mount(const char *ubase, const char *urel, const char *rbase,
		 const char *box, const char *lower, uid_t uid, gid_t gid,
		 char *msg, size_t n)
{
	char rel[KD_PATH], root[32];
	int up = -1, wk = -1, mfd = -1, rc = -1;
	KbBuf opt = {0};

	if (n)
		msg[0] = 0;
	if (path_fmt(rel, sizeof(rel), "%s/upper", urel) != 0 ||
	    kd_user_dir(ubase, rel, uid, gid, 1, &up, msg, n) != 0 ||
	    path_fmt(rel, sizeof(rel), "%s/work", urel) != 0 ||
	    kd_user_dir(ubase, rel, uid, gid, 1, &wk, msg, n) != 0 ||
	    path_fmt(rel, sizeof(rel), "kdos/boxes/%s/root", box) != 0 ||
	    kd_user_dir(rbase, rel, uid, gid, 1, &mfd, msg, n) != 0) {
		if (!msg[0])
			snprintf(msg, n, "the path to %s's layer is too long", box);
		goto out;
	}
	meta_whole(box, lower, up, wk);
	if (kd_before_mount)
		kd_before_mount();
	snprintf(root, sizeof(root), "/proc/self/fd/%d", mfd);
	if (kd_ovl_defaults)
		kb_buf_printf(&opt, "%s,", kd_ovl_defaults);
	kb_buf_printf(&opt, "lowerdir=%s,upperdir=/proc/self/fd/%d,"
			    "workdir=/proc/self/fd/%d,index=off,metacopy=off,"
			    "redirect_dir=follow", lower, up, wk);
	if (mount("overlay", root, "overlay", 0, opt.p) != 0)
		snprintf(msg, n, "overlay for %s: %s", box, strerror(errno));
	else
		rc = 0;
	kb_buf_free(&opt);
out:
	if (up >= 0)
		close(up);
	if (wk >= 0)
		close(wk);
	if (mfd >= 0)
		close(mfd);
	return rc;
}

/*
 * A box's root unmounted from the descriptor of the box directory the walk
 * took, and `root` in it not followed: a box directory the user replaced
 * with a link must not lead the unmount to another mount called `root`. A
 * descriptor on the root itself would hold the mount busy. 0 when it is gone
 * or was never mounted.
 */
int kd_box_unmount(const char *rbase, const char *box, uid_t uid, gid_t gid,
		   char *msg, size_t n)
{
	char rel[KD_PATH], root[48];
	int fd = -1, r;

	if (path_fmt(rel, sizeof(rel), "kdos/boxes/%s", box) != 0) {
		snprintf(msg, n, "the path to %s's root is too long", box);
		return -1;
	}
	r = kd_user_dir(rbase, rel, uid, gid, 0, &fd, msg, n);
	if (r == 1)
		return 0;
	if (r != 0)
		return -1;
	snprintf(root, sizeof(root), "/proc/self/fd/%d/root", fd);
	r = umount2(root, UMOUNT_NOFOLLOW);
	if (r != 0 && errno != EINVAL && errno != ENOENT) {
		snprintf(msg, n, "%s: %s", box, strerror(errno));
		close(fd);
		return -1;
	}
	close(fd);
	return 0;
}

int kd_compose(const char *box, char *const *ids, int nids, uid_t uid,
	       char *msg, size_t n)
{
	const KpkMeta *avail[KD_PACKS];
	int order[KD_STACK];
	char err[256];
	KbBuf lower = {0};
	KdBox *b;
	int at, nord;
	const char *ubase;
	char urel[KD_PATH];
	int persistent;

	if (!kd_id_ok(box)) {
		snprintf(msg, n, "a box name is [A-Za-z0-9._-]");
		return -1;
	}
	if (nids < 1 || nids > KD_STACK) {
		snprintf(msg, n, "a stack is 1 to %d packs", KD_STACK);
		return -1;
	}
	at = kd_box_find(box, uid);
	if (at >= 0) {
		snprintf(msg, n, "%s", kd_box[at].merged);
		return 0;
	}
	if (kd_nbox >= KD_BOXES) {
		snprintf(msg, n, "no room for another box");
		return -1;
	}

	for (int i = 0; i < kd_npack; i++)
		avail[i] = &kd_pack[i].meta;

	/*
	 * THE SOLVE IS THE DAEMON'S, NEVER THE CLIENT'S. A client that worked
	 * out its own stack could ask for one whose requirements are not met,
	 * and the result would be an application launching into a root
	 * filesystem missing the library it needs — which presents as the
	 * application being broken.
	 */
	nord = kpk_solve(avail, kd_npack, (const char *const *)ids, nids, order,
			 KD_STACK, err, sizeof(err));
	if (nord < 0) {
		snprintf(msg, n, "%s", err);
		return -1;
	}

	for (int i = 0; i < nord; i++) {
		if (kd_pack[order[i]].meta.kind == KPK_KIND_DATA) {
			/* A data pack is grafted, never composed: it is mounted
			 * noexec, and putting it in a root filesystem would be
			 * offering a /usr nothing in it can execute. */
			snprintf(msg, n, "%s is a data pack — graft it",
				 kd_pack[order[i]].meta.id);
			return -1;
		}
		if (kd_mount(order[i], msg, n) != 0)
			return -1;
	}

	b = &kd_box[kd_nbox];
	memset(b, 0, sizeof(*b));
	kb_strlcpy(b->name, box, sizeof(b->name));
	b->uid = uid;
	b->nstack = nord;
	memcpy(b->stack, order, sizeof(order[0]) * (size_t)nord);

	/* lowerdir is highest-priority FIRST, and the solve produced
	 * dependencies first — so it is walked backwards. Getting this the
	 * other way round makes the base shadow the application. */
	for (int i = nord - 1; i >= 0; i--)
		kb_buf_printf(&lower, "%s%s", i == nord - 1 ? "" : ":",
			      kd_pack[order[i]].mnt);

	persistent = box_layer(box, uid, &ubase, urel, sizeof(urel));
	if (persistent < 0 ||
	    path_fmt(b->upper, sizeof(b->upper), "%s/%s/upper", ubase,
		     urel) != 0 ||
	    path_fmt(b->work, sizeof(b->work), "%s/%s/work", ubase, urel) != 0) {
		snprintf(msg, n, "the path to %s's upper is too long", box);
		kb_buf_free(&lower);
		return -1;
	}
	/*
	 * A live session's $HOME is on the boot overlay and the kernel refuses
	 * to stack an upper on overlayfs. The fallback is tmpfs, and the box
	 * is MARKED EPHEMERAL in the log and in the `status` reply; the
	 * compose reply carries only the merged path. Losing somebody's work
	 * quietly is the failure the mark exists to avoid.
	 */
	b->ephemeral = !persistent;
	if (path_fmt(b->merged, sizeof(b->merged), "%s/kdos/boxes/%s/root",
		     run_dir(uid), box) != 0) {
		snprintf(msg, n, "the path to %s's root is too long", box);
		kb_buf_free(&lower);
		return -1;
	}

	if (kd_fixture) {
		snprintf(msg, n, "%s %s upper=%s%s", b->merged, lower.p,
			 b->upper, b->ephemeral ? " (ephemeral)" : "");
		kb_buf_free(&lower);
		for (int i = 0; i < nord; i++)
			kd_pack[order[i]].refs++;
		kd_nbox++;
		return 0;
	}

	if (kd_box_mount(ubase, urel, run_dir(uid), box, lower.p, uid,
			 gid_of(uid), msg, n) != 0) {
		kb_buf_free(&lower);
		return -1;
	}
	kb_buf_free(&lower);

	for (int i = 0; i < nord; i++)
		kd_pack[order[i]].refs++;
	kd_nbox++;
	kd_log("composed %s from %d packs at %s%s", box, nord, b->merged,
	       b->ephemeral ? " (ephemeral upper)" : "");
	snprintf(msg, n, "%s", b->merged);
	return 0;
}

int kd_decompose(const char *box, uid_t uid, char *msg, size_t n)
{
	int at = kd_box_find(box, uid);
	KdBox *b;

	if (at < 0) {
		snprintf(msg, n, "%s is not composed", box);
		return -1;
	}
	b = &kd_box[at];
	if (!kd_fixture && kd_box_unmount(run_dir(uid), box, uid, gid_of(uid),
					  msg, n) != 0)
		return -1;
	for (int i = 0; i < b->nstack; i++)
		if (b->stack[i] >= 0 && kd_pack[b->stack[i]].refs > 0)
			kd_pack[b->stack[i]].refs--;

	/*
	 * The packs stay mounted. A runtime that another box is using must not
	 * go, and one nobody is using costs a mount entry and no memory — the
	 * pages are the page cache's and the kernel reclaims them. Unmounting
	 * on the last reference would make the next launch pay for the mount
	 * again for no gain.
	 */
	snprintf(msg, n, "%s", b->merged);
	kd_box[at] = kd_box[--kd_nbox];
	return 0;
}
