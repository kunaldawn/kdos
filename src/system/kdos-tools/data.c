/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   the data of a two-slot machine that lives outside /etc and /home
 *
 * A slot is a whole root and an image fill erases what its manifest does not
 * name, so a tree like /srv written in one slot is missing from the next
 * version and gone after the one after it. Three things keep it:
 *
 *   the shared store   each `share` path of /usr/share/kdos/shared-data is one
 *                      tree, /home/.kdos/data/<path>, bound over <path> at
 *                      every start (kdt_data_boot, from rcS through
 *                      `kdos-bootctl carry-data`); each `carry` path has the
 *                      files no package owns copied by every arm
 *   the first boot     in a slot on trial whose other slot did not share a
 *                      path, that slot's tree is copied into the store
 *   the refusal        an image is not written over a file of a listed path
 *                      that nothing else holds (kdt_data_check)
 *
 * THE RULES EVERY STEP KEEPS:
 *
 *   A source is only read. The other slot is mounted read-only, and a tree
 *   copied out of this slot stays under the bind.
 *   A tree is copied beside the store (.incoming, .seeding) and renamed into
 *   it once every file is there, so a power cut leaves a staged tree the next
 *   start goes on with, never half a tree in use.
 *   Nothing in the store is overwritten. A tree or file in the way of another
 *   goes to /home/.kdos/data/.kept/<time>/ or stays where it is.
 *   Room is checked before a copy, and DATA_KEEP is left free.
 *   The boot waits a bounded time. A copy out of the other slot goes on in the
 *   background past that, and its tree is used from the next start.
 *
 * WHAT COUNTS AS HELD. A record of a slot's files (type, size, time, path)
 * is written once they are copied: in the store for the other slot
 * (.held/<uuid>), in the root itself for its own (DATA_HELD). A file of a
 * slot that is in its record as it is on the disk, or is in the store with
 * the same content, may be erased; one changed since may not.
 * ---------------------------------
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>

#include "kdos-tools.h"

#define DATA_LIST	"usr/share/kdos/shared-data"
#define DATA_STORE	"home/.kdos/data"
#define DATA_RECORD	"var/lib/kdos/data-shared"
#define DATA_HELD	"var/lib/kdos/data-held"
#define DATA_NOTES	"var/lib/kdos/data-notes"
/* There while a slot's first start is still to be done: it had no /home. */
#define DATA_FIRST	"var/lib/kdos/data-first"
/* Left free on /home by every copy, and on a slot by a `carry`. */
#define DATA_KEEP	(1LL << 30)
#define DATA_KEEP_SLOT	(256LL << 20)
/* Seconds one start waits for copies; $KDOS_DATA_WAIT in a fixture. */
#define DATA_WAIT	90
/* The most of this slot's own data one start copies into the store. It is
 * live, so it cannot be copied in the background. */
#define DATA_SEED_MAX	(4LL << 30)

enum { KIND_SHARE, KIND_CARRY };

/* What this slot's record says of a path. SHARED: the store's tree is used.
 * COPYING: the other slot's tree is on its way into the store. LEFT: the
 * store's tree is used and the other slot holds data that was not copied.
 * SLOT: this slot's own tree is used, because it was too large to copy. */
enum { ST_NONE, ST_SHARED, ST_COPYING, ST_LEFT, ST_SLOT };
static const char *const ST_NAME[] = { "", "shared", "copying", "left", "slot" };

typedef struct {
	int kind, state;
	mode_t mode;
	char path[256];		/* no leading slash */
	long long need;
} Ent;

typedef struct {
	Ent *e;
	int n;
	char from[96], stamp[65];	/* the slot being copied out of */
} List;

static void at(char *out, size_t cap, const char *root, const char *rel)
{
	size_t n = strlen(root);

	while (n && root[n - 1] == '/')
		n--;
	snprintf(out, cap, "%.*s/%s", (int)n, root, rel);
}

/* ── the list ──────────────────────────────────────────────────────────── */

static int rel_ok(const char *p)
{
	if (!*p || strlen(p) >= sizeof(((Ent *)0)->path))
		return 0;
	while (*p) {
		size_t n = strcspn(p, "/");
		if (!n || (n == 1 && *p == '.') || (n == 2 && !strncmp(p, "..", 2)))
			return 0;
		p += n;
		if (*p == '/' && !*++p)
			return 0;
	}
	return 1;
}

static int under(const char *p, const char *dir)
{
	size_t n = strlen(dir);
	return !strncmp(p, dir, n) && (!p[n] || p[n] == '/');
}

/* `root`'s list. A line that is not one, and a path under an earlier one, is
 * left out: a bind inside a bind would be hidden or hide. */
static void list_load(const char *root, List *l)
{
	char p[4200];

	memset(l, 0, sizeof(*l));
	at(p, sizeof(p), root, DATA_LIST);
	char *d = kb_read_all(p, NULL);
	for (char *s = d; s && *s;) {
		char *nl = strchr(s, '\n');
		char kind[16], path[512];
		unsigned mode = 0755;
		if (nl)
			*nl = 0;
		if (s[0] != '#' &&
		    sscanf(s, "%15s /%511s %o", kind, path, &mode) >= 2 &&
		    rel_ok(path) &&
		    (!strcmp(kind, "share") || !strcmp(kind, "carry"))) {
			int clash = 0;
			for (int i = 0; i < l->n; i++)
				clash |= under(path, l->e[i].path) ||
					 under(l->e[i].path, path);
			if (!clash) {
				l->e = kb_realloc(l->e, (size_t)(l->n + 1) *
							sizeof(*l->e));
				Ent *e = &l->e[l->n++];
				memset(e, 0, sizeof(*e));
				e->kind = kind[0] == 's' ? KIND_SHARE : KIND_CARRY;
				e->mode = mode & 07777;
				kb_strlcpy(e->path, path, sizeof(e->path));
			}
		}
		s = nl ? nl + 1 : NULL;
	}
	free(d);
}

/* The state `root`'s record gives each path of `l`; 0 when it has none. */
static int record_load(const char *root, List *l)
{
	char p[4200];

	at(p, sizeof(p), root, DATA_RECORD);
	char *d = kb_read_all(p, NULL);
	if (!d)
		return 0;
	for (char *s = d; s && *s;) {
		char *nl = strchr(s, '\n');
		char word[16], path[512], stamp[70] = "";
		if (nl)
			*nl = 0;
		if (sscanf(s, "from %95s %64s", path, stamp) >= 1) {
			kb_strlcpy(l->from, path, sizeof(l->from));
			kb_strlcpy(l->stamp, stamp, sizeof(l->stamp));
		} else if (sscanf(s, "%15s /%511s", word, path) == 2) {
			for (int i = 0; i < l->n; i++)
				if (!strcmp(l->e[i].path, path))
					for (int k = 1; k <= ST_SLOT; k++)
						if (!strcmp(word, ST_NAME[k]))
							l->e[i].state = k;
		}
		s = nl ? nl + 1 : NULL;
	}
	free(d);
	return 1;
}

static int record_save(const char *root, const List *l)
{
	char p[4200];
	KbBuf b = {0};

	kb_buf_str(&b, "# Where this slot's data trees are (kdos-bootctl "
		       "carry-data).\n");
	if (l->from[0])
		kb_buf_printf(&b, "from %s %s\n", l->from, l->stamp);
	for (int i = 0; i < l->n; i++)
		if (l->e[i].state)
			kb_buf_printf(&b, "%s /%s\n", ST_NAME[l->e[i].state],
				      l->e[i].path);
	at(p, sizeof(p), root, DATA_RECORD);
	kdt_mkparent(p);
	int rc = kb_write_file_atomic(p, b.p);
	kb_buf_free(&b);
	return rc;
}

/* 1 when `rel` is in a tree `root` binds from the store. */
int kdt_data_shared(const char *root, const char *rel)
{
	List l;
	int yes = 0;

	list_load(root, &l);
	record_load(root, &l);
	for (int i = 0; i < l.n; i++)
		if (l.e[i].kind == KIND_SHARE && under(rel, l.e[i].path) &&
		    (l.e[i].state == ST_SHARED || l.e[i].state == ST_LEFT))
			yes = 1;
	free(l.e);
	return yes;
}

