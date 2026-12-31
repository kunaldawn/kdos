/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-bootctl hibernate — the disk image of a session, and who may wake it
 *
 *   kdos-bootctl hibernate [status]    whether this machine offers hibernation,
 *                                      and the first reason it does not
 *   kdos-bootctl hibernate refresh     answer that to elogind and the kernel
 *                                      (40_elogind.sh, and every change of the
 *                                      boot state)
 *   kdos-bootctl hibernate pre|post    around the image (elogind's sleep hook)
 *   kdos-bootctl hibernate claim <root-uuid>
 *   kdos-bootctl hibernate forget
 *   kdos-bootctl hibernate resume <dev> <offset> crypt|plain
 *   kdos-bootctl hibernate drop <dev> <offset>
 *                                      the initramfs's four steps
 *
 * THE NOTE ON THE ESP IS THE ONLY WAY BACK INTO AN IMAGE. `pre` writes
 * EFI/kdos/hibernate just before the kernel saves memory: the root and slot
 * running, the kernel's build, and where the image goes. The initramfs reads it
 * before any root is mounted and wakes the image only when this boot is that
 * slot on that kernel. The kernel cannot make that test: x86 restores an image
 * under any kernel, and it knows nothing of slots. An image woken over
 * filesystems another boot has written since destroys them, so the note is
 * deleted before the one attempt it allows and before any root is mounted
 * read-write, whatever the verdict was. With no note there is no resume. One
 * the initramfs had no boot state to find is deleted by `refresh`, later in
 * that boot.
 * There is no `resume=` on the command line: the kernel would act on one
 * without asking.
 *
 * THE ESP IS READ-ONLY WHILE THE MACHINE IS OFF. It is mounted in the session
 * the image holds, and the initramfs, the firmware and another system all write
 * it meanwhile. `pre` remounts it read-only, so the image holds no write of
 * it, and `post` mounts it afresh, so the woken session reads none of the FAT
 * it had cached.
 *
 * THE SWAP IS PINNED, NEVER LEFT TO BE FOUND. With /sys/power/resume unset the
 * kernel writes the image into the first swap area it has, and that is zram:
 * memory, which the power-off empties. `refresh` names the disk swap there, and
 * elogind then uses that area or none.
 *
 * A HOOK CANNOT REFUSE A SLEEP: elogind ignores its exit status unless it is
 * configured to send PrepareForSleep after the hooks, which would let a machine
 * suspend before its screen locked. `pre` refuses through the kernel instead,
 * with a resume_offset no swap area starts at, and the image write then fails
 * with nothing saved.
 *
 * KDOS_HIBERNATE_ROOT is a directory standing in for / in every /proc, /sys,
 * /dev and /run path here, for a test; nothing is mounted under it.
 * ---------------------------------
 */

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <linux/fiemap.h>
#include <linux/fs.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#include "kbase.h"
#include "kdos-tools.h"

/* Made by an initramfs that reads the note, on the /dev it hands to the root.
 * An update installed in place renews this program and leaves the initramfs,
 * and one that knows nothing of the note would start afresh over an image. */
#define WAKES "/dev/.kdos-hibernate"
#define DROPIN "/run/elogind/sleep.conf.d/55-kdos-hibernate.conf"

/* The kernel's swsusp_header fills one page: the image's own fields, then the
 * swap signature it replaced and its own in that signature's place. */
#define SIG_LEN 10
static const char SIG_IMAGE[SIG_LEN] = "S1SUSPEND";

typedef struct {
	char swap[PATH_MAX];	/* as /proc/swaps names it                    */
	char dev[64];		/* the block device's kernel name, `dm-2`     */
	char devno[32];		/* its `major:minor`                          */
	char uuid[64];		/* what `blkid -U` finds that device by       */
	uint64_t offset;	/* pages from its start to the swap header    */
	int crypt;		/* 1 when every disk under it is encrypted    */
	KdtNextBoot boot;
} Target;

static const char *under(const char *path)
{
	static char buf[4][PATH_MAX];
	static int at;
	const char *r = getenv("KDOS_HIBERNATE_ROOT");

	if (!r || !*r)
		return path;
	at = (at + 1) % 4;
	snprintf(buf[at], sizeof(buf[at]), "%s%s", r, path);
	return buf[at];
}

static int testing(void)
{
	const char *r = getenv("KDOS_HIBERNATE_ROOT");
	return r && *r;
}

static int say(char *why, size_t n, const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));
static int say(char *why, size_t n, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(why, n, fmt, ap);
	va_end(ap);
	return -1;
}

/* ── the kernel, the devices ───────────────────────────────────────────── */

