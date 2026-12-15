/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kpkg check — does the root still hold what was installed
 *
 *   kpkg check [--root <path>] [--brief] [--log <file>] [--jobs <n>] <package>...
 *   kpkg check [--root <path>] [--brief] [--log <file>] [--jobs <n>] --all
 *
 * Each package's manifest is walked against the root and its file record
 * (`<db>/.files/<name>`, kpkg.h):
 *
 *   missing  a path in the manifest with nothing at it, or a directory
 *            entry that is not a directory
 *   changed  a recorded regular file whose bytes do not hash to the
 *            record, or that is not a regular file; an index kpkg's
 *            triggers rewrite (texlive's ls-R) is checked for presence
 *   mode     a recorded regular file whose permission bits differ
 *   config   a recorded file under etc/ that is changed or whose mode
 *            differs: configuration a person edited, reported and never a
 *            failure. A missing file under etc/ is still `missing`.
 *   unreadable  a path the check may not look at or a recorded file it may
 *            not read (a 0700 file or directory checked without root), so
 *            nothing is known of it. It fails exactly where the line it
 *            replaces would have: a path that cannot be looked at always
 *            (it would have been `missing`), and a file that cannot be read
 *            outside etc/ (`changed`); a file under etc/ that cannot be read
 *            is reported like `config`, and does not fail.
 *
 * `--all` checks every installed package and also lists, as `unowned`, the
 * files and links under usr/ and opt/ that no package claims, less the
 * indexes kpkg's own triggers write and Python's `__pycache__` bytecode.
 *
 * Exit 0 when nothing is missing, changed or unreadable, 1 when something is,
 * 2 for a usage error or a package that is not installed. A `config` file and
 * an unowned file are reported and do not change the status: an edited
 * /etc/fstab is the machine's configuration, not damage, and the fs/
 * skeleton and every file a person adds under /usr/local are unowned by
 * design. `kdos update apply` gates a slot on this status, so a file counted
 * as `config` there is one an update keeps without question.
 *
 * `--brief` prints only the `missing`, `changed`, `mode` and `unreadable`
 * lines and the summary; `config` and `unowned` files are still counted
 * there, and the summary adds `, N unreadable` only when something was.
 * `--log <file>` writes every line, the summary included, to <file> (created 0644,
 * truncated) whatever `--brief` leaves off the terminal; a log that cannot be
 * opened is reported and the check runs without it. Neither changes the exit
 * status. `kdos update apply` checks a slot with both, so an apply prints the
 * faults and the count and the slot's file list stays in its log.
 *
 * Paths are joined to the root as the manifest spells them, so `./bin/x` on a
 * merged-/usr root is checked through the root's own `bin` link. Ownership
 * for the unowned walk is the canonical table (kp_owned_load), so a file
 * claimed under either spelling is owned.
 *
 * THE PACKAGES ARE HASHED BY SEVERAL WORKERS, and printed as one would have
 * printed them. `--jobs <n>` workers (by default one per online processor,
 * at most eight) are forked processes, each taking the next package from a
 * shared counter and sending its lines and counts back on its own pipe; the
 * parent prints each package's lines in the order one process would, so the
 * output, the log and the exit status are the same whatever <n> is. A
 * worker that dies leaves its packages to the parent, which checks them
 * itself. `--jobs 1` is one process, as the check always was.
 * ---------------------------------
 */

#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "kdos-kpkg.h"

/* The workers --jobs defaults to at most: hashing is bound by the disk well
 * before sixteen processors are busy. */
#define CHECK_JOBS_DEFAULT_MAX 8
#define CHECK_JOBS_MAX 64

typedef struct {
	char *path;	/* `./usr/bin/tar`, borrowed from the record blob */
	char *sha;	/* 64 hex, borrowed                               */
	unsigned mode;
} Rec;

/* What a package's check found: the counts, and in a worker the lines. */
typedef struct {
	int missing, changed, mode, config, unowned, unrecorded;
	int unreadable, unreadable_conf;
	int brief;	/* --brief: config and unowned lines are counted only */
	FILE *log;	/* --log: every line, or NULL                        */
	KbBuf *lines;	/* in a worker: each line, led by its quiet flag     */
} Tally;

/* One finding or summary line: to the log when there is one, and to stdout
 * unless it is a `config` or `unowned` line under --brief. */
static void put(const Tally *t, int quiet, const char *line)
{
	if (!(quiet && t->brief))
		fputs(line, stdout);
	if (t->log)
		fputs(line, t->log);
}

/* A line as put() prints it, or in a worker kept for the parent to print. */
static void say(const Tally *t, int quiet, const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));
static void say(const Tally *t, int quiet, const char *fmt, ...)
{
	KbBuf b = {0};
	va_list ap;
	char small[512];
	va_start(ap, fmt);
	int n = vsnprintf(small, sizeof(small), fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	if ((size_t)n >= sizeof(small)) {
		char *big = kb_calloc((size_t)n + 1, 1);
		va_start(ap, fmt);
		vsnprintf(big, (size_t)n + 1, fmt, ap);
		va_end(ap);
		kb_buf_str(&b, big);
		free(big);
	} else {
		kb_buf_str(&b, small);
	}
	if (t->lines) {
		kb_buf_add(t->lines, quiet ? "1" : "0", 1);
		kb_buf_str(t->lines, b.p);
	} else {
		put(t, quiet, b.p);
	}
	kb_buf_free(&b);
}

static int cmp_rec(const void *a, const void *b)
{
	return strcmp(((const Rec *)a)->path, ((const Rec *)b)->path);
}

/* The record blob parsed in place: each line split into its three fields. A
 * line that is not `<64 hex> <octal> <path>` is skipped. */
static Rec *parse_record(char *blob, int *n)
{
	int cap = 256;
	Rec *v = kb_calloc((size_t)cap, sizeof(*v));
	*n = 0;
	for (char *l = blob, *nl; l && *l; l = nl) {
		nl = strchr(l, '\n');
		if (nl)
			*nl++ = 0;
		char *sp1 = strchr(l, ' ');
		if (!sp1 || sp1 - l != 64)
			continue;
		char *sp2 = strchr(sp1 + 1, ' ');
		if (!sp2 || !sp2[1])
			continue;
		*sp1 = *sp2 = 0;
		if (*n == cap) {
			cap *= 2;
			Rec *nv = kb_calloc((size_t)cap, sizeof(*nv));
			memcpy(nv, v, (size_t)*n * sizeof(*nv));
			free(v);
			v = nv;
		}
		v[*n].sha = l;
		v[*n].mode = (unsigned)strtoul(sp1 + 1, NULL, 8);
		v[*n].path = sp2 + 1;
		(*n)++;
	}
	qsort(v, (size_t)*n, sizeof(*v), cmp_rec);
	return v;
}

static const Rec *find_rec(const Rec *v, int n, const char *path)
{
	Rec key = { (char *)path, NULL, 0 };
	return bsearch(&key, v, (size_t)n, sizeof(*v), cmp_rec);
}

static int generated(const char *rel);

/* A path the check may not look at, or a file it may not read. `conf`, a
 * file under etc/ that was found but cannot be read, is a line like
 * `config`, quiet under --brief and no failure; every other one fails, as
 * the `missing` or `changed` it stands for would. */
static void unreadable(Tally *t, const char *name, const char *path, int conf)
{
	say(t, conf, "%s: unreadable %s\n", name, path);
	if (conf)
		t->unreadable_conf++;
	else
		t->unreadable++;
}

static int check_one(const KpConf *c, const char *root, const char *name,
		     Tally *t)
{
	char *db = kp_db_dir(c);
	char *entry = kb_path_join(db, name);
	free(db);
	size_t len = 0;
	char *man = kb_read_all(entry, &len);
	free(entry);
	if (!man) {
		kp_err("%s is not installed", name);
		return -1;
	}

	size_t rlen = 0;
	char *blob = kp_installed_files(c, name, &rlen);
	int nrec = 0;
	Rec *rec = blob ? parse_record(blob, &nrec) : NULL;
	if (!blob)
		t->unrecorded++;

	char *body = strchr(man, '\n');
	for (char *l = body ? body + 1 : NULL, *nl; l && *l; l = nl) {
		nl = strchr(l, '\n');
		if (nl)
			*nl++ = 0;
		size_t ll = strlen(l);
		if (!ll)
			continue;
		char *full = kb_path_join(root, l);
		const char *rel = strncmp(l, "./", 2) ? l : l + 2;
		int conf = !strncmp(rel, "etc/", 4);
		struct stat st;
		int dir = l[ll - 1] == '/';
		int got = dir ? stat(full, &st) : lstat(full, &st);
		if (got != 0 && (errno == EACCES || errno == EPERM)) {
			unreadable(t, name, l, 0);
		} else if (dir) {
			if (got != 0 || !S_ISDIR(st.st_mode)) {
				say(t, 0, "%s: missing %s\n", name, l);
				t->missing++;
			}
		} else if (got != 0) {
			say(t, 0, "%s: missing %s\n", name, l);
			t->missing++;
		} else {
			const Rec *r = rec ? find_rec(rec, nrec, l) : NULL;
			char hex[65];
			if (!r || generated(rel)) {
				/* No record: a link, a device node, or an
				 * install that kept none. Present is all
				 * there is to know. An index a trigger
				 * rewrites (texlive's ls-R) differs from
				 * the package's copy by design. */
			} else if (S_ISREG(st.st_mode) &&
				   kb_sha256_file(full, hex) != 0) {
				unreadable(t, name, l, conf);
			} else if (!S_ISREG(st.st_mode) || strcmp(hex, r->sha)) {
				say(t, conf, "%s: %s %s\n", name,
				       conf ? "config" : "changed", l);
				if (conf)
					t->config++;
				else
					t->changed++;
			} else if ((st.st_mode & 07777) != r->mode) {
				say(t, conf, "%s: %s %s %04o, installed %04o\n",
				    name, conf ? "config mode" : "mode", l,
				       (unsigned)(st.st_mode & 07777), r->mode);
				if (conf)
					t->config++;
				else
					t->mode++;
			}
		}
		free(full);
	}
	free(rec);
	free(blob);
	free(man);
	return 0;
}

/* ── unowned ────────────────────────────────────────────────────────────── */

/* What kpkg's triggers (triggers.c) write, which no package owns or which
 * the trigger rewrites over the package's copy, and the bytecode Python
 * writes beside a module. `rel` has no `./`. */
static int generated(const char *rel)
{
	static const char *const exact[] = {
		"usr/share/glib-2.0/schemas/gschemas.compiled",
		"usr/lib/gio/modules/giomodule.cache",
		"usr/share/info/dir",
		"usr/share/applications/mimeinfo.cache",
		"usr/share/applications/intent.cache",
		"usr/lib/vlc/plugins/plugins.dat",
	};
	for (size_t i = 0; i < sizeof(exact) / sizeof(*exact); i++)
		if (!strcmp(rel, exact[i]))
			return 1;

	static const char *const under[] = {
		"usr/lib/fontconfig/cache/",
	};
	for (size_t i = 0; i < sizeof(under) / sizeof(*under); i++)
		if (!strncmp(rel, under[i], strlen(under[i])))
			return 1;

	/* update-mime-database writes everything under mime/ but the XML in
	 * packages/, which is what packages ship. */
	static const char mime[] = "usr/share/mime/";
	static const char mime_xml[] = "usr/share/mime/packages/";
	if (!strncmp(rel, mime, sizeof(mime) - 1) &&
	    strncmp(rel, mime_xml, sizeof(mime_xml) - 1))
		return 1;

	const char *base = strrchr(rel, '/');
	base = base ? base + 1 : rel;
	struct {
		const char *prefix;
		const char *base;
	} named[] = {
		{ "usr/lib/gdk-pixbuf-2.0/", "loaders.cache" },
		{ "usr/share/man/", "mandoc.db" },
		{ "usr/share/fonts/", "fonts.dir" },
		{ "usr/share/texmf-", "ls-R" },
		{ "usr/share/icons/", "icon-theme.cache" },
	};
	for (size_t i = 0; i < sizeof(named) / sizeof(*named); i++)
		if (!strncmp(rel, named[i].prefix, strlen(named[i].prefix)) &&
		    !strcmp(base, named[i].base))
			return 1;

	return strstr(rel, "/__pycache__/") != NULL;
}

static void walk_unowned(const char *root, const char *rel,
			 const KpOwned *owned, Tally *t)
{
	char *dir = kb_path_join(root, rel);
	char **names = kb_listdir(dir, NULL);
	for (char **p = names; p && *p; p++) {
		char *child = kb_path_join(rel, *p);
		char *full = kb_path_join(dir, *p);
		struct stat st;
		if (lstat(full, &st) == 0) {
			if (S_ISDIR(st.st_mode)) {
				walk_unowned(root, child, owned, t);
			} else if (!kp_owned_owner(owned, child) &&
				   !generated(child)) {
				say(t, 1, "unowned ./%s\n", child);
				t->unowned++;
			}
		}
		free(child);
		free(full);
	}
	kb_strv_free(names);
	free(dir);
}

/* ── the workers ────────────────────────────────────────────────────────── */

/* One package's answer on a worker's pipe: this, then `len` bytes of lines. */
typedef struct {
	int idx, rc;
	int missing, changed, mode, config, unrecorded;
	int unreadable, unreadable_conf;
	size_t len;
} Answer;

typedef struct {
	int done, rc;
	Tally t;	/* the counts; t.lines holds the lines */
} Result;

static int write_all(int fd, const void *p, size_t n)
{
	const char *c = p;
	while (n) {
		ssize_t w = write(fd, c, n);
		if (w < 0 && errno == EINTR)
			continue;
		if (w <= 0)
			return -1;
		c += w;
		n -= (size_t)w;
	}
	return 0;
}

/* A worker: the next package from the shared counter until none is left,
 * each answered on `fd`. Never returns. */
static void worker(const KpConf *c, const char *root, char **pkgs, int n,
		   int *next, int brief, int fd)
{
	for (;;) {
		int i = __atomic_fetch_add(next, 1, __ATOMIC_SEQ_CST);
		if (i >= n)
			break;
		KbBuf lines = {0};
		Tally t = {0};
		t.brief = brief;
		t.lines = &lines;
		Answer a = {0};
		a.idx = i;
		a.rc = check_one(c, root, pkgs[i], &t);
		a.missing = t.missing;
		a.changed = t.changed;
		a.mode = t.mode;
		a.config = t.config;
		a.unrecorded = t.unrecorded;
		a.unreadable = t.unreadable;
		a.unreadable_conf = t.unreadable_conf;
		a.len = lines.n;
		if (write_all(fd, &a, sizeof(a)) != 0 ||
		    (lines.n && write_all(fd, lines.p, lines.n) != 0))
			_exit(1);
		kb_buf_free(&lines);
	}
	_exit(0);
}

/* A finished package's lines printed, and its counts added to `t`. */
static void replay(Tally *t, const Result *r)
{
	const KbBuf *b = r->t.lines;
	for (size_t i = 0; b && i < b->n;) {
		int quiet = b->p[i] == '1';
		const char *line = b->p + i + 1;
		const char *nl = memchr(line, '\n', b->n - i - 1);
		size_t len = nl ? (size_t)(nl - line) + 1 : b->n - i - 1;
		char *one = kb_calloc(len + 1, 1);
		memcpy(one, line, len);
		put(t, quiet, one);
		free(one);
		i += len + 1;
	}
	t->missing += r->t.missing;
	t->changed += r->t.changed;
	t->mode += r->t.mode;
	t->config += r->t.config;
	t->unrecorded += r->t.unrecorded;
	t->unreadable += r->t.unreadable;
	t->unreadable_conf += r->t.unreadable_conf;
}

/* The answers waiting in one worker's buffer, moved into `res`. */
static void take_answers(KbBuf *in, Result *res, int n)
{
	size_t at = 0;
	while (in->n - at >= sizeof(Answer)) {
		Answer a;
		memcpy(&a, in->p + at, sizeof(a));
		if (in->n - at - sizeof(a) < a.len)
			break;
		if (a.idx >= 0 && a.idx < n && !res[a.idx].done) {
			Result *r = &res[a.idx];
			r->done = 1;
			r->rc = a.rc;
			r->t.missing = a.missing;
			r->t.changed = a.changed;
			r->t.mode = a.mode;
			r->t.config = a.config;
			r->t.unrecorded = a.unrecorded;
			r->t.unreadable = a.unreadable;
			r->t.unreadable_conf = a.unreadable_conf;
			r->t.lines = kb_calloc(1, sizeof(KbBuf));
			kb_buf_add(r->t.lines, in->p + at + sizeof(a), a.len);
		}
		at += sizeof(a) + a.len;
	}
	memmove(in->p, in->p + at, in->n - at);
	in->n -= at;
}

/*
 * Check `pkgs` with `jobs` workers, printing as one process would: package i
 * is printed once every package before it has been. Returns 2 when a package
 * was not installed, else 0; the counts are added to `t`.
 */
static int check_many(const KpConf *c, const char *root, char **pkgs, int n,
		      int jobs, Tally *t)
{
	int rc = 0;
	if (jobs > n)
		jobs = n;
	if (jobs <= 1) {
		for (int i = 0; i < n; i++)
			if (check_one(c, root, pkgs[i], t) != 0)
				rc = 2;
		return rc;
	}

	int *next = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
			 MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	Result *res = kb_calloc((size_t)n, sizeof(*res));
	pid_t *pid = kb_calloc((size_t)jobs, sizeof(*pid));
	struct pollfd *pf = kb_calloc((size_t)jobs, sizeof(*pf));
	KbBuf *in = kb_calloc((size_t)jobs, sizeof(*in));
	int live = 0;
	if (next != MAP_FAILED) {
		*next = 0;
		fflush(stdout);
		fflush(stderr);
		if (t->log)
			fflush(t->log);
		for (int j = 0; j < jobs; j++) {
			int fd[2];
			pf[j].fd = -1;
			if (pipe(fd) != 0)
				continue;
			pid[j] = fork();
			if (pid[j] == 0) {
				close(fd[0]);
				for (int k = 0; k < j; k++)
					if (pf[k].fd >= 0)
						close(pf[k].fd);
				worker(c, root, pkgs, n, next, t->brief, fd[1]);
			}
			close(fd[1]);
			if (pid[j] < 0) {
				close(fd[0]);
				continue;
			}
			pf[j].fd = fd[0];
			pf[j].events = POLLIN;
			live++;
		}
	}

	int shown = 0;
	char chunk[65536];
	while (live > 0) {
		if (poll(pf, (nfds_t)jobs, -1) < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		for (int j = 0; j < jobs; j++) {
			if (pf[j].fd < 0 || !pf[j].revents)
				continue;
			ssize_t r = read(pf[j].fd, chunk, sizeof(chunk));
			if (r < 0 && errno == EINTR)
				continue;
			if (r <= 0) {
				close(pf[j].fd);
				pf[j].fd = -1;
				live--;
				continue;
			}
			kb_buf_add(&in[j], chunk, (size_t)r);
			take_answers(&in[j], res, n);
		}
		for (; shown < n && res[shown].done; shown++) {
			replay(t, &res[shown]);
			if (res[shown].rc != 0)
				rc = 2;
			kb_buf_free(res[shown].t.lines);
			free(res[shown].t.lines);
		}
	}
	for (int j = 0; j < jobs; j++) {
		if (pid[j] > 0)
			while (waitpid(pid[j], NULL, 0) < 0 && errno == EINTR)
				;
		kb_buf_free(&in[j]);
	}
	/* What no worker answered for, a worker that died or one that never
	 * started, is checked here, in its place in the order. */
	for (; shown < n; shown++) {
		if (res[shown].done) {
			replay(t, &res[shown]);
			if (res[shown].rc != 0)
				rc = 2;
			kb_buf_free(res[shown].t.lines);
			free(res[shown].t.lines);
		} else if (check_one(c, root, pkgs[shown], t) != 0) {
			rc = 2;
		}
	}
	if (next != MAP_FAILED)
		munmap(next, sizeof(int));
	free(res);
	free(pid);
	free(pf);
	free(in);
	return rc;
}

/* ──────────────────────────────────────────────────────────────────────── */

int kp_cmd_check(KpConf *c, int argc, char **argv)
{
	int all = 0, brief = 0, jobs = 0;
	const char *logp = NULL;
	char **want = kb_calloc((size_t)argc + 1, sizeof(*want));
	int nwant = 0;
	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--all"))
			all = 1;
		else if (!strcmp(argv[i], "--brief"))
			brief = 1;
		else if (!strcmp(argv[i], "--log") && i + 1 < argc)
			logp = argv[++i];
		else if (!strcmp(argv[i], "--root") && i + 1 < argc)
			kb_strlcpy(c->root, argv[++i], sizeof(c->root));
		else if (!strcmp(argv[i], "--jobs") && i + 1 < argc) {
			char *end;
			long v = strtol(argv[++i], &end, 10);
			if (*end || v < 1 || v > CHECK_JOBS_MAX) {
				kp_err("--jobs takes 1 to %d, not %s",
				       CHECK_JOBS_MAX, argv[i]);
				free(want);
				return 2;
			}
			jobs = (int)v;
		} else if (argv[i][0] == '-') {
			kp_err("unknown option: %s", argv[i]);
			free(want);
			return 2;
		} else
			want[nwant++] = argv[i];
	}
	if (all == (nwant > 0)) {
		fprintf(stderr, "Usage: kpkg check [--root <path>] [--brief] [--log <file>] "
		       "[--jobs <n>] <package>...\n"
		       "       kpkg check [--root <path>] [--brief] [--log <file>] "
		       "[--jobs <n>] --all\n");
		free(want);
		return 2;
	}

	const char *root = c->root[0] ? c->root : "/";
	char **names = NULL;
	if (all) {
		char *db = kp_db_dir(c);
		names = kb_listdir(db, NULL);
		free(db);
	}

	Tally t = {0};
	t.brief = brief;
	if (logp && !(t.log = fopen(logp, "w")))
		kp_err("cannot write %s: %s", logp, strerror(errno));
	int npkg = 0;
	if (all) {
		nwant = 0;
		for (char **p = names; p && *p; p++)
			if ((*p)[0] != '.')
				nwant++;
		free(want);
		want = kb_calloc((size_t)nwant + 1, sizeof(*want));
		nwant = 0;
		for (char **p = names; p && *p; p++)
			if ((*p)[0] != '.')
				want[nwant++] = *p;
	}
	if (!jobs) {
		long cpus = sysconf(_SC_NPROCESSORS_ONLN);
		jobs = cpus < 1 ? 1 : cpus > CHECK_JOBS_DEFAULT_MAX
					? CHECK_JOBS_DEFAULT_MAX : (int)cpus;
	}
	int rc = check_many(c, root, want, nwant, jobs, &t);
	npkg = nwant;
	kb_strv_free(names);
	free(want);

	if (all) {
		KpOwned *owned = kp_owned_load(c);
		static const char *const tops[] = { "usr", "opt" };
		for (size_t i = 0; i < sizeof(tops) / sizeof(*tops); i++) {
			char *top = kb_path_join(root, tops[i]);
			struct stat st;
			if (lstat(top, &st) == 0 && S_ISDIR(st.st_mode))
				walk_unowned(root, tops[i], owned, &t);
			free(top);
		}
		kp_owned_free(owned);
	}

	say(&t, 0, "%d package%s checked: %d missing, %d changed, %d mode, "
	    "%d config", npkg, npkg == 1 ? "" : "s", t.missing, t.changed,
	    t.mode, t.config);
	if (all)
		say(&t, 0, ", %d unowned", t.unowned);
	if (t.unreadable + t.unreadable_conf)
		say(&t, 0, ", %d unreadable", t.unreadable + t.unreadable_conf);
	say(&t, 0, "\n");
	if (t.unrecorded)
		say(&t, 0, "%d package%s installed with no file record: checked "
		    "for presence only\n", t.unrecorded,
		    t.unrecorded == 1 ? "" : "s");
	if (t.log)
		fclose(t.log);
	if (rc)
		return rc;
	return t.missing || t.changed || t.mode || t.unreadable ? 1 : 0;
}