/* ── walking ───────────────────────────────────────────────────────────── */

typedef int (*WalkFn)(void *u, const char *rel, const char *full,
		      const struct stat *st);

/* `full` is one buffer for the whole walk and `n` the length of the directory
 * in it: a person's tree may be a thousand directories deep, and a path in
 * every frame would end the stack. */
static int walk_dir(char *full, size_t cap, size_t n, size_t root, dev_t dev,
		    WalkFn fn, void *u)
{
	int rc = 0;
	DIR *d = opendir(full);

	if (!d)
		return -1;
	for (struct dirent *de; (errno = 0, de = readdir(d));) {
		struct stat st;
		size_t len = strlen(de->d_name);
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (n + 1 + len >= cap) {
			rc = -1;
			continue;
		}
		full[n] = '/';
		memcpy(full + n + 1, de->d_name, len + 1);
		if (lstat(full, &st) != 0) {
			rc = -1;
		} else if (st.st_dev == dev) {
			if (fn(u, full + root, full, &st) != 0)
				rc = -1;
			if (S_ISDIR(st.st_mode) &&
			    walk_dir(full, cap, n + 1 + len, root, dev, fn,
				     u) != 0)
				rc = -1;
		}
		full[n] = 0;
	}
	if (errno)
		rc = -1;
	closedir(d);
	return rc;
}

/* Every entry under `root`/`rel` on `dev`, a directory before what it holds.
 * -1 when a directory could not be read: a caller that is about to erase or
 * rename takes that for data it cannot account for. */
static int walk(const char *root, const char *rel, dev_t dev, WalkFn fn, void *u)
{
	char full[4200];

	at(full, sizeof(full), root, rel);
	size_t n = strlen(full);
	return walk_dir(full, sizeof(full), n, n - strlen(rel), dev, fn, u);
}

/* A file or a link. Sockets, pipes and device nodes are made again by what
 * uses them, and overlayfs's whiteouts are copied with their tree. */
static int is_data(const struct stat *st)
{
	return S_ISREG(st->st_mode) || S_ISLNK(st->st_mode);
}

static int count_one(void *u, const char *rel, const char *full,
		     const struct stat *st)
{
	long long *c = u;
	(void)rel;
	(void)full;
	if (!S_ISDIR(st->st_mode)) {
		c[0]++;
		c[1] += (long long)st->st_blocks * 512;
	}
	return 0;
}

/* The entries under `root`/`rel` that are not directories, a tree of
 * overlayfs whiteouts among them, and the bytes they take; 0 for no such
 * directory. */
static long long tree_files(const char *root, const char *rel, long long *bytes)
{
	char full[4200];
	struct stat st;
	long long c[2] = { 0, 0 };

	at(full, sizeof(full), root, rel);
	if (lstat(full, &st) == 0 && S_ISDIR(st.st_mode) &&
	    walk(root, rel, st.st_dev, count_one, c) != 0 && !c[0])
		c[0] = 1;	/* unreadable is not empty */
	if (bytes)
		*bytes = c[1];
	return c[0];
}

/* ── what is held ──────────────────────────────────────────────────────── */

typedef struct {
	char **v;
	int n, cap;
} Set;

static int str_cmp(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

static void set_add(Set *s, const char *v)
{
	if (s->n == s->cap) {
		s->cap = s->cap ? s->cap * 2 : 256;
		s->v = kb_realloc(s->v, (size_t)s->cap * sizeof(char *));
	}
	s->v[s->n++] = kb_strdup(v);
}

static void set_sort(Set *s)
{
	if (s->n)
		qsort(s->v, (size_t)s->n, sizeof(char *), str_cmp);
}

static int set_has(const Set *s, const char *v)
{
	return s->n && bsearch(&v, s->v, (size_t)s->n, sizeof(char *), str_cmp);
}

static void set_free(Set *s)
{
	for (int i = 0; i < s->n; i++)
		free(s->v[i]);
	free(s->v);
	memset(s, 0, sizeof(*s));
}

static void set_read(Set *s, const char *path)
{
	char *d = kb_read_all(path, NULL);
	for (char *l = d; l && *l;) {
		char *nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		set_add(s, l);
		l = nl ? nl + 1 : NULL;
	}
	free(d);
}

/* A file as its record names it. The path is last and one field whatever it
 * holds, so the lines under a path are found by it. */
static void held_line(KbBuf *b, const char *rel, const struct stat *st)
{
	kb_buf_printf(b, "%c %lld %lld.%09ld ", S_ISLNK(st->st_mode) ? 'l' : 'f',
		      (long long)st->st_size, (long long)st->st_mtim.tv_sec,
		      (long)st->st_mtim.tv_nsec);
	for (const unsigned char *p = (const unsigned char *)rel; *p; p++)
		if (*p > 0x20 && *p < 0x7f && *p != '%')
			kb_buf_add(b, (const char *)p, 1);
		else
			kb_buf_printf(b, "%%%02X", *p);
}

/* The record a store keeps of the slot whose filesystem is `uuid`. */
static int held_of(const char *root, const char *uuid, char *out, size_t cap)
{
	char rel[200];

	if (!uuid || !*uuid || strlen(uuid) > 90 ||
	    strspn(uuid, "0123456789abcdefABCDEF-ghijklmnopqrstuvwxyz"
			 "GHIJKLMNOPQRSTUVWXYZ") != strlen(uuid))
		return -1;
	snprintf(rel, sizeof(rel), DATA_STORE "/.held/%s", uuid);
	at(out, cap, root, rel);
	return 0;
}

/* `path`, whole and on the disk before it has the name, and readable by root
 * alone: it names files of directories nobody else may list. */
static int write_private(const char *path, const KbBuf *b)
{
	char tmp[4300], dir[4200];
	int rc = 0;

	kdt_mkparent(path);
	snprintf(tmp, sizeof(tmp), "%s.new", path);
	int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC,
		      0600);
	if (fd < 0)
		return -1;
	for (size_t off = 0; off < b->n && !rc;) {
		ssize_t w = write(fd, b->p + off, b->n - off);
		if (w < 0 && errno == EINTR)
			continue;
		if (w <= 0)
			rc = -1;
		else
			off += (size_t)w;
	}
	if (fsync(fd) != 0)
		rc = -1;
	if (close(fd) != 0 || rc || rename(tmp, path) != 0) {
		unlink(tmp);
		return -1;
	}
	kb_strlcpy(dir, path, sizeof(dir));
	*strrchr(dir, '/') = 0;
	fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd >= 0) {
		fsync(fd);
		close(fd);
	}
	return 0;
}

static int held_one(void *u, const char *rel, const char *full,
		    const struct stat *st)
{
	(void)full;
	if (is_data(st)) {
		held_line(u, rel, st);
		kb_buf_str(u, "\n");
	}
	return 0;
}

/* `lines` added to the record at `path`, in place of what it says of files
 * under `rel` when `whole`, and beside it otherwise. */
static int held_put(const char *path, const char *rel, const KbBuf *lines,
		    int whole)
{
	KbBuf b = {0};
	char *old = kb_read_all(path, NULL);

	for (char *l = old; l && *l;) {
		char *nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		char *p = strrchr(l, ' ');
		if (p && !(whole && under(p + 1, rel)))
			kb_buf_printf(&b, "%s\n", l);
		l = nl ? nl + 1 : NULL;
	}
	free(old);
	if (lines->n)
		kb_buf_add(&b, lines->p, lines->n);
	if (!b.n)
		kb_buf_str(&b, "");
	int rc = write_private(path, &b);
	kb_buf_free(&b);
	return rc;
}

/* Every file under `root`/`rel` into the record at `path`. */
static int held_tree(const char *path, const char *root, const char *rel)
{
	char full[4200];
	struct stat st;
	KbBuf b = {0};
	int rc = -1;

	at(full, sizeof(full), root, rel);
	if (lstat(full, &st) == 0 && walk(root, rel, st.st_dev, held_one, &b) == 0)
		rc = held_put(path, rel, &b, 1);
	kb_buf_free(&b);
	return rc;
}

/* The same file at `twin`: a link with its text, or a file with its size and
 * time, or with its size and content. */