static int read_line(const char *path, char *out, size_t n)
{
	out[0] = 0;
	if (kb_read_line_file(under(path), out, n) < 0)
		return -1;
	out[strcspn(out, "\r\n")] = 0;
	return out[0] ? 0 : -1;
}

/* One write(2): sysfs takes a value whole, and its refusal is the errno. */
static int write_sys(const char *path, const char *val)
{
	int fd = open(under(path), O_WRONLY | O_CLOEXEC |
				   (testing() ? O_TRUNC : 0));
	int rc;

	if (fd < 0)
		return -1;
	rc = write(fd, val, strlen(val)) == (ssize_t)strlen(val) ? 0 : -1;
	int e = errno;
	close(fd);
	errno = e;
	return rc;
}

/* The running kernel's GNU build id, in hex: the one name that differs between
 * two builds of the same version. "" when the kernel publishes none. */
static void build_id(char *out, size_t n)
{
	unsigned char b[8192];
	size_t len = 0, at = 0;
	int fd = open(under("/sys/kernel/notes"), O_RDONLY | O_CLOEXEC);

	out[0] = 0;
	if (fd < 0)
		return;
	for (ssize_t r; len < sizeof(b) &&
			(r = read(fd, b + len, sizeof(b) - len)) > 0;)
		len += (size_t)r;
	close(fd);
	while (at + 12 <= len) {
		uint32_t h[3];
		memcpy(h, b + at, sizeof(h));
		if (h[0] > len || h[1] > len)
			return;
		size_t name = at + 12, desc = name + ((h[0] + 3) & ~3u);
		if (desc + h[1] > len)
			return;
		if (h[2] == 3 && h[0] == 4 && !memcmp(b + name, "GNU", 4) &&
		    h[1] * 2 < n) {
			for (uint32_t i = 0; i < h[1]; i++)
				snprintf(out + i * 2, 3, "%02x", b[desc + i]);
			return;
		}
		at = desc + ((h[1] + 3) & ~3u);
	}
}

/* `path`, followed through its links, as a kernel block device name; -1 for
 * anything /sys knows no block device by. */
static int blockdev(const char *path, char *out, size_t n)
{
	char real[PATH_MAX], sys[PATH_MAX];

	if (!realpath(under(path), real))
		return -1;
	kb_strlcpy(out, kb_basename(real), n);
	snprintf(sys, sizeof(sys), "/sys/class/block/%s", out);
	return kb_path_exists(under(sys)) ? 0 : -1;
}

/* 1 when nothing can reach the disk from `dev` but through dm-crypt: it is a
 * crypt mapping, or everything it is made of is. */
static int encrypted(const char *dev, int depth)
{
	char p[PATH_MAX], id[256];
	int all = 0;

	snprintf(p, sizeof(p), "/sys/class/block/%s/dm/uuid", dev);
	if (read_line(p, id, sizeof(id)) == 0 && !strncmp(id, "CRYPT-", 6))
		return 1;
	if (depth > 8)
		return 0;
	snprintf(p, sizeof(p), "/sys/class/block/%s/slaves", dev);
	DIR *d = opendir(under(p));
	if (!d)
		return 0;
	for (struct dirent *e; (e = readdir(d));) {
		if (e->d_name[0] == '.')
			continue;
		all = encrypted(e->d_name, depth + 1);
		if (!all)
			break;
	}
	closedir(d);
	return all;
}

/* The identifier udev linked `dev` under in /dev/disk/by-uuid, which is the
 * one `blkid -U` takes in the initramfs. */
static int dev_uuid(const char *dev, char *out, size_t n)
{
	DIR *d = opendir(under("/dev/disk/by-uuid"));

	out[0] = 0;
	if (!d)
		return -1;
	for (struct dirent *e; !out[0] && (e = readdir(d));) {
		char l[PATH_MAX], to[PATH_MAX];
		if (e->d_name[0] == '.')
			continue;
		snprintf(l, sizeof(l), "%s/%s", under("/dev/disk/by-uuid"),
			 e->d_name);
		ssize_t r = readlink(l, to, sizeof(to) - 1);
		if (r <= 0)
			continue;
		to[r] = 0;
		if (!strcmp(kb_basename(to), dev))
			kb_strlcpy(out, e->d_name, n);
	}
	closedir(d);
	return out[0] ? 0 : -1;
}

/* /proc writes a blank, a tab, a newline and a backslash in a path as three
 * octal digits. In place. */
static void unescape(char *s)
{
	char *o = s;

	for (; *s; s++) {
		if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' &&
		    s[2] >= '0' && s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
			*o++ = (char)((s[1] - '0') << 6 | (s[2] - '0') << 3 |
				      (s[3] - '0'));
			s += 3;
		} else {
			*o++ = *s;
		}
	}
	*o = 0;
}

