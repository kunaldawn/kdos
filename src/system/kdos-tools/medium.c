/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   a release's packages on this machine's own media
 * ---------------------------------
 *
 * TWO LAYOUTS, ONE INDEX. The offline ISO carries the build's binhost as a
 * directory, /sources/binhost, its own signed kdos-update.idx beside the
 * files. The APPLICATION VOLUMES carry the same files for a stick whose
 * file system holds no file of 4 GiB: plain tar archives under 2 GiB each,
 *
 *   kdos-apps-<version>-<NN>-of-<MM>.tar
 *
 * each opening with the same index and signature and then holding whole
 * packages (script/app-volumes.sh writes them). They lie at the top of a
 * stick or in its folder kdos-apps, with nothing joined or unpacked. The
 * STEM of a set, <directory>/kdos-apps-<version>, stands for its volumes as
 * a directory name stands for its files.
 *
 * NOTHING IS MOUNTED AND NOTHING IS TRUSTED. A volume is read as a file, by
 * this process, so a hostile archive never reaches a kernel file system
 * driver. What it says decides only which bytes are copied out: relidx.c
 * verifies the index's signature against the host keyring before it reads
 * an entry, and keeps a file only with the size and SHA-256 that index gives
 * it. A header that is not a plain ustar file ends the reading of its
 * volume, and every length is checked against the file's real size.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "kbase.h"
#include "medium.h"

#define KM_BLOCK 512
#define KM_MAX_VOLS 99
#define KM_PREFIX "kdos-apps-"
#define KM_FOLDER "kdos-apps"
#define KM_LIST "kdos-apps.list"
#define KM_INDEX "kdos-update.idx"

/* ── one volume ────────────────────────────────────────────────────────── */

/* An octal header field of `n` bytes, or -1. A field written base-256, for a
 * file of 8 GiB or more, is refused: no volume holds one. */
static long long tar_octal(const unsigned char *f, size_t n)
{
	long long v = 0;
	size_t i = 0;

	while (i < n && f[i] == ' ')
		i++;
	if (i == n || f[i] < '0' || f[i] > '7')
		return -1;
	for (; i < n && f[i] >= '0' && f[i] <= '7'; i++)
		v = v * 8 + (f[i] - '0');
	return i == n || !f[i] || f[i] == ' ' ? v : -1;
}

static int read_at(int fd, void *buf, size_t n, off_t at)
{
	size_t got = 0;

	while (got < n) {
		ssize_t r = pread(fd, (char *)buf + got, n - got,
				  at + (off_t)got);
		if (r < 0 && errno == EINTR)
			continue;
		if (r <= 0)
			return -1;
		got += (size_t)r;
	}
	return 0;
}

/* A volume is a regular file, opened without following a link and without
 * waiting on a pipe: a stick decides what lies under the name. */
static int vol_open(const char *path, off_t *size)
{
	struct stat st;
	int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);

	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
		close(fd);
		return -1;
	}
	*size = st.st_size;
	return fd;
}

/* The member at `*at`: 1 with its name, offset and size, and `*at` moved to
 * the next header; 0 at the archive's end or at a header that is not a
 * regular ustar file whole inside the volume. */
static int tar_next(int fd, off_t vsize, off_t *at, char name[101], off_t *off,
		    long long *size)
{
	unsigned char h[KM_BLOCK];
	unsigned long sum = 0;
	long long want;

	if (*at < 0 || *at > vsize - KM_BLOCK ||
	    read_at(fd, h, sizeof(h), *at) != 0)
		return 0;
	if (memcmp(h + 257, "ustar", 5) || h[345])
		return 0;
	want = tar_octal(h + 148, 8);
	for (int i = 0; i < KM_BLOCK; i++)
		sum += i >= 148 && i < 156 ? ' ' : h[i];
	if (want < 0 || (unsigned long)want != sum ||
	    (h[156] != '0' && h[156] != 0))
		return 0;
	*size = tar_octal(h + 124, 12);
	*off = *at + KM_BLOCK;
	if (*size < 0 || *size > (long long)(vsize - *off))
		return 0;
	memcpy(name, h, 100);
	name[100] = 0;
	*at = *off + (off_t)((*size + KM_BLOCK - 1) / KM_BLOCK * KM_BLOCK);
	return 1;
}