static int same_as(const char *full, const struct stat *st, const char *twin)
{
	struct stat t;

	if (lstat(twin, &t) != 0 ||
	    (t.st_mode & S_IFMT) != (st->st_mode & S_IFMT) ||
	    t.st_size != st->st_size)
		return 0;
	if (S_ISLNK(st->st_mode)) {
		char a[4096], b[4096];
		ssize_t n = readlink(full, a, sizeof(a));
		return n >= 0 && readlink(twin, b, sizeof(b)) == n &&
		       !memcmp(a, b, (size_t)n);
	}
	if (t.st_mtim.tv_sec == st->st_mtim.tv_sec &&
	    t.st_mtim.tv_nsec == st->st_mtim.tv_nsec)
		return 1;
	char a[65], b[65];
	return kb_sha256_file(full, a) == 0 && kb_sha256_file(twin, b) == 0 &&
	       !strcmp(a, b);
}

typedef struct {
	const Set *held;	/* or NULL */
	const char *twin;	/* a root that may hold the same paths */
	const KdtImage *m;	/* an image that names them, or NULL */
	const Set *owned;	/* paths a package owns, or NULL */
	KbBuf *list;		/* NUL-ended paths of the rest, or NULL */
	long long n, bytes;
	int unread;		/* part of the tree could not be read */
} Alone;

static int alone_one(void *u, const char *rel, const char *full,
		     const struct stat *st)
{
	Alone *a = u;
	char t[4300];

	if (!is_data(st) || (a->m && kdt_image_names(a->m, rel)) ||
	    (a->owned && set_has(a->owned, rel)))
		return 0;
	if (a->held && a->held->n) {
		KbBuf b = {0};
		held_line(&b, rel, st);
		int is = set_has(a->held, b.p);
		kb_buf_free(&b);
		if (is)
			return 0;
	}
	at(t, sizeof(t), a->twin, rel);
	if (same_as(full, st, t))
		return 0;
	a->n++;
	a->bytes += (long long)st->st_blocks * 512;
	if (a->list)
		kb_buf_add(a->list, rel, strlen(rel) + 1);
	return 0;
}

/* The files under `root`/`rel` nothing else holds, into `a`. A tree that
 * cannot be read through counts as one more. */
static long long alone(const char *root, const char *rel, Alone *a)
{
	char full[4200];
	struct stat st;

	a->n = a->bytes = a->unread = 0;
	at(full, sizeof(full), root, rel);
	if (lstat(full, &st) != 0 || !S_ISDIR(st.st_mode))
		return 0;
	if (walk(root, rel, st.st_dev, alone_one, a) != 0) {
		a->unread = 1;
		a->n++;
	}
	return a->n;
}

/* The paths under `rel` a package of the database `db` installed. */
static void owned_load(Set *s, const char *db, const char *rel)
{
	int n = 0;
	char **names = kb_listdir(db, &n);

	for (int i = 0; names && i < n; i++) {
		if (names[i][0] == '.')
			continue;
		char *p = kb_path_join(db, names[i]);
		char *d = kb_is_dir(p) ? NULL : kb_read_all(p, NULL);
		free(p);
		for (char *l = d; l && *l;) {
			char *nl = strchr(l, '\n');
			if (nl)
				*nl = 0;
			if (!strncmp(l, "./", 2) && under(l + 2, rel) &&
			    l[strlen(l) - 1] != '/')
				set_add(s, l + 2);
			l = nl ? nl + 1 : NULL;
		}
		free(d);
	}
	kb_strv_free(names);
	set_sort(s);
}

/* ── copying ───────────────────────────────────────────────────────────── */

static long long now_ms(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* rsync's exit status, -2 when `until` (now_ms, 0 for no limit) came first
 * and it was stopped. */
static int run_until(const KbArgv *a, long long until)
{
	fflush(NULL);
	pid_t pid = fork();
	if (pid < 0)
		return -1;
	if (pid == 0) {
		kb_child_reset_signals();
		int fd = open("/dev/null", O_RDONLY);
		if (fd > 0)
			dup2(fd, 0);
		execvp(a->v[0], (char *const *)a->v);
		_exit(127);
	}
	for (int st, late = 0;;) {
		pid_t r = waitpid(pid, &st, until && !late ? WNOHANG : 0);
		if (r == pid)
			return late ? -2 : WIFEXITED(st) ? WEXITSTATUS(st) : -1;
		if (r < 0 && errno != EINTR)
			return -1;
		if (r == 0 && now_ms() >= until) {
			late = 1;
			kill(pid, SIGTERM);
		} else if (r == 0) {
			usleep(50000);
		}
	}
}

/* rsync's common part: every attribute, hard links and holes kept, owners by
 * number, never onto another filesystem. Its unfinished files go to `tmp`, on
 * the target's filesystem, so a killed run leaves none in the tree. */
static void rsync_argv(KbArgv *a, const char *tmp)
{
	static const char *const v[] = { "rsync", "-aHAXS", "-x",
					 "--numeric-ids", "-q", NULL };
	for (int i = 0; v[i]; i++)
		kb_argv_add(a, v[i]);
	if (tmp)
		kb_argv_addf(a, "--temp-dir=%s", tmp);
}

/* `src`'s contents into the directory `dst`; `exact` removes what `src` has
 * not. */
static int copy_all(const char *src, const char *dst, const char *tmp,
		    int exact, long long until)
{
	KbArgv a = {0};

	if (kb_mkdir_p(dst) != 0 || kb_mkdir_p(tmp) != 0)
		return -1;
	rsync_argv(&a, tmp);
	if (exact)
		kb_argv_add(&a, "--delete");
	kb_argv_add(&a, "--");
	kb_argv_addf(&a, "%s/", src);
	kb_argv_addf(&a, "%s/", dst);
	kb_argv_end(&a);
	return run_until(&a, until);
}

/* The files `list` names (NUL-ended, relative to `src`) into `dst` at the same
 * paths. `how` 0 leaves a file `dst` has; 1 replaces it and keeps the old one
 * beside it as <file>.kdos-kept. The list goes through `listfile`. */
static int copy_list(const char *src, const char *dst, const KbBuf *list,
		     const char *listfile, int how, long long until)
{
	KbArgv a = {0};

	if (write_private(listfile, list) != 0 || kb_mkdir_p(dst) != 0)
		return -1;
	rsync_argv(&a, NULL);
	if (how) {
		kb_argv_add(&a, "--backup");
		kb_argv_add(&a, "--suffix=.kdos-kept");
	} else {
		kb_argv_add(&a, "--ignore-existing");
	}
	kb_argv_add(&a, "--from0");
	kb_argv_addf(&a, "--files-from=%s", listfile);
	kb_argv_add(&a, "--");
	kb_argv_addf(&a, "%s/", src);
	kb_argv_addf(&a, "%s/", dst);
	kb_argv_end(&a);
	int rc = run_until(&a, until);
	unlink(listfile);
	return rc;
}

/* 1 when every file of `list` under `src` is at the same path of `dst`. */
static int all_in(const char *src, const char *dst, const KbBuf *list)
{
	char f[4300], t[4300];
	struct stat st;

	for (size_t i = 0; i < list->n; i += strlen(list->p + i) + 1) {
		at(f, sizeof(f), src, list->p + i);
		at(t, sizeof(t), dst, list->p + i);
		if (lstat(f, &st) != 0 || !same_as(f, &st, t))
			return 0;
	}
	return 1;
}

static long long room(const char *dir, long long keep)
{
	struct statvfs sv;
	const char *e = getenv("KDOS_DATA_FREE");

	if (e && *e)
		return atoll(e) - keep;
	if (statvfs(dir, &sv) != 0)
		return 0;
	return (long long)((unsigned long long)sv.f_bavail * sv.f_frsize) - keep;
}

static void settle(const char *dir)
{
	int fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd >= 0) {
		syncfs(fd);
		close(fd);
	}
}

/* ── the carry: what no package owns in a tree packages write to ───────── */