/* The device and type of the filesystem holding `path`: the deepest mount
 * point above it, the last one mounted there. The mount table and not st_dev,
 * which on btrfs is no block device. */
static int mount_of(const char *path, char *src, size_t sn, char *type,
		    size_t tn)
{
	char *mi = kb_read_all(under("/proc/self/mountinfo"), NULL);
	size_t best = 0;

	src[0] = type[0] = 0;
	for (char *l = mi; l && *l;) {
		char *nl = strchr(l, '\n');
		char mnt[PATH_MAX], fs[64], s[PATH_MAX];
		if (nl)
			*nl = 0;
		char *dash = strstr(l, " - ");
		if (dash && sscanf(l, "%*s %*s %*s %*s %4095s", mnt) == 1 &&
		    sscanf(dash + 3, "%63s %4095s", fs, s) == 2) {
			unescape(mnt);
			size_t m = strcmp(mnt, "/") ? strlen(mnt) : 0;
			if (m + 1 >= best && !strncmp(path, mnt, m) &&
			    path[m] == '/') {
				best = m + 1;
				unescape(s);
				kb_strlcpy(src, s, sn);
				kb_strlcpy(type, fs, tn);
			}
		}
		l = nl ? nl + 1 : NULL;
	}
	free(mi);
	return src[0] ? 0 : -1;
}

/* Where a swap file's first page lies on its device, in pages: what the kernel
 * compares resume_offset with. btrfs answers FIEMAP with addresses of its own
 * making, so its tool is asked. */