static int vol_find(int fd, off_t vsize, const char *name, off_t *off,
		    long long *size)
{
	char got[101];
	off_t at = 0;

	while (tar_next(fd, vsize, &at, got, off, size))
		if (!strcmp(got, name))
			return 1;
	return 0;
}

/* ── a set of volumes ──────────────────────────────────────────────────── */

typedef struct {
	int nn, mm;
} KmVol;

static void vol_name(const char *base, KmVol v, char *out, size_t cap)
{
	snprintf(out, cap, "%s-%02d-of-%02d.tar", base, v.nn, v.mm);
}

/* `<base>-NN-of-MM.tar`, with two digits each and 1 <= NN <= MM. */
static int vol_parse(const char *file, const char *base, KmVol *v)
{
	size_t bl = strlen(base);
	const char *p = file + bl;
	char back[300];

	if (strncmp(file, base, bl) || strlen(p) != 13 || p[0] != '-')
		return 0;
	v->nn = (p[1] - '0') * 10 + (p[2] - '0');
	v->mm = (p[7] - '0') * 10 + (p[8] - '0');
	if (v->nn < 1 || v->mm < v->nn || v->mm > KM_MAX_VOLS)
		return 0;
	vol_name(base, *v, back, sizeof(back));
	return !strcmp(back, file);
}

static int vol_cmp(const void *a, const void *b)
{
	const KmVol *x = a, *y = b;

	return x->mm != y->mm ? x->mm - y->mm : x->nn - y->nn;
}

/* The set's volumes, in order; `dir` is the directory they lie in and
 * `base` the stem's last part. */
static int set_list(const char *stem, char *dir, size_t dcap, const char **base,
		    KmVol *v, int max)
{
	const char *slash = strrchr(stem, '/');
	struct dirent *e;
	int n = 0;
	DIR *d;

	if (!slash || strncmp(slash + 1, KM_PREFIX, sizeof(KM_PREFIX) - 1) ||
	    (size_t)(slash - stem) + 2 > dcap)
		return 0;
	*base = slash + 1;
	memcpy(dir, stem, (size_t)(slash - stem));
	dir[slash - stem] = 0;
	d = opendir(dir[0] ? dir : "/");
	if (!d)
		return 0;
	while (n < max && (e = readdir(d)))
		n += vol_parse(e->d_name, *base, &v[n]);
	closedir(d);
	qsort(v, (size_t)n, sizeof(*v), vol_cmp);
	return n;
}

int km_set_there(const char *stem)
{
	KmVol v[1];
	char dir[1100];
	const char *base;

	return set_list(stem, dir, sizeof(dir), &base, v, 1) > 0;
}

int km_set_whole(const char *stem)
{
	KmVol v[KM_MAX_VOLS * 2];
	char dir[1100];
	const char *base;
	int n = set_list(stem, dir, sizeof(dir), &base, v,
			 (int)(sizeof(v) / sizeof(v[0])));

	for (int i = 0, run = 0; i < n; i++) {
		run = i && v[i].mm == v[i - 1].mm ? run + 1 : 1;
		if (v[i].nn == run && run == v[i].mm)
			return 1;
	}
	return 0;
}

/* The volume holding `name`, open, with the member's place; -1 when none
 * does. */