static int carry_path(const char *from, const char *db, const char *into,
		      const char *rel, long long until, char *why, size_t wcap)
{
	Set mine = {0}, theirs = {0};
	KbBuf list = {0}, both = {0}, held = {0};
	char p[4300], f[4300], t[4300];
	int rc = 0;

	owned_load(&mine, db, rel);
	at(p, sizeof(p), into, "var/lib/kpkg/db");
	owned_load(&theirs, p, rel);
	Alone a = { .twin = into, .owned = &mine, .list = &list };
	/* With no package database nothing says which files are a person's. */
	if (!mine.n || !alone(from, rel, &a))
		goto out;
	if (a.unread) {
		snprintf(why, wcap, "/%s in %s cannot be read through", rel, from);
		rc = -1;
		goto out;
	}
	at(p, sizeof(p), into, "");
	if (a.bytes > room(p, DATA_KEEP_SLOT)) {
		snprintf(why, wcap, "/%s holds %s of files no package owns, and "
			 "%s has no room for them", rel,
			 kb_human_size((unsigned long long)a.bytes), into);
		rc = -1;
		goto out;
	}
	/* A name the new release ships is the release's; the person's file
	 * goes beside it. */
	KbBuf plain = {0};
	for (size_t i = 0; i < list.n; i += strlen(list.p + i) + 1)
		kb_buf_add(set_has(&theirs, list.p + i) ? &both : &plain,
			   list.p + i, strlen(list.p + i) + 1);
	at(p, sizeof(p), into, "var/lib/kdos/data-list");
	if (plain.n && (copy_list(from, into, &plain, p, 1, until) != 0 ||
			!all_in(from, into, &plain)))
		rc = -1;
	kb_buf_free(&plain);
	for (size_t i = 0; !rc && i < both.n; i += strlen(both.p + i) + 1) {
		KbArgv c = {0};
		rsync_argv(&c, NULL);
		/* The person may have a file of that name too. */
		kb_argv_add(&c, "--backup");
		kb_argv_add(&c, "--");
		at(f, sizeof(f), from, both.p + i);
		at(t, sizeof(t), into, both.p + i);
		kb_argv_add(&c, f);
		kb_argv_addf(&c, "%s.kdos-kept", t);
		kb_argv_end(&c);
		if (run_until(&c, until) != 0)
			rc = -1;
	}
	if (rc)
		snprintf(why, wcap, "the files no package owns in /%s could not "
			 "be copied into %s", rel, into);
	/* The copies are held by what they were copied from. */
	for (size_t i = 0; !rc && i < list.n; i += strlen(list.p + i) + 1) {
		struct stat st;
		at(t, sizeof(t), into, list.p + i);
		if (lstat(t, &st) == 0)
			held_one(&held, list.p + i, t, &st);
	}
	if (!rc && held.n) {
		at(p, sizeof(p), into, DATA_HELD);
		held_put(p, rel, &held, 0);
	}
out:
	set_free(&mine);
	set_free(&theirs);
	kb_buf_free(&list);
	kb_buf_free(&both);
	kb_buf_free(&held);
	return rc;
}

/* The files of `root`'s carry paths into the record at `path`, once they are
 * in another root. */
static void carry_held(const char *root, const List *l, const char *path)
{
	char full[4200];
	struct stat st;

	for (int i = 0; i < l->n; i++) {
		at(full, sizeof(full), root, l->e[i].path);
		if (l->e[i].kind == KIND_CARRY && lstat(full, &st) == 0 &&
		    S_ISDIR(st.st_mode))
			held_tree(path, root, l->e[i].path);
	}
}

/*
 * The arm's half: each `carry` path of `run`'s list into `slot`. `db` is the
 * running root's package database. 0, or -1 with why, and the slot is then
 * not armed: the files are still in `run`, and only there.
 */
int kdt_data_carry(const char *run, const char *slot, const char *db, char *why,
		   size_t wcap)
{
	List l;
	int rc = 0;
	char p[4200];

	list_load(run, &l);
	for (int i = 0; i < l.n && !rc; i++)
		if (l.e[i].kind == KIND_CARRY)
			rc = carry_path(run, db, slot, l.e[i].path, 0, why, wcap);
	if (!rc && l.n) {
		at(p, sizeof(p), run, DATA_HELD);
		carry_held(run, &l, p);
	}
	free(l.e);
	return rc;
}

/* ── the refusal ───────────────────────────────────────────────────────── */

/*
 * 1 when `target`, a slot an image is about to be written into, holds files
 * under a listed path that the image does not name and nothing else holds,
 * with the trees and their sizes in `why`; 0 when there are none. `run` is
 * the running root, whose list and store are read, and `uuid` the target's
 * filesystem, or NULL.
 */
int kdt_data_check(const char *run, const char *target, const char *uuid,
		   const KdtImage *m, char *why, size_t wcap)
{
	List l;
	Set held = {0};
	char p[4200], store[4200];
	size_t used = 0;
	int bad = 0;

	why[0] = 0;
	list_load(run, &l);
	if (!l.n) {
		free(l.e);
		return 0;
	}
	at(p, sizeof(p), target, DATA_HELD);
	set_read(&held, p);
	if (held_of(run, uuid, p, sizeof(p)) == 0)
		set_read(&held, p);
	set_sort(&held);
	at(store, sizeof(store), run, DATA_STORE);
	for (int i = 0; i < l.n; i++) {
		Set owned = {0};
		Alone a = { .held = &held, .m = m, .twin = store };
		if (l.e[i].kind == KIND_CARRY) {
			at(p, sizeof(p), target, "var/lib/kpkg/db");
			owned_load(&owned, p, l.e[i].path);
			a.owned = &owned;
			a.twin = run;
			/* Nothing says which files are a person's. */
			if (!owned.n)
				continue;
		}
		if (alone(target, l.e[i].path, &a)) {
			if (used < wcap)
				used += (size_t)snprintf(why + used, wcap - used,
					"%s/%s (%lld file%s, %s)",
					bad ? ", " : "", l.e[i].path, a.n,
					a.n == 1 ? "" : "s",
					kb_human_size((unsigned long long)a.bytes));
			bad++;
		}
		set_free(&owned);
	}
	set_free(&held);
	free(l.e);
	return bad > 0;
}

/* 1 while a copy out of the other slot is running: that slot is mounted
 * read-only and must not be written. 2 when a tree copied out of it waits for
 * the next start to be put in use: the version an update would write knows
 * nothing of it, and the slot it came from may hold it no longer. */
int kdt_data_busy(const char *run)
{
	char p[4200];

	at(p, sizeof(p), run, DATA_STORE "/.lock");
	int fd = open(p, O_RDWR | O_CLOEXEC);
	if (fd >= 0) {
		int busy = flock(fd, LOCK_EX | LOCK_NB) != 0;
		close(fd);
		if (busy)
			return 1;
	}
	List l;
	int waits = 0;
	list_load(run, &l);
	record_load(run, &l);
	for (int i = 0; i < l.n; i++)
		waits |= l.e[i].state == ST_COPYING;
	free(l.e);
	return waits ? 2 : 0;
}

/* What the last start could not do with this machine's data, for a person;
 * NULL for nothing. */
char *kdt_data_notes(const char *root)
{
	char p[4200];

	at(p, sizeof(p), root, DATA_NOTES);
	char *d = kb_read_all(p, NULL);
	if (d && !*d) {
		free(d);
		d = NULL;
	}
	return d;
}

/* ── the start ─────────────────────────────────────────────────────────── */

typedef struct {
	const char *root, *me, *other;	/* this root; the slots' letters */
	const char *other_uuid;
	char store[1024], kept[1100];
	char mnt[4200];			/* the other slot, "" when not mounted */
	List l;
	KbBuf notes;
	long long until;
} Boot;

static void note(Boot *b, const char *fmt, ...)
	__attribute__((format(printf, 2, 3)));
static void note(Boot *b, const char *fmt, ...)
{
	char m[1024];
	va_list va;

	va_start(va, fmt);
	vsnprintf(m, sizeof(m), fmt, va);
	va_end(va);
	printf("%s\n", m);
	kb_buf_printf(&b->notes, "%s\n", m);
}

static void in_store(const Boot *b, char *out, size_t cap, const char *part,
		     const char *path)
{
	snprintf(out, cap, "%s/%s%s%s", b->store, part, *part ? "/" : "", path);
}