static int file_offset(const char *file, const char *type, uint64_t *pages)
{
	long page = sysconf(_SC_PAGESIZE);

	if (!strcmp(type, "btrfs")) {
		KbArgv a = {0};
		char out[64], *end;
		kb_argv_add(&a, "btrfs");
		kb_argv_add(&a, "inspect-internal");
		kb_argv_add(&a, "map-swapfile");
		kb_argv_add(&a, "-r");
		kb_argv_add(&a, file);
		kb_argv_end(&a);
		if (kb_run_capture(&a, out, sizeof(out)) != 0 ||
		    !isdigit((unsigned char)out[0]))
			return -1;
		*pages = strtoull(out, &end, 10);
		return *pages ? 0 : -1;
	}

	union {
		struct fiemap m;
		char room[sizeof(struct fiemap) + sizeof(struct fiemap_extent)];
	} f;
	memset(&f, 0, sizeof(f));
	f.m.fm_length = (uint64_t)page;
	f.m.fm_flags = FIEMAP_FLAG_SYNC;
	f.m.fm_extent_count = 1;
	int fd = open(under(file), O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	int rc = ioctl(fd, FS_IOC_FIEMAP, &f.m);
	close(fd);
	if (rc != 0 || f.m.fm_mapped_extents != 1 ||
	    f.m.fm_extents[0].fe_logical != 0 ||
	    (f.m.fm_extents[0].fe_flags &
	     (FIEMAP_EXTENT_UNKNOWN | FIEMAP_EXTENT_DATA_INLINE |
	      FIEMAP_EXTENT_ENCODED)) ||
	    f.m.fm_extents[0].fe_physical % (uint64_t)page)
		return -1;
	*pages = f.m.fm_extents[0].fe_physical / (uint64_t)page;
	return *pages ? 0 : -1;
}

/* ── may this machine hibernate ────────────────────────────────────────── */

static int has_word(const char *path, const char *want)
{
	char buf[4096];

	if (kb_read_file(under(path), buf, sizeof(buf)) <= 0)
		return 0;
	for (char *w = strtok(buf, " \t\r\n"); w; w = strtok(NULL, " \t\r\n"))
		if (!strcmp(w, want))
			return 1;
	return 0;
}

static unsigned long long mem_total_kb(void)
{
	char buf[4096];
	unsigned long long kb = 0;

	if (kb_read_file(under("/proc/meminfo"), buf, sizeof(buf)) <= 0)
		return 0;
	char *p = strstr(buf, "MemTotal:");
	if (p)
		sscanf(p, "MemTotal: %llu", &kb);
	return kb;
}

/* The largest swap area that is not memory. zram and a RAM disk are block
 * devices to /proc/swaps like any other, and hold nothing once the power is
 * off. A deleted swap file has no name to be found by after a restart. */
static unsigned long long largest_swap(char *path, size_t n, int *isfile)
{
	char *s = kb_read_all(under("/proc/swaps"), NULL);
	unsigned long long best = 0;

	path[0] = 0;
	for (char *l = s; l && *l;) {
		char *nl = strchr(l, '\n');
		char p[PATH_MAX], type[32];
		unsigned long long kb;
		if (nl)
			*nl = 0;
		if (sscanf(l, "%4095s %31s %llu", p, type, &kb) == 3 &&
		    kb > best) {
			size_t len = strlen(p);
			int file = !strcmp(type, "file");
			unescape(p);
			if (strncmp(p, "/dev/zram", 9) &&
			    strncmp(p, "/dev/ram", 8) &&
			    !(file && len > 13 &&
			      !strcmp(p + strlen(p) - 9, "(deleted)"))) {
				best = kb;
				kb_strlcpy(path, p, n);
				*isfile = file;
			}
		}
		l = nl ? nl + 1 : NULL;
	}
	free(s);
	return best;
}

/* A virtio-gpu display, on which 40_elogind.sh allows no suspend either: no
 * resume has been measured on that driver. */
static int on_virtio_gpu(void)
{
	DIR *d = opendir(under("/sys/bus/virtio/drivers/virtio_gpu"));
	int found = 0;

	if (!d)
		return 0;
	for (struct dirent *e; !found && (e = readdir(d));)
		found = !strncmp(e->d_name, "virtio", 6);
	closedir(d);
	return found;
}

/* An array, a pool, a cache, a mirror or a snapshot on this machine, by its
 * kernel name, or "". The initramfs starts every one it finds before the image
 * is woken, and starting one writes its metadata, which the image holds an
 * older copy of. lvm names a volume `LVM-<group and volume>` and the parts
 * under one that is not plain extents `LVM-<...>-<layer>`: -real for the
 * images of a RAID or mirror volume, -tpool, -cdata, -cow and others. A plain
 * or striped volume has none, so any layer refuses. */
static void restarted_volume(char *out, size_t n)
{
	DIR *d = opendir(under("/sys/class/block"));

	out[0] = 0;
	if (!d)
		return;
	for (struct dirent *e; !out[0] && (e = readdir(d));) {
		char p[PATH_MAX], id[256];
		int hit = !strncmp(e->d_name, "md", 2);
		snprintf(p, sizeof(p), "/sys/class/block/%s/dm/uuid",
			 e->d_name);
		if (!hit && !strncmp(e->d_name, "dm-", 3) &&
		    read_line(p, id, sizeof(id)) == 0)
			hit = !strncmp(id, "LVM-", 4) && strchr(id + 4, '-');
		if (hit)
			kb_strlcpy(out, e->d_name, n);
	}
	closedir(d);
}

/* 0 with the swap and the slot in `t`, else -1 with the reason in `why`. */
static int find_target(Target *t, char *why, size_t n)
{
	char src[PATH_MAX], type[64], root[64], rel[128];
	int isfile = 0;

	memset(t, 0, sizeof(*t));
	if (!has_word("/sys/power/state", "disk"))
		return say(why, n, "this kernel does not offer it");
	if (has_word("/proc/cmdline", "noresume"))
		return say(why, n, "this boot was started with noresume");
	if (on_virtio_gpu())
		return say(why, n, "a virtio-gpu display is not known to come "
				   "back");

	if (!kb_path_exists(under(WAKES)))
		return say(why, n, "the initramfs that started this machine "
				   "cannot wake a session");

	restarted_volume(root, sizeof(root));
	if (root[0])
		return say(why, n, "%s is part of an array, a pool, a cache or "
				   "a snapshot, which a start writes to", root);

	/* What the next start does unasked is what decides whether the image
	 * is woken or thrown away. */
	if (bootctl_next_boot(&t->boot) != 0)
		return say(why, n, "there is no boot state on the ESP");
	if (t->boot.slot < 0 || !t->boot.root[0])
		return say(why, n, "the running slot is not known");
	if (t->boot.trial)
		return say(why, n, "an update is waiting for a restart or for "
				   "this start to be confirmed");
	if (t->boot.next != t->boot.slot)
		return say(why, n, "the next start boots slot %c",
			   "AB"[t->boot.next == 1]);
	if (read_line("/proc/sys/kernel/osrelease", rel, sizeof(rel)) != 0)
		return say(why, n, "the running kernel is not known");
	if (t->boot.kernel[0] && strcmp(t->boot.kernel, rel))
		return say(why, n, "the next start boots kernel %s, not %s",
			   t->boot.kernel, rel);

	unsigned long long mem = mem_total_kb();
	unsigned long long kb = largest_swap(t->swap, sizeof(t->swap), &isfile);
	if (!mem)
		return say(why, n, "the size of memory is not known");
	if (!kb)
		return say(why, n, "there is no swap on a disk");
	if (kb < mem)
		return say(why, n, "%s holds %llu MiB and memory is %llu MiB",
			   t->swap, kb >> 10, (mem + 1023) >> 10);

	if (isfile) {
		if (mount_of(t->swap, src, sizeof(src), type,
			     sizeof(type)) != 0 ||
		    blockdev(src, t->dev, sizeof(t->dev)) != 0 ||
		    file_offset(t->swap, type, &t->offset) != 0)
			return say(why, n, "where %s lies on its disk is not "
					   "known", t->swap);
	} else if (blockdev(t->swap, t->dev, sizeof(t->dev)) != 0) {
		return say(why, n, "%s is no block device", t->swap);
	}
	snprintf(src, sizeof(src), "/sys/class/block/%s/dev", t->dev);
	if (read_line(src, t->devno, sizeof(t->devno)) != 0 ||
	    dev_uuid(t->dev, t->uuid, sizeof(t->uuid)) != 0)
		return say(why, n, "%s has no UUID to find it by", t->swap);

	t->crypt = encrypted(t->dev, 0);
	if (!t->crypt && mount_of("/", src, sizeof(src), type,
				  sizeof(type)) == 0 &&
	    blockdev(src, root, sizeof(root)) == 0 && encrypted(root, 0))
		return say(why, n, "the system is encrypted and %s is not",
			   t->swap);
	return 0;
}

/* ── telling elogind and the kernel ────────────────────────────────────── */

/* The offset is written first: writing `resume` makes the kernel look for an
 * image there at once, and it must look where this swap area starts. It finds
 * the ordinary signature of an area in use. */
static int pin(const Target *t)
{
	char now[64], off[32];

	snprintf(off, sizeof(off), "%" PRIu64, t->offset);
	if ((read_line("/sys/power/resume_offset", now, sizeof(now)) != 0 ||
	     strcmp(now, off)) &&
	    write_sys("/sys/power/resume_offset", off) != 0)
		return -1;
	if ((read_line("/sys/power/resume", now, sizeof(now)) != 0 ||
	     strcmp(now, t->devno)) &&
	    write_sys("/sys/power/resume", t->devno) != 0)
		return -1;
	return read_line("/sys/power/resume", now, sizeof(now)) == 0 &&
	       !strcmp(now, t->devno) ? 0 : -1;
}

static int allow(int yes)
{
	static const char text[] =
		"# Written by `kdos-bootctl hibernate refresh`.\n"
		"[Sleep]\nAllowHibernation=yes\n";
	char dir[PATH_MAX];

	if (!yes)
		return unlink(under(DROPIN)) == 0 || errno == ENOENT ? 0 : -1;
	kb_strlcpy(dir, under(DROPIN), sizeof(dir));
	*strrchr(dir, '/') = 0;
	if (kb_mkdir_p(dir) != 0)
		return -1;
	return kb_write_file_atomic(under(DROPIN), text);
}

static int refresh(Target *t, char *why, size_t n)
{
	int rc = find_target(t, why, n);

	if (rc == 0 && pin(t) != 0)
		rc = say(why, n, "the kernel refused %s as the resume device: "
				 "%s", t->swap, strerror(errno));
	if (allow(rc == 0) != 0)
		return say(why, n, "cannot write " DROPIN ": %s",
			   strerror(errno));
	return rc;
}

/* The boot state moved, so the answer may have. Only where an elogind runs to
 * hear it, and never for a state file that stands in for this machine's. */
void kdt_hibernate_refresh(void)
{
	const char *s = getenv("KDOS_BOOTSTATE");
	char why[512];
	Target t;

	if (!testing() && (geteuid() != 0 || (s && *s)))
		return;
	if (kb_is_dir(under("/run/elogind")))
		refresh(&t, why, sizeof(why));
}

/* ── the note ──────────────────────────────────────────────────────────── */

typedef struct {
	char slot[8], root[80], swap[80], offset[32], crypt[8];
	char kernel[128], version[256], build[160];
} Note;

static const struct {
	const char *key;
	size_t at, len;
} NOTE_KEYS[] = {
#define F(k, f) { k, offsetof(Note, f), sizeof(((Note *)0)->f) }
	F("slot", slot), F("root", root), F("swap", swap),
	F("offset", offset), F("crypt", crypt), F("kernel", kernel),
	F("kernel_version", version), F("kernel_build", build),
#undef F
};
#define NKEYS (sizeof(NOTE_KEYS) / sizeof(NOTE_KEYS[0]))

static void this_kernel(Note *k)
{
	read_line("/proc/sys/kernel/osrelease", k->kernel, sizeof(k->kernel));
	read_line("/proc/sys/kernel/version", k->version, sizeof(k->version));
	build_id(k->build, sizeof(k->build));
}

/* `<ESP>/EFI/kdos/hibernate`, beside the state file. */
static int note_path(char *out, size_t n)
{
	char esp[PATH_MAX];

	if (bootctl_esp(esp, sizeof(esp)) != 0)
		return -1;
	return snprintf(out, n, "%s/EFI/kdos/hibernate", esp) < (int)n ? 0 : -1;
}

static int all_of(const char *s, const char *set)
{
	return s[0] && !s[strspn(s, set)];
}

/* The initramfs hands the UUID and the offset to a shell, and a file on the ESP
 * is one anybody with the disk can edit: each is held to its own alphabet, and
 * a note failing it is no note. */
static int note_read(Note *note)
{
	char path[PATH_MAX];
	size_t len = 0;

	memset(note, 0, sizeof(*note));
	if (note_path(path, sizeof(path)) != 0)
		return -1;
	char *data = kb_read_all(path, &len);
	if (!data)
		return -1;
	for (char *l = data; l && *l;) {
		char *nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		char *eq = strstr(l, " = ");
		for (size_t i = 0; eq && i < NKEYS; i++)
			if ((size_t)(eq - l) == strlen(NOTE_KEYS[i].key) &&
			    !strncmp(l, NOTE_KEYS[i].key, (size_t)(eq - l)))
				kb_strlcpy((char *)note + NOTE_KEYS[i].at,
					   eq + 3, NOTE_KEYS[i].len);
		l = nl ? nl + 1 : NULL;
	}
	free(data);
	return all_of(note->swap, "0123456789abcdefABCDEF-") &&
	       all_of(note->offset, "0123456789") &&
	       (!strcmp(note->crypt, "crypt") || !strcmp(note->crypt, "plain"))
		       ? 0 : -1;
}

static int note_write(const Target *t)
{
	char path[PATH_MAX];
	KbBuf b = {0};
	Note k;

	memset(&k, 0, sizeof(k));
	this_kernel(&k);
	if (!k.kernel[0] || note_path(path, sizeof(path)) != 0)
		return -1;
	kb_buf_printf(&b,
		      "# A hibernated session. Written by kdos-bootctl; the next "
		      "start reads it\n# once and deletes it.\n"
		      "slot = %s\nroot = %s\nswap = %s\noffset = %" PRIu64 "\n"
		      "crypt = %s\nkernel = %s\nkernel_version = %s\n"
		      "kernel_build = %s\n",
		      t->boot.slot ? "b" : "a", t->boot.root, t->uuid,
		      t->offset, t->crypt ? "crypt" : "plain", k.kernel,
		      k.version, k.build);
	int rc = bootctl_esp_write(path, b.p, b.n);
	kb_buf_free(&b);
	return rc;
}

/* 0 when no note is left on the disk. */
static int note_forget(void)
{
	char path[PATH_MAX];

	if (note_path(path, sizeof(path)) != 0)
		return -1;
	if (unlink(path) != 0)
		return errno == ENOENT ? 0 : -1;
	*strrchr(path, '/') = 0;
	return bootctl_esp_settle(path);
}

/* ── around the image: the sleep hook ──────────────────────────────────── */

static int run_mount(const char *opts, const char *esp)
{
	KbArgv a = {0};

	if (testing())
		return 0;
	kb_argv_add(&a, "mount");
	if (opts) {
		kb_argv_add(&a, "-o");
		kb_argv_add(&a, opts);
	}
	kb_argv_add(&a, esp);
	kb_argv_end(&a);
	return kb_run(&a);
}

static void complain(const char *fmt, ...)
	__attribute__((format(printf, 1, 2)));
static void complain(const char *fmt, ...)
{
	char msg[1024];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	fprintf(stderr, "bootctl: %s\n", msg);
	if (!testing())
		syslog(LOG_DAEMON | LOG_ERR, "hibernate: %s", msg);
}

static int hook_pre(void)
{
	char why[512], esp[PATH_MAX] = "";
	Target t;
	int rc = refresh(&t, why, sizeof(why));

	bootctl_esp(esp, sizeof(esp));
	if (rc == 0 && note_write(&t) != 0)
		rc = say(why, sizeof(why), "cannot write to the ESP: %s",
			 strerror(errno));
	if (rc == 0 && run_mount("remount,ro", esp) != 0)
		rc = say(why, sizeof(why), "%s is being written to", esp);
	if (rc == 0)
		return 0;
	complain("not hibernating: %s", why);
	note_forget();
	/* No swap area starts at the last sector there can be. */
	if (write_sys("/sys/power/resume_offset", "18446744073709551615") != 0)
		complain("cannot stop the kernel from saving an image this "
			 "machine will not wake: %s", strerror(errno));
	return 1;
}

/*
 * Runs in the woken session, and in one whose image was never written. The ESP
 * is unmounted and mounted, not remounted: only the last close of the device
 * drops what this session had cached of it. One a program holds open stays
 * read-only until the next restart, since writing it from that cache could put
 * back a FAT another system has changed.
 */
static int hook_post(void)
{
	char why[512], esp[PATH_MAX];
	Target t;
	int rc = 0;

	if (bootctl_esp(esp, sizeof(esp)) != 0)
		return 1;
	if (!testing()) {
		int busy = 1;
		for (int i = 0; busy && i < 20; i++) {
			if (i)
				usleep(250000);
			busy = umount2(esp, 0) != 0 && errno == EBUSY;
		}
		if (busy) {
			complain("%s is in use and stays read-only until the "
				 "next restart", esp);
			rc = 1;
		} else if (run_mount(NULL, esp) != 0) {
			complain("cannot mount %s again", esp);
			rc = 1;
		}
	}
	if (rc == 0 && note_forget() != 0)
		complain("cannot delete the hibernation note on %s: %s", esp,
			 strerror(errno));
	refresh(&t, why, sizeof(why));
	return rc;
}

/* ── the initramfs ─────────────────────────────────────────────────────── */

/*
 * `claim <root-uuid>`: may this boot, which is about to mount that root, wake
 * the image the note names. Prints `<uuid> <offset> crypt|plain` for any note
 * that can be read, since an image that is refused is dropped by the same three
 * words. 0 to wake it, 1 to refuse it with the reason on stderr, 2 when there
 * is no note.
 */
static int cmd_claim(const char *root)
{
	char path[PATH_MAX];
	Note note, now;

	if (note_path(path, sizeof(path)) != 0 || !kb_path_exists(path))
		return 2;
	if (note_read(&note) != 0) {
		fprintf(stderr, "bootctl: the hibernation note cannot be read; "
				"starting afresh\n");
		return 1;
	}
	printf("%s %s %s\n", note.swap, note.offset, note.crypt);
	memset(&now, 0, sizeof(now));
	this_kernel(&now);
	static const char *const words[] = { "noresume", "single", "emergency" };
	for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++)
		if (has_word("/proc/cmdline", words[i])) {
			fprintf(stderr, "bootctl: started with `%s`; the "
					"hibernated session is dropped\n",
				words[i]);
			return 1;
		}
	if (!note.root[0] || strcmp(note.root, root)) {
		fprintf(stderr, "bootctl: the hibernated session is slot %s's "
				"and this start is not; it is dropped\n",
			note.slot);
		return 1;
	}
	if (!note.kernel[0] || strcmp(note.kernel, now.kernel) ||
	    strcmp(note.version, now.version) ||
	    strcmp(note.build, now.build)) {
		fprintf(stderr, "bootctl: the hibernated session ran kernel %s, "
				"another build than this %s; it is dropped\n",
			note.kernel, now.kernel);
		return 1;
	}
	return 0;
}