static int set_find(const char *stem, const char *name, off_t *off,
		    long long *size)
{
	KmVol v[KM_MAX_VOLS * 2];
	char dir[1100], file[300], path[1500];
	const char *base;
	int n = set_list(stem, dir, sizeof(dir), &base, v,
			 (int)(sizeof(v) / sizeof(v[0])));

	for (int i = 0; i < n; i++) {
		off_t vsize;
		int fd;

		vol_name(base, v[i], file, sizeof(file));
		snprintf(path, sizeof(path), "%s/%s", dir, file);
		fd = vol_open(path, &vsize);
		if (fd < 0)
			continue;
		if (vol_find(fd, vsize, name, off, size))
			return fd;
		close(fd);
	}
	return -1;
}

int km_set_read(const char *stem, const char *name, const char *out, int resume)
{
	static char buf[1 << 18];
	long long size, done = 0;
	struct stat st;
	off_t off;
	int rc = KM_READ_OK, ofd;
	int fd = set_find(stem, name, &off, &size);

	if (fd < 0)
		return KM_READ_ABSENT;
	ofd = open(out, O_WRONLY | O_CREAT | O_CLOEXEC | (resume ? 0 : O_TRUNC),
		   0644);
	if (ofd < 0) {
		close(fd);
		return KM_WRITE_FAILED;
	}
	if (resume && fstat(ofd, &st) == 0 && st.st_size <= size)
		done = st.st_size;
	if (lseek(ofd, (off_t)done, SEEK_SET) < 0)
		rc = KM_WRITE_FAILED;
	while (rc == KM_READ_OK && done < size) {
		size_t n = size - done < (long long)sizeof(buf)
				   ? (size_t)(size - done) : sizeof(buf);
		size_t put = 0;

		if (read_at(fd, buf, n, off + (off_t)done) != 0) {
			rc = KM_READ_FAILED;
			break;
		}
		while (put < n) {
			ssize_t w = write(ofd, buf + put, n - put);
			if (w < 0 && errno == EINTR)
				continue;
			if (w <= 0) {
				rc = KM_WRITE_FAILED;
				break;
			}
			put += (size_t)w;
		}
		done += (long long)put;
	}
	if (close(ofd) != 0 && rc == KM_READ_OK)
		rc = KM_WRITE_FAILED;
	close(fd);
	return rc;
}

/*
 * Every volume opens with kdos-apps.list, one `<NN> <file>` line for each
 * package file of the set. It is not signed and is read for one sentence
 * only: the name of the volume to bring. The number is all that is taken
 * from it, and the name is made here.
 */
int km_set_missing(const char *stem, const char *name, char *out, size_t cap)
{
	KmVol v[KM_MAX_VOLS * 2], want = { 0, 0 };
	char dir[1100], line[400];
	const char *base;
	long long size;
	off_t off;
	int n = set_list(stem, dir, sizeof(dir), &base, v,
			 (int)(sizeof(v) / sizeof(v[0])));
	int fd = set_find(stem, KM_LIST, &off, &size);
	FILE *f;

	if (fd < 0)
		return 0;
	if (!n || lseek(fd, off, SEEK_SET) < 0 || !(f = fdopen(fd, "r"))) {
		close(fd);
		return 0;
	}
	while (size > 0 && fgets(line, sizeof(line), f)) {
		size -= (long long)strlen(line);
		line[strcspn(line, "\r\n")] = 0;
		if (line[0] >= '0' && line[0] <= '9' && line[1] >= '0' &&
		    line[1] <= '9' && line[2] == ' ' &&
		    !strcmp(line + 3, name)) {
			want.nn = (line[0] - '0') * 10 + (line[1] - '0');
			want.mm = v[0].mm;
			break;
		}
	}
	fclose(f);
	if (want.nn < 1 || want.nn > want.mm)
		return 0;
	for (int i = 0; i < n; i++)
		if (v[i].nn == want.nn && v[i].mm == want.mm)
			return 0;
	vol_name(base, want, out, cap);
	return 1;
}

/* ── where they are ────────────────────────────────────────────────────── */

/* 1 when the kdos-update.idx in `dir` is a regular file whose `version` line
 * names `version`. The header and that line lead the index. */