/* A mount table's or fstab's mount point at `path`, and one under it. */
static void mounted(const char *table, const char *path, int *on, int *below)
{
	char *d = kb_read_all(table, NULL);

	*on = *below = 0;
	for (char *l = d; l && *l;) {
		char *nl = strchr(l, '\n');
		char dev[1024], mp[1024];
		if (nl)
			*nl = 0;
		if (sscanf(l, "%1023s /%1023s", dev, mp) == 2 && dev[0] != '#' &&
		    under(mp, path)) {
			if (mp[strlen(path)])
				*below = 1;
			else
				*on = 1;
		}
		l = nl ? nl + 1 : NULL;
	}
	free(d);
}

static const char *mount_table(void)
{
	const char *e = getenv("KDOS_MOUNTS");
	return e && *e ? e : "/proc/mounts";
}

/* The directory things in the way go to, one per run. */
static const char *kept_dir(Boot *b)
{
	if (!b->kept[0]) {
		char day[32];
		time_t t = time(NULL);
		struct tm tm;
		strftime(day, sizeof(day), "%Y%m%d-%H%M%S", localtime_r(&t, &tm));
		for (int i = 0; i < 100; i++) {
			snprintf(b->kept, sizeof(b->kept), "%s/.kept/%s%s%.0d",
				 b->store, day, i ? "." : "", i);
			if (!kb_path_exists(b->kept))
				break;
		}
	}
	return b->kept;
}

/* `p` as the running system names it, without a fixture's root. */
static const char *shown(const Boot *b, const char *p)
{
	size_t n = strlen(b->root);
	return n > 1 && !strncmp(p, b->root, n) ? p + n : p;
}

/* Every directory of `from`/`rel` `to`/`rel` lacks, with its mode and owner:
 * the ones a package ships in a tree that is otherwise data, which its
 * programs and `kpkg check` expect, and a person's empty ones. */
typedef struct {
	const char *to;
} Dirs;

/* 1 when every directory above `rel` in `root` is one. People write in these
 * trees, and a link of theirs on the way would have root make a directory of
 * theirs wherever it leads. */
static int real_parents(const char *root, const char *rel)
{
	char p[4300];
	struct stat st;

	at(p, sizeof(p), root, rel);
	for (char *c = p + strlen(p) - strlen(rel); (c = strchr(c, '/')); c++) {
		*c = 0;
		int dir = lstat(p, &st) == 0 && S_ISDIR(st.st_mode);
		*c = '/';
		if (!dir)
			return 0;
	}
	return 1;
}

static int dir_one(void *u, const char *rel, const char *full,
		   const struct stat *st)
{
	char p[4300];
	struct stat t;

	(void)full;
	if (!S_ISDIR(st->st_mode) || !real_parents(((Dirs *)u)->to, rel))
		return 0;
	at(p, sizeof(p), ((Dirs *)u)->to, rel);
	if (lstat(p, &t) != 0 && mkdir(p, 0700) == 0) {
		if (geteuid() == 0 && lchown(p, st->st_uid, st->st_gid) != 0)
			return -1;
		chmod(p, st->st_mode & 07777);
	}
	return 0;
}

static void merge_dirs(const char *from, const char *to, const char *rel)
{
	char full[4200];
	struct stat st;
	Dirs d = { to };

	at(full, sizeof(full), from, rel);
	if (lstat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
		dir_one(&d, rel, full, &st);
		walk(from, rel, st.st_dev, dir_one, &d);
	}
}

/* This slot's own files under the path that `twin` lacks, copied aside before
 * the bind hides them. What cannot be copied stays under the bind, where the
 * next image fill refuses to erase it. */
static void own_aside(Boot *b, const Ent *e, const char *twin)
{
	Set held = {0};
	KbBuf list = {0};
	char p[4200], lf[4300];

	at(p, sizeof(p), b->root, DATA_HELD);
	set_read(&held, p);
	set_sort(&held);
	Alone a = { .held = &held, .twin = twin, .list = &list };
	if (alone(b->root, e->path, &a) && list.n) {
		snprintf(lf, sizeof(lf), "%s/.list", b->store);
		if (a.bytes < room(b->store, DATA_KEEP) &&
		    copy_list(b->root, kept_dir(b), &list, lf, 0, b->until) == 0 &&
		    !a.unread && all_in(b->root, b->kept, &list)) {
			held_tree(p, b->root, e->path);
			note(b, "/%s: %lld file%s this version had written there "
			     "%s in %s/%s", e->path, a.n, a.n == 1 ? "" : "s",
			     a.n == 1 ? "is" : "are", shown(b, b->kept), e->path);
		} else {
			note(b, "/%s: %lld file%s this version had written there "
			     "%s hidden under the shared one, in this slot", e->path,
			     a.n, a.n == 1 ? "" : "s", a.n == 1 ? "is" : "are");
		}
	}
	set_free(&held);
	kb_buf_free(&list);
}

/* The store's tree over the path. */
static int bind_path(Boot *b, const Ent *e)
{
	char from[4300], to[4300];
	int on, below;

	mounted(mount_table(), e->path, &on, &below);
	if (on)
		return 0;
	in_store(b, from, sizeof(from), "", e->path);
	at(to, sizeof(to), b->root, e->path);
	if (!kb_is_dir(to) && kb_mkdir_p(to) != 0)
		return -1;
	KbArgv m = {0};
	kb_argv_add(&m, "mount");
	kb_argv_add(&m, "--bind");
	kb_argv_add(&m, from);
	kb_argv_add(&m, to);
	kb_argv_end(&m);
	return kb_run(&m) == 0 ? 0 : -1;
}

/* `from` in the store as `to`, which does not exist. */
static int into_place(const Boot *b, const char *from, const char *to)
{
	kdt_mkparent(to);
	settle(b->store);
	if (rename(from, to) != 0)
		return -1;
	settle(b->store);
	return 0;
}

/* This slot's tree, or an empty one, as the store's. 0 in place, 1 left in
 * the slot, -1 failed. */
static int seed(Boot *b, const Ent *e)
{
	char own[4300], stage[4300], final[4300], tmp[4300], root[4300], p[4300];
	struct stat st;
	long long bytes = 0;
	int have;

	at(own, sizeof(own), b->root, e->path);
	in_store(b, stage, sizeof(stage), ".seeding", e->path);
	in_store(b, final, sizeof(final), "", e->path);
	in_store(b, tmp, sizeof(tmp), ".tmp", "");
	in_store(b, root, sizeof(root), ".seeding", "");
	have = lstat(own, &st) == 0 && S_ISDIR(st.st_mode);
	if (!have) {
		if (kb_mkdir_p(stage) != 0 || chmod(stage, e->mode) != 0)
			return -1;
		return into_place(b, stage, final);
	}
	long long files = tree_files(b->root, e->path, &bytes);
	if (files && bytes > DATA_SEED_MAX) {
		note(b, "/%s holds %s, too much to move while the system starts: "
		     "it stays in slot %s, and the next version copies it out",
		     e->path, kb_human_size((unsigned long long)bytes), b->me);
		return 1;
	}
	if (files && bytes > room(b->store, DATA_KEEP)) {
		note(b, "/%s holds %s and /home has no room for it: it stays in "
		     "slot %s", e->path, kb_human_size((unsigned long long)bytes),
		     b->me);
		return 1;
	}
	int rc = 0;
	if (files) {
		rc = copy_all(own, stage, tmp, 1, b->until);
		Alone a = { .twin = root };
		if (!rc && alone(b->root, e->path, &a))
			rc = -1;
	} else {
		if (kb_mkdir_p(stage) != 0)
			return -1;
		merge_dirs(b->root, root, e->path);
		if ((geteuid() == 0 && lchown(stage, st.st_uid, st.st_gid) != 0) ||
		    chmod(stage, st.st_mode & 07777) != 0)
			return -1;
	}
	if (rc) {
		note(b, "/%s could not be copied to the shared store in this "
		     "start: it stays in slot %s, and the next start goes on",
		     e->path, b->me);
		return 1;
	}
	if (into_place(b, stage, final) != 0)
		return -1;
	if (files) {
		at(p, sizeof(p), b->root, DATA_HELD);
		held_tree(p, b->root, e->path);
	}
	return 0;
}

/* A staged copy's marker: `ok` once every file of the tree is in it, `bad`
 * when the copy failed. It names the slot and what that slot held. */
static void marker(const Boot *b, const Ent *e, char *out, size_t cap)
{
	char n[256];

	kb_strlcpy(n, e->path, sizeof(n));
	for (char *c = n; *c; c++)
		if (*c == '/')
			*c = '+';
	in_store(b, out, cap, ".incoming/.state", n);
}