/* The page holding the swap header, or the image's once one is written over
 * it: 1 with the page in `b` when an image is there. */
static int image_at(int fd, uint64_t offset, unsigned char *b, size_t page)
{
	return offset <= (uint64_t)INT64_MAX / page - 1 &&
	       pread(fd, b, page, (off_t)(offset * page)) == (ssize_t)page &&
	       !memcmp(b + page - SIG_LEN, SIG_IMAGE, SIG_LEN);
}

static int parse_offset(const char *s, uint64_t *out)
{
	if (!all_of(s, "0123456789"))
		return -1;
	errno = 0;
	*out = strtoull(s, NULL, 10);
	return errno ? -1 : 0;
}

/* Returns only when there was nothing to wake or it could not be: a woken
 * image replaces this kernel's memory, this process included. */
static int cmd_resume(const char *dev, const char *off, const char *crypt)
{
	unsigned char b[65536];
	size_t page = (size_t)sysconf(_SC_PAGESIZE);
	char name[64], sys[PATH_MAX], devno[32];
	uint64_t offset;

	if (parse_offset(off, &offset) != 0 || page > sizeof(b))
		return 2;
	if (blockdev(dev, name, sizeof(name)) != 0) {
		fprintf(stderr, "bootctl: %s is no block device\n", dev);
		return 1;
	}
	/* A disk plugged in with the swap's UUID in the clear must not stand in
	 * for the one inside the container. */
	if (!strcmp(crypt, "crypt") && !encrypted(name, 0)) {
		fprintf(stderr, "bootctl: %s is not encrypted and the "
				"hibernated session's swap was\n", dev);
		return 1;
	}
	int fd = open(under(dev), O_RDONLY | O_CLOEXEC);
	int there = fd >= 0 && image_at(fd, offset, b, page);
	if (fd >= 0)
		close(fd);
	if (!there) {
		fprintf(stderr, "bootctl: no hibernated session on %s\n", dev);
		return 1;
	}
	snprintf(sys, sizeof(sys), "/sys/class/block/%s/dev", name);
	if (read_line(sys, devno, sizeof(devno)) != 0 ||
	    write_sys("/sys/power/resume_offset", off) != 0 ||
	    write_sys("/sys/power/resume", devno) != 0)
		fprintf(stderr, "bootctl: the kernel refused %s: %s\n", dev,
			strerror(errno));
	fprintf(stderr, "bootctl: the hibernated session could not be woken; "
			"starting afresh\n");
	return 1;
}