static int index_names(const char *dir, const char *version)
{
	char p[1500], line[128];
	struct stat st;
	int hit = 0;
	FILE *f;

	snprintf(p, sizeof(p), "%s/" KM_INDEX, dir);
	if (stat(p, &st) != 0 || !S_ISREG(st.st_mode) || !(f = fopen(p, "r")))
		return 0;
	for (int i = 0; i < 4 && fgets(line, sizeof(line), f); i++) {
		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(line, "version ", 8)) {
			hit = !strcmp(line + 8, version);
			break;
		}
	}
	fclose(f);
	return hit;
}

/* The file systems a stick or a disk carries. A network mount is left out:
 * a server that does not answer would hold every caller here. */
static int fstype_ok(const char *t)
{
	static const char *const ok[] = {
		"vfat", "exfat", "fuseblk", "ntfs", "ntfs3", "iso9660", "udf",
		"ext2", "ext3", "ext4", "btrfs", "xfs", "f2fs", NULL
	};

	for (int i = 0; ok[i]; i++)
		if (!strcmp(t, ok[i]))
			return 1;
	return 0;
}

/* Where sticks and disks are mounted, never the system's own directories. */
static int mountpoint_ok(const char *m)
{
	return !strncmp(m, "/run/media/", 11) || !strncmp(m, "/media/", 7) ||
	       !strncmp(m, "/mnt/", 5);
}

/* The kernel writes a space, tab, newline and backslash of a mount point as
 * `\` and three octal digits. */
static void unescape(char *s)
{
	char *w = s;

	for (; *s; s++) {
		if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' && s[2] >= '0' &&
		    s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
			*w++ = (char)((s[1] - '0') * 64 + (s[2] - '0') * 8 +
				      (s[3] - '0'));
			s += 3;
		} else {
			*w++ = *s;
		}
	}
	*w = 0;
}

int km_find(const char *root, const char *version, int online, char *out,
	    size_t cap)
{
	static const char *const at[] = { "/" KM_FOLDER, "", NULL };
	char p[2600], line[2200];
	int hit = KM_NONE;
	FILE *f;

	if (!root || !strcmp(root, "/"))
		root = "";
	/* The version becomes part of a file name. */
	if (!*version || strchr(version, '/'))
		return KM_NONE;
	snprintf(p, sizeof(p), "%s" KM_BOOT_BINHOST, root);
	if (index_names(p, version)) {
		kb_strlcpy(out, p, cap);
		return KM_BOOT;
	}
	snprintf(p, sizeof(p), *root ? "%s/proc/mounts" : "%s/proc/self/mounts",
		 root);
	f = fopen(p, "r");
	if (!f)
		return KM_NONE;
	while (!hit && fgets(line, sizeof(line), f)) {
		char *save = NULL;
		char *dev = strtok_r(line, " ", &save);
		char *mnt = dev ? strtok_r(NULL, " ", &save) : NULL;
		char *type = mnt ? strtok_r(NULL, " ", &save) : NULL;

		if (!type || !fstype_ok(type))
			continue;
		unescape(mnt);
		/* A newline would end the line ORIGIN keeps the place on. */
		if (!mountpoint_ok(mnt) || strpbrk(mnt, "\r\n") ||
		    strlen(root) + strlen(mnt) > 900)
			continue;
		/* A directory is read through curl as a file:// URL, which
		 * takes no name with one of these in it. */
		snprintf(p, sizeof(p), "%s%s/sources/binhost", root, mnt);
		if (!strpbrk(mnt, " \t%#?[]{}") && index_names(p, version)) {
			kb_strlcpy(out, p, cap);
			hit = KM_STICK;
		}
		for (int i = 0; !hit && at[i]; i++) {
			snprintf(p, sizeof(p), "%s%s%s/" KM_PREFIX "%s", root,
				 mnt, at[i], version);
			if (online ? km_set_whole(p) : km_set_there(p)) {
				kb_strlcpy(out, p, cap);
				hit = KM_STICK;
			}
		}
	}
	fclose(f);
	return hit;
}