static int marked(const Boot *b, const Ent *e)
{
	char p[4300], want[200], got[256] = "";

	marker(b, e, p, sizeof(p));
	if (kb_read_line_file(p, got, sizeof(got)) < 0 || !got[0])
		return 0;
	snprintf(want, sizeof(want), "ok %s %s", b->l.from, b->l.stamp);
	if (!strcmp(got, want))
		return 1;
	snprintf(want, sizeof(want), "bad %s %s", b->l.from, b->l.stamp);
	return strcmp(got, want) ? 0 : -1;
}

/* The staged copy of a path is not to be used as it is. What the store's record
 * of the other slot says of the path goes first: without the copy nothing
 * else may hold those files. */
static int unmark(const Boot *b, const Ent *e)
{
	char p[4300];
	KbBuf none = {0};

	if (held_of(b->root, b->other_uuid, p, sizeof(p)) != 0 ||
	    (kb_path_exists(p) && held_put(p, e->path, &none, 1) != 0))
		return -1;
	marker(b, e, p, sizeof(p));
	return unlink(p) == 0 || errno == ENOENT ? 0 : -1;
}

/* A marked copy whose slot has been started again and written since: 1 when
 * the slot holds a file under the path that the copy has not. */
static int outdated(const Boot *b, const Ent *e)
{
	char p[4300];
	Set held = {0};

	if (held_of(b->root, b->other_uuid, p, sizeof(p)) == 0)
		set_read(&held, p);
	set_sort(&held);
	in_store(b, p, sizeof(p), ".incoming", "");
	Alone a = { .held = &held, .twin = p };
	int yes = alone(b->mnt, e->path, &a) > 0;
	set_free(&held);
	return yes;
}

static int need_cmp(const void *x, const void *y)
{
	const Ent *a = *(Ent *const *)x, *b = *(Ent *const *)y;
	return a->need < b->need ? -1 : a->need > b->need;
}

static void unmount_other(Boot *b)
{
	KbArgv u = {0};

	if (!b->mnt[0])
		return;
	kb_argv_add(&u, "umount");
	kb_argv_add(&u, b->mnt);
	kb_argv_end(&u);
	if (kb_run(&u) == 0)
		rmdir(b->mnt);
	b->mnt[0] = 0;
}

static int mount_other(Boot *b)
{
	KbArgv m = {0};

	at(b->mnt, sizeof(b->mnt), b->root, "run/kdos/data-slot");
	if (kb_mkdir_p(b->mnt) != 0) {
		b->mnt[0] = 0;
		return -1;
	}
	kb_argv_add(&m, "mount");
	kb_argv_add(&m, "-o");
	kb_argv_add(&m, "ro,nosuid,nodev,noexec");
	kb_argv_addf(&m, "UUID=%s", b->other_uuid);
	kb_argv_add(&m, b->mnt);
	kb_argv_end(&m);
	if (kb_run(&m) != 0) {
		rmdir(b->mnt);
		b->mnt[0] = 0;
		return -1;
	}
	return 0;
}

/* What the other slot holds, by its release record: a slot filled again since
 * is another source, and a copy of it is not gone on with. */
static void slot_stamp(const char *mnt, char out[65])
{
	char p[4300];

	at(p, sizeof(p), mnt, "etc/kdos-release");
	if (kb_sha256_file(p, out) != 0)
		kb_strlcpy(out, "none", 65);
}

/* The copies out of the other slot, smallest first, in a process of its own:
 * it goes on when the boot does, and unmounts the slot. */
static void copy_worker(Boot *b, Ent **v, int n)
{
	char src[4300], dst[4300], tmp[4300], root[4300], held[4300], mk[4300];

	in_store(b, tmp, sizeof(tmp), ".tmp", "");
	in_store(b, root, sizeof(root), ".incoming", "");
	for (int i = 0; i < n; i++) {
		at(src, sizeof(src), b->mnt, v[i]->path);
		in_store(b, dst, sizeof(dst), ".incoming", v[i]->path);
		marker(b, v[i], mk, sizeof(mk));
		/* Exact: what an earlier start staged and the slot has
		 * deleted since does not come back. */
		int ok = copy_all(src, dst, tmp, 1, 0) == 0;
		Alone a = { .twin = root };
		ok = ok && !alone(b->mnt, v[i]->path, &a);
		settle(b->store);
		/* The record goes first: a marked copy is used and the slot it
		 * came from may be erased. */
		if (ok && held_of(b->root, b->other_uuid, held, sizeof(held)) == 0)
			held_tree(held, b->mnt, v[i]->path);
		char line[256];
		snprintf(line, sizeof(line), "%s %s %s\n", ok ? "ok" : "bad",
			 b->l.from, b->l.stamp);
		KbBuf m = { .p = line, .n = strlen(line) };
		write_private(mk, &m);
	}
	unmount_other(b);
}

/* The other slot's tree, whole in .incoming, as the store's. */
static int adopt(Boot *b, Ent *e)
{
	char stage[4300], final[4300], root[4300], mk[4300], aside[4400];

	in_store(b, stage, sizeof(stage), ".incoming", e->path);
	in_store(b, final, sizeof(final), "", e->path);
	in_store(b, root, sizeof(root), ".incoming", "");
	marker(b, e, mk, sizeof(mk));
	if (kb_is_dir(stage)) {
		own_aside(b, e, root);
		merge_dirs(b->root, root, e->path);
		if (kb_path_exists(final)) {
			if (tree_files(b->store, e->path, NULL)) {
				snprintf(aside, sizeof(aside), "%s/shared/%s",
					 kept_dir(b), e->path);
				if (into_place(b, final, aside) != 0)
					return -1;
				note(b, "/%s: an earlier shared copy is in %s",
				     e->path, shown(b, aside));
			} else if (kb_rmtree(final) != 0) {
				return -1;
			}
		}
		if (into_place(b, stage, final) != 0)
			return -1;
	} else if (!kb_is_dir(final)) {
		return -1;
	}
	e->state = ST_SHARED;
	if (record_save(b->root, &b->l) != 0)
		return -1;
	unlink(mk);
	return 0;
}

static void splash(const Boot *b, const char *verb, const char *arg)
{
	KbArgv a = {0};

	if (strcmp(b->root, "/") || !kb_have_prog("kdos-splash"))
		return;
	kb_argv_add(&a, "kdos-splash");
	kb_argv_add(&a, verb);
	if (arg)
		kb_argv_add(&a, arg);
	kb_argv_end(&a);
	kb_run(&a);
}

static int boot_open(Boot *b, const char *root, int me, const char *other_uuid)
{
	char p[4200];
	int on, below;

	memset(b, 0, sizeof(*b));
	b->root = root;
	b->me = me ? "b" : "a";
	b->other = me ? "a" : "b";
	b->other_uuid = other_uuid;
	list_load(root, &b->l);
	at(b->store, sizeof(b->store), root, DATA_STORE);
	/* Without the home volume the store would be a directory of this slot,
	 * which is what it is there to replace. */
	mounted(mount_table(), "home", &on, &below);
	if (!on) {
		fprintf(stderr, "bootctl: /home is not mounted, so the data "
				"trees both slots share are not in place\n");
		free(b->l.e);
		return -1;
	}
	/* Closed to everybody but root: a bind is reached through its own
	 * path, and the trees aside keep the modes of where they were. */
	if (kb_mkdir_p(b->store) != 0 || chmod(b->store, 0700) != 0) {
		fprintf(stderr, "bootctl: cannot make %s\n", b->store);
		free(b->l.e);
		return -1;
	}
	in_store(b, p, sizeof(p), ".lock", "");
	p[strlen(p) - 1] = 0;
	int fd = kb_lock_file(p, 1);
	if (fd < 0) {
		printf("the other slot's data is still being copied\n");
		free(b->l.e);
		return -1;
	}
	return fd;
}

/* 1 when the store has no part in the path on this machine: the fstab or a
 * mount puts another filesystem on it or under it, or it is a link or a
 * file. `*bound` is set when its mount is the store's own. */