/* The swap area's own signature back over the image's, as the kernel does, so
 * the area is swap again and nothing can take it for an image. */
static int cmd_drop(const char *dev, const char *off)
{
	unsigned char b[65536];
	size_t page = (size_t)sysconf(_SC_PAGESIZE);
	uint64_t offset;
	int rc = 0;

	if (parse_offset(off, &offset) != 0 || page > sizeof(b))
		return 2;
	int fd = open(under(dev), O_RDWR | O_CLOEXEC);
	if (fd < 0) {
		fprintf(stderr, "bootctl: cannot open %s: %s\n", dev,
			strerror(errno));
		return 1;
	}
	if (image_at(fd, offset, b, page)) {
		unsigned char *orig = b + page - 2 * SIG_LEN;
		if (memcmp(orig, "SWAPSPACE2", SIG_LEN) &&
		    memcmp(orig, "SWAP-SPACE", SIG_LEN))
			memcpy(orig, "\0\0\0\0\0\0\0\0\0\0", SIG_LEN);
		if (pwrite(fd, orig, SIG_LEN,
			   (off_t)(offset * page + page - SIG_LEN)) != SIG_LEN ||
		    fsync(fd) != 0) {
			fprintf(stderr, "bootctl: cannot drop the image on %s: "
					"%s\n", dev, strerror(errno));
			rc = 1;
		}
	}
	close(fd);
	return rc;
}

/*
 * A note found by `refresh` is one the initramfs never read: this start had no
 * boot state to look beside, and it has mounted the filesystems of the saved
 * session read-write. Nothing may wake that session any more. In a woken
 * session `post` deletes the note, and no service script runs.
 */
static void discard_unread(void)
{
	char path[PATH_MAX], dev[PATH_MAX];
	Note note;

	if (note_path(path, sizeof(path)) != 0 || !kb_path_exists(path))
		return;
	int known = note_read(&note) == 0;
	if (note_forget() != 0)
		complain("cannot delete the hibernation note on the ESP: %s",
			 strerror(errno));
	if (known) {
		snprintf(dev, sizeof(dev), "/dev/disk/by-uuid/%s", note.swap);
		cmd_drop(dev, note.offset);
	}
	complain("this start did not look for the hibernated session; it is "
		 "dropped");
}

int kdt_hibernate_cmd(int argc, char **argv)
{
	const char *cmd = argc > 2 ? argv[2] : "status";
	char why[512] = "";
	Target t;

	if (!strcmp(cmd, "status") && argc <= 3) {
		if (!testing() && geteuid() != 0) {
			fprintf(stderr, "bootctl: only root can read the boot "
					"state\n");
			return 1;
		}
		if (find_target(&t, why, sizeof(why)) != 0) {
			printf("hibernation is not offered: %s\n", why);
			return 1;
		}
		printf("hibernation is offered, into %s\n", t.swap);
		return 0;
	}
	if (!strcmp(cmd, "refresh") && argc == 3) {
		discard_unread();
		if (refresh(&t, why, sizeof(why)) != 0)
			printf("hibernation is off: %s\n", why);
		else
			printf("hibernation is on, into %s\n", t.swap);
		return 0;
	}
	if (!strcmp(cmd, "pre") && argc == 3)
		return hook_pre();
	if (!strcmp(cmd, "post") && argc == 3)
		return hook_post();
	if (!strcmp(cmd, "claim") && argc == 4)
		return cmd_claim(argv[3]);
	if (!strcmp(cmd, "forget") && argc == 3)
		return note_forget() == 0 ? 0 : 1;
	if (!strcmp(cmd, "resume") && argc == 6)
		return cmd_resume(argv[3], argv[4], argv[5]);
	if (!strcmp(cmd, "drop") && argc == 5)
		return cmd_drop(argv[3], argv[4]);
	fprintf(stderr, "usage: kdos-bootctl hibernate [status|refresh|pre|post|"
			"claim <root-uuid>|\n"
			"                               forget|resume <dev> "
			"<offset> crypt|plain|\n"
			"                               drop <dev> <offset>]\n");
	return 2;
}