static int elsewhere(const Boot *b, const Ent *e, int *bound)
{
	char p[4300];
	struct stat st;
	int on, below, fon, fbelow;

	*bound = 0;
	at(p, sizeof(p), b->root, "etc/fstab");
	mounted(p, e->path, &fon, &fbelow);
	mounted(mount_table(), e->path, &on, &below);
	if (fon || fbelow)
		return 1;
	if (on && (e->state == ST_SHARED || e->state == ST_LEFT)) {
		*bound = 1;
		return 0;
	}
	if (on || below)
		return 1;
	at(p, sizeof(p), b->root, e->path);
	return lstat(p, &st) == 0 && !S_ISDIR(st.st_mode);
}

/* A link in the other slot, where a person put the tree somewhere else, in
 * place of this slot's directory when that holds nothing. */
static int take_link(const Boot *b, const Ent *e)
{
	char from[4300], to[4300], t[4096];
	struct stat st;

	at(from, sizeof(from), b->mnt, e->path);
	at(to, sizeof(to), b->root, e->path);
	if (lstat(from, &st) != 0 || !S_ISLNK(st.st_mode))
		return 0;
	ssize_t n = readlink(from, t, sizeof(t) - 1);
	if (n < 0)
		return 0;
	t[n] = 0;
	if (rmdir(to) != 0 && errno != ENOENT)
		return 0;
	kdt_mkparent(to);
	return symlink(t, to) == 0;
}

/* The start in a slot on trial, before its record exists: what the other slot
 * holds of each path, as the states this start works through. */
static void plan_first(Boot *b, const int *skip)
{
	List o = { .n = b->l.n };
	char db[4300], held[4300], why[512];

	o.e = kb_calloc((size_t)b->l.n, sizeof(*o.e));
	memcpy(o.e, b->l.e, (size_t)b->l.n * sizeof(*o.e));
	int aware = record_load(b->mnt, &o);
	kb_strlcpy(b->l.from, b->other_uuid, sizeof(b->l.from));
	slot_stamp(b->mnt, b->l.stamp);
	for (int i = 0; i < b->l.n; i++) {
		Ent *e = &b->l.e[i];
		if (e->kind == KIND_CARRY) {
			/* A release with a record carried it when it armed
			 * this slot. */
			at(db, sizeof(db), b->mnt, "var/lib/kpkg/db");
			if (!aware && carry_path(b->mnt, db, b->root, e->path,
						 b->until, why, sizeof(why)) != 0)
				note(b, "%s; they are still in slot %s", why,
				     b->other);
			else if (!aware && held_of(b->root, b->other_uuid, held,
						   sizeof(held)) == 0)
				carry_held(b->mnt, &b->l, held);
			continue;
		}
		/* The other slot used the store, which is then the newer. */
		if (skip[i] || o.e[i].state == ST_SHARED || o.e[i].state == ST_LEFT)
			continue;
		if (take_link(b, e))
			continue;
		if (tree_files(b->mnt, e->path, NULL))
			e->state = ST_COPYING;
		else
			merge_dirs(b->mnt, b->root, e->path);
	}
	if (!aware)
		kdt_state_late(b->mnt, b->root);
	free(o.e);
}

/* Starts the copies still wanted and waits for them until `until`. 1 when
 * they go on after it. */
static int copy_out(Boot *b)
{
	Ent **v = kb_calloc((size_t)b->l.n + 1, sizeof(*v));
	long long avail = room(b->store, DATA_KEEP);
	int n = 0, k = 0, on = 0;

	for (int i = 0; i < b->l.n; i++) {
		Ent *e = &b->l.e[i];
		long long staged = 0;
		char in[4300];
		if (e->state != ST_COPYING || marked(b, e))
			continue;
		tree_files(b->mnt, e->path, &e->need);
		in_store(b, in, sizeof(in), ".incoming", "");
		tree_files(in, e->path, &staged);
		e->need = e->need > staged ? e->need - staged : 0;
		v[n++] = e;
	}
	qsort(v, (size_t)n, sizeof(*v), need_cmp);
	/* Smallest first, so what fits is most of the paths and the ones a
	 * start can finish are finished in it. */
	for (int i = 0; i < n; i++) {
		if (v[i]->need > avail) {
			note(b, "/%s: slot %s holds %s of it that /home has no "
			     "room for", v[i]->path, b->other,
			     kb_human_size((unsigned long long)v[i]->need));
			v[i]->state = ST_LEFT;
			continue;
		}
		avail -= v[i]->need;
		v[k++] = v[i];
	}
	if (record_save(b->root, &b->l) != 0)
		k = 0;
	if (!k) {
		free(v);
		unmount_other(b);
		return 0;
	}
	splash(b, "total", "1");
	splash(b, "step", "COPYING DATA FROM THE OTHER SLOT");
	fflush(NULL);
	pid_t pid = fork();
	if (pid == 0) {
		char log[4300];
		setsid();
		at(log, sizeof(log), b->root, "run/kdos/carry-data.log");
		int in = open("/dev/null", O_RDONLY);
		int out = open(log, O_WRONLY | O_CREAT | O_APPEND, 0600);
		if (in >= 0)
			dup2(in, 0);
		if (out >= 0) {
			dup2(out, 1);
			dup2(out, 2);
		}
		copy_worker(b, v, k);
		_exit(0);
	}
	free(v);
	if (pid < 0) {
		unmount_other(b);
		return 0;
	}
	for (int st;;) {
		pid_t r = waitpid(pid, &st, WNOHANG);
		if (r == pid || (r < 0 && errno != EINTR))
			break;
		if (now_ms() >= b->until) {
			on = 1;
			setpriority(PRIO_PGRP, (id_t)pid, 10);
			break;
		}
		usleep(50000);
	}
	b->mnt[0] = 0;	/* the worker's to unmount */
	splash(b, "ok", NULL);
	return on;
}

/*
 * Every start of a two-slot machine, from rcS once the fstab is mounted and
 * before a service runs: the shared trees over their paths. `me` is the slot
 * running (0 a, 1 b), `trial` that it is not confirmed yet, `torn` that the
 * other slot is one an update stopped writing. 0, or 1 when a tree is not in
 * place; what a person should know is printed and kept in DATA_NOTES.
 */
int kdt_data_boot(const char *root, int me, const char *other_uuid, int trial,
		  int torn)
{
	const char *e = getenv("KDOS_DATA_WAIT");
	long long wait = (e && *e ? atoll(e) : DATA_WAIT) * 1000;
	Boot b;
	char p[4300], now[65];
	int rc = 0, want = 0, staged = 0, on = 0;
	int lock = boot_open(&b, root, me, other_uuid);
	char first[4300];

	at(first, sizeof(first), root, DATA_FIRST);
	if (lock < 0) {
		/* Confirmed before the next start, this slot would otherwise
		 * never look at the other one. */
		at(p, sizeof(p), root, DATA_RECORD);
		if (trial && !kb_path_exists(p)) {
			kdt_mkparent(first);
			kb_write_file_atomic(first, "");
		}
		return 1;
	}
	b.until = now_ms() + wait;
	int had = record_load(root, &b.l);
	trial |= kb_path_exists(first);
	int *skip = kb_calloc((size_t)b.l.n + 1, sizeof(int));
	int *bound = kb_calloc((size_t)b.l.n + 1, sizeof(int));
	for (int i = 0; i < b.l.n; i++)
		skip[i] = b.l.e[i].kind != KIND_SHARE ||
			  elsewhere(&b, &b.l.e[i], &bound[i]);

	if (!had && trial) {
		/* What an update that was given up copied is no copy of what
		 * the slot holds now. */
		for (int i = 0; i < b.l.n; i++)
			if (unmark(&b, &b.l.e[i]) != 0)
				rc = 1;
		if (mount_other(&b) == 0) {
			plan_first(&b, skip);
		} else {
			note(&b, "slot %s cannot be read, so what it holds in "
			     "/srv, /opt, /usr/local and the other data trees "
			     "is not here", b.other);
			for (int i = 0; i < b.l.n; i++)
				if (!skip[i])
					b.l.e[i].state = ST_LEFT;
		}
	}
	for (int i = 0; i < b.l.n; i++)
		if (b.l.e[i].state == ST_COPYING) {
			if (skip[i] && had)
				b.l.e[i].state = ST_NONE;
			else if (!marked(&b, &b.l.e[i]))
				want = 1;
			else
				staged = 1;
		}
	if ((want || staged) && had) {
		if (torn || mount_other(&b) != 0) {
			/* Kept for a start that can read it, unless the slot
			 * is being written again and holds it no longer. */
			if (!torn && want)
				note(&b, "slot %s cannot be read, so the copy of "
				     "its data waits", b.other);
		} else {
			slot_stamp(b.mnt, now);
			if (strcmp(now, b.l.stamp))
				torn = 1;
			for (int i = 0; !torn && i < b.l.n; i++)
				if (b.l.e[i].state == ST_COPYING &&
				    marked(&b, &b.l.e[i]) == 1 &&
				    outdated(&b, &b.l.e[i]))
					unmark(&b, &b.l.e[i]);
		}
		for (int i = 0; torn && i < b.l.n; i++)
			if (b.l.e[i].state == ST_COPYING &&
			    marked(&b, &b.l.e[i]) != 1)
				b.l.e[i].state = ST_NONE;
	}
	if (b.mnt[0])
		on = copy_out(&b);
	if (b.until < now_ms() + wait / 3)
		b.until = now_ms() + wait / 3;

	for (int i = 0; i < b.l.n; i++) {
		Ent *x = &b.l.e[i];
		struct stat st;
		if (skip[i] || bound[i])
			continue;
		at(p, sizeof(p), root, x->path);
		if (lstat(p, &st) == 0 && !S_ISDIR(st.st_mode))
			continue;	/* take_link's */
		if (x->state == ST_COPYING) {
			int m = marked(&b, x);
			if (m == 1 && adopt(&b, x) != 0) {
				note(&b, "/%s from slot %s could not be put in "
				     "place; the next start tries again",
				     x->path, b.other);
				rc = 1;
				continue;
			}
			if (m == 0) {
				note(&b, "/%s is still being copied out of slot "
				     "%s%s; it is used from the next start",
				     x->path, b.other,
				     on ? " while you work" : "");
				continue;
			}
			if (m < 0) {
				note(&b, "/%s could not be copied out of slot %s",
				     x->path, b.other);
				x->state = ST_LEFT;
				in_store(&b, p, sizeof(p), ".incoming", x->path);
				kb_rmtree(p);
				marker(&b, x, p, sizeof(p));
				unlink(p);
			}
		}
		in_store(&b, p, sizeof(p), "", x->path);
		if (!kb_path_exists(p)) {
			int s = seed(&b, x);
			if (s) {
				if (s < 0)
					note(&b, "/%s could not be put in the "
					     "shared store", x->path);
				if (x->state != ST_LEFT)
					x->state = ST_SLOT;
				rc = 1;
				continue;
			}
		} else if (x->state == ST_NONE || x->state == ST_SLOT) {
			own_aside(&b, x, b.store);
			merge_dirs(root, b.store, x->path);
		}
		if (bind_path(&b, x) != 0) {
			note(&b, "the shared /%s could not be bound in place",
			     x->path);
			rc = 1;
			continue;
		}
		if (x->state != ST_LEFT)
			x->state = ST_SHARED;
	}
	for (int i = 0, left = 0; i < b.l.n; i++)
		if (b.l.e[i].state == ST_LEFT && !left++)
			note(&b, "`kdos-bootctl carry-data --rescue` copies what "
			     "is only in slot %s, and no update erases it before",
			     b.other);
	/* Nothing waits in it: what is there is a copy nobody will use. */
	int waits = 0;
	for (int i = 0; i < b.l.n; i++)
		waits |= b.l.e[i].state == ST_COPYING;
	in_store(&b, p, sizeof(p), ".incoming", "");
	if (!waits && !on && kb_path_exists(p))
		kb_rmtree(p);
	in_store(&b, p, sizeof(p), ".kept", "");
	int nk = 0;
	kb_strv_free(kb_listdir(p, &nk));
	if (nk)
		note(&b, "%s holds data an update found in the way; delete it "
		     "once you need none of it", shown(&b, p));
	if (record_save(root, &b.l) != 0) {
		fprintf(stderr, "bootctl: cannot record where this slot's data "
				"is\n");
		rc = 1;
	} else {
		unlink(first);
	}
	at(p, sizeof(p), root, DATA_NOTES);
	if (b.notes.n)
		kb_write_file_atomic(p, b.notes.p);
	else
		unlink(p);
	kb_buf_free(&b.notes);
	free(skip);
	free(bound);
	free(b.l.e);
	close(lock);
	return rc;
}

/*
 * `carry-data --rescue`: everything under a listed path that only the other
 * slot holds, copied now and for as long as it takes. A path whose shared tree
 * has no file yet takes it; else it goes beside the store, under .kept, since
 * the shared tree is in use. Afterwards nothing stops that slot being written.
 */
int kdt_data_rescue(const char *root, int me, const char *other_uuid)
{
	Boot b;
	Set held = {0};
	char p[4300], lf[4300], rec[4300], db[4300];
	int rc = 0, did = 0;
	int lock = boot_open(&b, root, me, other_uuid);

	if (lock < 0)
		return 1;
	record_load(root, &b.l);
	if (mount_other(&b) != 0) {
		fprintf(stderr, "bootctl: slot %s cannot be read; unlock it, or "
				"unmount it where it is mounted, and run this "
				"again\n", b.other);
		free(b.l.e);
		close(lock);
		return 1;
	}
	if (held_of(root, other_uuid, rec, sizeof(rec)) != 0) {
		unmount_other(&b);
		free(b.l.e);
		close(lock);
		return 1;
	}
	at(p, sizeof(p), b.mnt, DATA_HELD);
	set_read(&held, p);
	set_read(&held, rec);
	set_sort(&held);
	snprintf(lf, sizeof(lf), "%s/.list", b.store);
	for (int i = 0; i < b.l.n; i++) {
		Ent *x = &b.l.e[i];
		Set owned = {0};
		KbBuf list = {0};
		Alone a = { .held = &held, .twin = b.store, .list = &list };
		if (x->kind == KIND_CARRY) {
			at(db, sizeof(db), b.mnt, "var/lib/kpkg/db");
			owned_load(&owned, db, x->path);
			/* Nothing says which files are a person's. */
			if (!owned.n)
				continue;
			a.owned = &owned;
			a.twin = root;
		}
		if (alone(b.mnt, x->path, &a) && list.n) {
			int empty = x->kind == KIND_SHARE &&
				    (x->state == ST_SHARED || x->state == ST_LEFT) &&
				    !tree_files(b.store, x->path, NULL);
			const char *to = empty ? b.store : kept_dir(&b);
			if (a.bytes > room(b.store, DATA_KEEP)) {
				fprintf(stderr, "bootctl: /%s needs %s and /home "
						"has no room for it\n", x->path,
					kb_human_size((unsigned long long)a.bytes));
				rc = 1;
			} else if (a.unread ||
				   copy_list(b.mnt, to, &list, lf, 0, 0) != 0 ||
				   !all_in(b.mnt, to, &list) ||
				   (settle(b.store),
				    held_tree(rec, b.mnt, x->path)) != 0) {
				fprintf(stderr, "bootctl: /%s could not be copied "
						"out of slot %s\n", x->path,
					b.other);
				rc = 1;
			} else {
				snprintf(p, sizeof(p), "%s/%s", to, x->path);
				printf("/%s: %lld file%s of slot %s %s in %s\n",
				       x->path, a.n, a.n == 1 ? "" : "s", b.other,
				       a.n == 1 ? "is" : "are",
				       empty ? p + strlen(b.store) : shown(&b, p));
				did = 1;
				if (x->state == ST_LEFT)
					x->state = ST_SHARED;
			}
		} else if (!a.n && x->state == ST_LEFT) {
			x->state = ST_SHARED;
		} else if (a.n) {
			fprintf(stderr, "bootctl: /%s of slot %s cannot be read "
					"through\n", x->path, b.other);
			rc = 1;
		}
		set_free(&owned);
		kb_buf_free(&list);
	}
	if (!did && !rc)
		printf("slot %s holds no data that is not here\n", b.other);
	if (record_save(root, &b.l) != 0)
		rc = 1;
	set_free(&held);
	unmount_other(&b);
	free(b.l.e);
	close(lock);
	return rc;
}
