/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kinstall-core — what the chosen groups and ports bring
 *
 * A front end that shows "will be installed" beside the picks needs the
 * packages, why each comes and what it costs, before the install and with
 * nothing written. A second solver here would answer differently from the
 * one the Packs step runs, so the release's own is asked: `kdos update
 * install --dry-run --prebuilt` for each port the Packs step would install,
 * the answers merged. The recipes, with the index's `N:` lines, are read
 * only to say which pick needs which package, and stand in for the solver
 * when no index is to be had.
 * The rules are in kinstall-core.h, above KiResolution.
 */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "kinstall-core.h"

/* ── names ─────────────────────────────────────────────────────────────── */

typedef struct {
	char (*v)[64];
	int n;
} Names;

static int names_has(const Names *s, const char *name)
{
	for (int i = 0; i < s->n; i++)
		if (!strcmp(s->v[i], name))
			return 1;
	return 0;
}

static void names_add(Names *s, const char *name)
{
	if (!ki_port_name_ok(name) || names_has(s, name))
		return;
	s->v = kb_realloc(s->v, (size_t)(s->n + 1) * sizeof(*s->v));
	kb_strlcpy(s->v[s->n++], name, sizeof(s->v[0]));
}

/* ── the dry runs ──────────────────────────────────────────────────────── */

/* At most this many `kdos` at once: each reads the index and the installed
 * set afresh, and a group of a Gear set is forty of them. */
#define RUN_PAR 8
/* What one run's output is kept to; a dry run prints a line a package. */
#define RUN_CAP (8u << 20)

typedef struct {
	char *argv[8];
	KbBuf out;	/* standard output and error, in one          */
	pid_t pid;
	int fd;
	int status;	/* exit status, 128 + a signal, -1 unstarted  */
	double heard;
} Run;

static void run_start(Run *r)
{
	int p[2];

	r->fd = -1;
	r->status = -1;
	if (pipe2(p, O_CLOEXEC) < 0)
		return;
	r->pid = fork();
	if (r->pid < 0) {
		close(p[0]);
		close(p[1]);
		return;
	}
	if (r->pid == 0) {
		int nul = open("/dev/null", O_RDONLY);

		setpgid(0, 0);
		if (nul >= 0)
			dup2(nul, 0);
		dup2(p[1], 1);
		dup2(p[1], 2);
		kb_child_reset_signals();
		execvp(r->argv[0], r->argv);
		dprintf(2, "cannot run %s: %s\n", r->argv[0], strerror(errno));
		_exit(127);
	}
	/* Both sides set the group, so a stop before the child ran still
	 * reaches it and whatever it started. */
	setpgid(r->pid, r->pid);
	close(p[1]);
	r->fd = p[0];
	r->heard = kb_now_s();
}

static void run_end(Run *r, int stop)
{
	int st = 0;

	if (stop)
		kill(-r->pid, SIGKILL);
	close(r->fd);
	r->fd = -1;
	while (waitpid(r->pid, &st, 0) < 0 && errno == EINTR)
		;
	r->status = WIFSIGNALED(st) ? 128 + WTERMSIG(st)
		    : WIFEXITED(st) ? WEXITSTATUS(st) : 128;
}

/*
 * Every run of `r[0..n)`, at most RUN_PAR at a time, each one's output kept
 * whole in its `out`. `quiet_s` above 0 is how long one may print nothing
 * before its process group is killed, as the Packs step stops a silent
 * fetch.
 */
static void runs_all(Run *r, int n, int quiet_s)
{
	int next = 0, live = 0;

	while (next < n || live) {
		struct pollfd pfd[RUN_PAR];
		Run *who[RUN_PAR];
		int np = 0, wait_ms = -1;
		double now;

		while (live < RUN_PAR && next < n) {
			run_start(&r[next]);
			live += r[next].fd >= 0;
			next++;
		}
		now = kb_now_s();
		for (int i = 0; i < next; i++) {
			if (r[i].fd < 0)
				continue;
			if (quiet_s > 0) {
				int left = (int)((r[i].heard + quiet_s - now) *
						 1000) + 1;

				if (left <= 0) {
					run_end(&r[i], 1);
					live--;
					continue;
				}
				if (wait_ms < 0 || left < wait_ms)
					wait_ms = left;
			}
			pfd[np] = (struct pollfd){ .fd = r[i].fd, .events = POLLIN };
			who[np++] = &r[i];
		}
		if (!np)
			continue;
		if (poll(pfd, (nfds_t)np, wait_ms) < 0 && errno != EINTR)
			break;
		for (int k = 0; k < np; k++) {
			char buf[16384];
			ssize_t got;

			if (!pfd[k].revents)
				continue;
			got = read(who[k]->fd, buf, sizeof(buf));
			if (got < 0 && (errno == EINTR || errno == EAGAIN))
				continue;
			if (got <= 0) {
				run_end(who[k], 0);
				live--;
				continue;
			}
			who[k]->heard = kb_now_s();
			if (who[k]->out.n + (size_t)got <= RUN_CAP)
				kb_buf_add(&who[k]->out, buf, (size_t)got);
		}
	}
}

/* ── the index's sizes and versions ────────────────────────────────────── */

typedef struct {
	char name[64];
	char file[256];
	char version[80];
	long long isize;
	int delta;		/* `O:`: a delta, not the whole package     */
	int measured;		/* the stanza carries an `N:` line          */
	char needs_bo[512];	/* its words, space-separated               */
} IxRow;

/* <cache>/PACKAGES, kpkg's `K:value` stanzas: each package file's name,
 * version, installed size (`I:`, -1 when the stanza has none) and the
 * ports/buildonly ports its run-time needs are met by (`N:`). The dry run
 * has verified the index before it listed a file of it. */
static IxRow *index_rows(const char *cache, int *n)
{
	char *path = kb_path_join(cache, "PACKAGES");
	char *data = kb_read_all(path, NULL);
	IxRow *rows = NULL, cur;
	char ver[64] = "", rel[16] = "";

	free(path);
	*n = 0;
	memset(&cur, 0, sizeof(cur));
	cur.isize = -1;
	for (char *l = data, *nl; l; l = nl ? nl + 1 : NULL) {
		nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		l[strcspn(l, "\r")] = 0;
		if (!*l) {
			if (cur.file[0]) {
				snprintf(cur.version, sizeof(cur.version),
					 "%s%s%s", ver, rel[0] ? "-" : "", rel);
				rows = kb_realloc(rows, (size_t)(*n + 1) *
							       sizeof(*rows));
				rows[(*n)++] = cur;
			}
			memset(&cur, 0, sizeof(cur));
			cur.isize = -1;
			ver[0] = rel[0] = 0;
		} else if (l[0] && l[1] == ':') {
			const char *v = l + 2;

			if (l[0] == 'P')
				kb_strlcpy(cur.name, v, sizeof(cur.name));
			else if (l[0] == 'F')
				kb_strlcpy(cur.file, v, sizeof(cur.file));
			else if (l[0] == 'O')
				cur.delta = 1;
			else if (l[0] == 'N') {
				kb_strlcpy(cur.needs_bo, v,
					   sizeof(cur.needs_bo));
				cur.measured = 1;
			}
			else if (l[0] == 'V')
				kb_strlcpy(ver, v, sizeof(ver));
			else if (l[0] == 'R')
				kb_strlcpy(rel, v, sizeof(rel));
			else if (l[0] == 'I' && *v >= '0' && *v <= '9')
				cur.isize = atoll(v);
		}
		if (!nl && cur.file[0]) {
			snprintf(cur.version, sizeof(cur.version), "%s%s%s",
				 ver, rel[0] ? "-" : "", rel);
			rows = kb_realloc(rows, (size_t)(*n + 1) * sizeof(*rows));
			rows[(*n)++] = cur;
		}
	}
	free(data);
	return rows;
}

/* ── the recipes ───────────────────────────────────────────────────────── */

typedef struct {
	char name[64];
	int found;		/* the tree has its recipe          */
	char **deps;		/* its `depends`, NULL-terminated   */
	char version[80];
	unsigned walk;		/* the last walk that came by it    */
} Rec;

typedef struct {
	char dir[4096];
	char **shelves;
	char **buildonly;
	Rec **rec;		/* each its own allocation: a walk holds
				 * pointers across rec_get()'s growth */
	int nrec;
	IxRow *ix;		/* the index's stanzas, NULL with none */
	int nix;
	unsigned walk;
	KiResolution *r;
	Names picked;
} Ctx;

/* `key = value` of a recipe, the value to the end of its line. */
static void recipe_key(const char *recipe, const char *key, char *out,
		       size_t cap)
{
	size_t kl = strlen(key);

	out[0] = 0;
	for (const char *l = recipe; l && *l;) {
		const char *nl = strchr(l, '\n'), *v;
		size_t len;

		while (*l == ' ' || *l == '\t')
			l++;
		if (!strncmp(l, key, kl)) {
			v = l + kl;
			while (*v == ' ' || *v == '\t')
				v++;
			if (*v == '=') {
				v++;
				while (*v == ' ' || *v == '\t')
					v++;
				len = nl ? (size_t)(nl - v) : strlen(v);
				while (len && (v[len - 1] == '\r' ||
					       v[len - 1] == ' ' ||
					       v[len - 1] == '\t'))
					len--;
				if (len >= cap)
					len = cap - 1;
				memcpy(out, v, len);
				out[len] = 0;
				return;
			}
		}
		l = nl ? nl + 1 : NULL;
	}
}

static Rec *rec_get(Ctx *c, const char *name)
{
	Rec *rec;
	char *data;

	for (int i = 0; i < c->nrec; i++)
		if (!strcmp(c->rec[i]->name, name))
			return c->rec[i];
	rec = kb_calloc(1, sizeof(*rec));
	kb_strlcpy(rec->name, name, sizeof(rec->name));
	data = ki_recipe_read(c->dir, c->shelves, name);
	if (data) {
		char deps[4096], ver[64], rel[16];
		int nd = 0;

		rec->found = 1;
		recipe_key(data, "depends", deps, sizeof(deps));
		recipe_key(data, "version", ver, sizeof(ver));
		recipe_key(data, "release", rel, sizeof(rel));
		snprintf(rec->version, sizeof(rec->version), "%s-%s", ver,
			 rel[0] ? rel : "1");
		rec->deps = kb_calloc(strlen(deps) / 2 + 2, sizeof(char *));
		for (char *save = NULL, *w = strtok_r(deps, " \t", &save); w;
		     w = strtok_r(NULL, " \t", &save))
			if (ki_port_name_ok(w))
				rec->deps[nd++] = kb_strdup(w);
		free(data);
	}
	c->rec = kb_realloc(c->rec, (size_t)(c->nrec + 1) * sizeof(*c->rec));
	c->rec[c->nrec++] = rec;
	return rec;
}

static int in_strv(char *const *v, const char *s)
{
	for (; v && *v; v++)
		if (!strcmp(*v, s))
			return 1;
	return 0;
}

/* The words of <tree>/buildonly, '#' to the end of a line a comment. */
static char **words_load(const char *dir, const char *file)
{
	char *path = kb_path_join(dir, file);
	char *data = kb_read_all(path, NULL);
	char **v = kb_calloc(1, sizeof(*v));
	int n = 0;

	free(path);
	for (char *l = data, *nl; l; l = nl ? nl + 1 : NULL) {
		nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		l[strcspn(l, "#")] = 0;
		for (char *save = NULL, *w = strtok_r(l, " \t\r", &save); w;
		     w = strtok_r(NULL, " \t\r", &save)) {
			v = kb_realloc(v, (size_t)(n + 2) * sizeof(*v));
			v[n++] = kb_strdup(w);
			v[n] = NULL;
		}
	}
	free(data);
	return v;
}

/* ── the set ───────────────────────────────────────────────────────────── */

/* Package `name` in the set, added at its end when new: the pick `via` is
 * the one whose run listed it first. */
static KiResPkg *pkg_find(KiResolution *r, const char *name)
{
	for (int i = 0; i < r->npkg; i++)
		if (!strcmp(r->pkg[i].name, name))
			return &r->pkg[i];
	return NULL;
}

static KiResPkg *pkg_add(Ctx *c, const char *name, const char *via)
{
	KiResolution *r = c->r;
	KiResPkg *p = pkg_find(r, name);

	if (p)
		return p;
	r->pkg = kb_realloc(r->pkg, (size_t)(r->npkg + 1) * sizeof(*r->pkg));
	p = &r->pkg[r->npkg++];
	memset(p, 0, sizeof(*p));
	kb_strlcpy(p->name, name, sizeof(p->name));
	p->picked = names_has(&c->picked, name);
	p->download = p->installed = -1;
	/* `via` waits in needed_by[0] for needs_fill(), which keeps it only
	 * when the recipes name no pick that needs the package. */
	if (via && strcmp(via, name)) {
		p->needed_by = kb_calloc(2, sizeof(char *));
		p->needed_by[0] = kb_strdup(via);
	}
	return p;
}

static void needed_add(KiResPkg *p, const char *by)
{
	for (int i = 0; i < p->nneeded; i++)
		if (!strcmp(p->needed_by[i], by))
			return;
	p->needed_by = kb_realloc(p->needed_by, (size_t)(p->nneeded + 2) *
							sizeof(char *));
	p->needed_by[p->nneeded++] = kb_strdup(by);
	p->needed_by[p->nneeded] = NULL;
}

/* One run's output into the set: each `<pkg> prebuilt <file> <bytes>` line,
 * the version and installed size from the index. A run that listed nothing
 * and did not exit 0 is a refusal, its reason the last `kdos update:` line
 * (a note comes before a refusal), or its last line. */
static void run_merge(Ctx *c, const char *name, const Run *run,
		      const IxRow *ix, int nix)
{
	KiResolution *r = c->r;
	char why[256] = "", last[256] = "";
	int listed = 0;
	char *text = kb_strdup(run->out.n ? run->out.p : "");

	for (char *l = text, *nl; l; l = nl ? nl + 1 : NULL) {
		char pkg[64], route[16], file[256], extra;
		long long bytes;

		nl = strchr(l, '\n');
		if (nl)
			*nl = 0;
		if (!*l)
			continue;
		if (sscanf(l, "%63s %15s %255s %lld %c", pkg, route, file,
			   &bytes, &extra) == 4 &&
		    !strcmp(route, "prebuilt") && ki_port_name_ok(pkg) &&
		    bytes >= 0) {
			KiResPkg *p = pkg_add(c, pkg, name);

			p->download = bytes;
			for (int i = 0; i < nix; i++)
				if (!strcmp(ix[i].file, file)) {
					kb_strlcpy(p->version, ix[i].version,
						   sizeof(p->version));
					p->installed = ix[i].isize;
					break;
				}
			listed++;
			continue;
		}
		if (!strncmp(l, "kdos update: ", 13))
			kb_strlcpy(why, l + 13, sizeof(why));
		kb_strlcpy(last, l, sizeof(last));
	}
	free(text);
	if (listed || run->status == 0)
		return;
	r->refused = kb_realloc(r->refused, (size_t)(r->nrefused + 1) *
						    sizeof(*r->refused));
	kb_strlcpy(r->refused[r->nrefused].name, name,
		   sizeof(r->refused[0].name));
	if (run->status < 0)
		kb_strlcpy(why, "kdos could not be started", sizeof(why));
	else if (!why[0] && last[0])
		kb_strlcpy(why, last, sizeof(why));
	else if (!why[0])
		snprintf(why, sizeof(why), "kdos update install exited %d",
			 run->status);
	kb_strlcpy(r->refused[r->nrefused++].why, why,
		   sizeof(r->refused[0].why));
}

/* The recipes' closure of `name` into the set, what a package needs before
 * it: past what the live root holds, and past a ports/buildonly port it
 * does not name itself, as a prebuilt install passes them. */
static void recipe_closure(Ctx *c, const char *name, const char *via)
{
	Rec *rec = rec_get(c, name);

	if (rec->walk == c->walk || !rec->found || ki_port_installed(name))
		return;
	rec->walk = c->walk;
	for (char **d = rec->deps; d && *d; d++)
		if (!in_strv(c->buildonly, *d))
			recipe_closure(c, *d, via);
	kb_strlcpy(pkg_add(c, name, via)->version, rec->version,
		   sizeof(c->r->pkg[0].version));
}

/*
 * 1 when the release's solver follows `name`'s edge to `dep`, as update.c's
 * runtime_walk() does for a prebuilt install: always, unless `dep` is a
 * ports/buildonly port; then only where `name`'s whole-package stanza names
 * `dep` on its `N:` line, or carries no `N:` line (an unmeasured package
 * keeps every edge), or there is no stanza. With no index the recipes stand
 * in for the solver, and recipe_closure() follows no such edge.
 */
static int edge_followed(const Ctx *c, const char *name, const char *dep)
{
	if (!in_strv(c->buildonly, dep))
		return 1;
	if (!c->r->from_index)
		return 0;
	for (int i = 0; i < c->nix; i++) {
		const IxRow *st = &c->ix[i];
		char v[sizeof(st->needs_bo)];

		if (st->delta || strcmp(st->name, name))
			continue;
		if (!st->measured)
			return 1;
		kb_strlcpy(v, st->needs_bo, sizeof(v));
		for (char *save = NULL, *w = strtok_r(v, " \t", &save); w;
		     w = strtok_r(NULL, " \t", &save))
			if (!strcmp(w, dep))
				return 1;
		return 0;
	}
	return 1;
}

/* `from`'s needs, over the edges the solver follows (edge_followed()) up to
 * what the live root holds: each package of the set the walk meets is
 * needed by `by`. A pick credited with a package its install does not bring
 * would be locked in a front end by a reason that is not true. */
static void needs_walk(Ctx *c, const char *from, const char *by)
{
	Rec *rec = rec_get(c, from);
	KiResPkg *p;

	if (rec->walk == c->walk || !rec->found)
		return;
	rec->walk = c->walk;
	if (strcmp(from, by)) {
		if (ki_port_installed(from))
			return;
		if ((p = pkg_find(c->r, from)))
			needed_add(p, by);
	}
	for (char **d = rec->deps; d && *d; d++)
		if (edge_followed(c, from, *d))
			needs_walk(c, *d, by);
}

/*
 * needed_by: every pick in `anc` the solver did not refuse whose closure,
 * over the edges needs_walk() follows, holds the package.
 * A package no such walk meets (the recipes and the index disagree about
 * what reaches it) is needed by the pick whose run listed it, kept by
 * pkg_add() in its needed_by[0]; a pick itself needs nothing to come.
 */
static void needs_fill(Ctx *c, const Names *anc)
{
	KiResolution *r = c->r;
	char **via = kb_calloc((size_t)r->npkg + 1, sizeof(*via));

	for (int i = 0; i < r->npkg; i++) {
		via[i] = r->pkg[i].needed_by ? r->pkg[i].needed_by[0] : NULL;
		free(r->pkg[i].needed_by);
		r->pkg[i].needed_by = NULL;
	}
	for (int i = 0; i < anc->n; i++) {
		int refused = 0;

		for (int k = 0; k < r->nrefused && !refused; k++)
			refused = !strcmp(r->refused[k].name, anc->v[i]);
		if (refused)
			continue;
		c->walk++;
		needs_walk(c, anc->v[i], anc->v[i]);
	}
	for (int i = 0; i < r->npkg; i++) {
		if (!r->pkg[i].nneeded && !r->pkg[i].picked && via[i])
			needed_add(&r->pkg[i], via[i]);
		free(via[i]);
	}
	free(via);
}

/* ── the room ──────────────────────────────────────────────────────────── */

/* What the target's root keeps free after the system, before the picks: the
 * one root's (ki_root_free_bytes()), or on the A/B layout the slot less the
 * system, the box store being on the home volume. -1 with no root chosen. */
static long long root_base(void)
{
	long long f;
	unsigned long long slot, sys;

	if (!disk_by_path(cfg.disk))
		return -1;
	f = ki_root_free_bytes();
	if (f >= 0 || cfg.plan != PLAN_WIPE || !cfg.lvm || !ki_ab())
		return f;
	slot = ki_slot_mb() << 20;
	sys = (ki_sys.payload_kb - ki_sys.appbox_kb) * 1024;
	return slot > sys ? (long long)(slot - sys) : 0;
}

/* ── the resolution ────────────────────────────────────────────────────── */

static const char *cache_dir(void)
{
	const char *e = getenv("KDOS_UPDATE_CACHE");

	return e && *e ? e : KI_RESOLVE_CACHE;
}

/* `kdos update`'s cache and its state beside it, for every `kdos` this
 * process starts, so a fetch's state, its lock and its update document go
 * nowhere else. */
static void cache_env(const char *cache)
{
	char state[4096];

	snprintf(state, sizeof(state), "%s/update.state", cache);
	setenv("KDOS_UPDATE_CACHE", cache, 1);
	setenv("KDOS_UPDATE_STATE", state, 1);
}

static int have_index(const char *cache)
{
	char *p = kb_path_join(cache, "PACKAGES");
	int yes = access(p, R_OK) == 0;

	free(p);
	return yes;
}

/* The release's index into the cache, as the Packs step takes it: root's
 * alone, since `kdos update fetch` writes as root, and only when the Packs
 * step could fetch it too. What it prints goes to standard error, which a
 * dump keeps free for that; standard output is the dump's. */
static void fetch_index(const char *cache)
{
	Run run;

	if (geteuid() != 0 || !ki_packs_reachable())
		return;
	kb_mkdir_p(cache);
	memset(&run, 0, sizeof(run));
	run.argv[0] = "kdos";
	run.argv[1] = "update";
	run.argv[2] = "fetch";
	run.argv[3] = "--binhost-only";
	runs_all(&run, 1, ki_fetch_timeout_s);
	if (run.out.n)
		fwrite(run.out.p, 1, run.out.n, stderr);
	kb_buf_free(&run.out);
}

/*
 * The fetch in a grandchild of its own session, so neither the probe nor
 * the front end that reads the probe's output waits for it: its standard
 * streams are /dev/null, every other descriptor closed, and its outcome is
 * update.state's `binhost` line. Its umask is 022, so the session's user
 * reads the index root writes. PACKAGES is the last file a fetch renames
 * into the cache, so a dump that finds it finds the files it is verified
 * by.
 */
void ki_resolve_prefetch(void)
{
	const char *cache = cache_dir();
	pid_t pid;
	int st;

	if (geteuid() != 0 || have_index(cache))
		return;
	ki_binhost_probe();
	if (!ki_packs_reachable())
		return;
	fflush(NULL);
	pid = fork();
	if (pid < 0)
		return;
	if (pid == 0) {
		int nul;

		if (setsid() < 0 || fork() != 0)
			_exit(0);
		nul = open("/dev/null", O_RDWR);
		if (nul < 0)
			_exit(0);
		dup2(nul, 0);
		dup2(nul, 1);
		dup2(nul, 2);
		for (int fd = 3; fd < 1024; fd++)
			close(fd);
		umask(022);
		kb_child_reset_signals();
		cache_env(cache);
		fetch_index(cache);
		_exit(0);
	}
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
}

long long ki_index_size(const char *name)
{
	static IxRow *ix;
	static int nix, read_once;

	if (!read_once) {
		const char *cache = cache_dir();

		read_once = 1;
		if (have_index(cache))
			ix = index_rows(cache, &nix);
	}
	for (int i = 0; i < nix; i++)
		if (!ix[i].delta && !strcmp(ix[i].name, name))
			return ix[i].isize;
	return -1;
}

static long long sum(const KiResolution *r, int installed_size)
{
	long long t = 0;

	for (int i = 0; i < r->npkg; i++) {
		long long v = installed_size ? r->pkg[i].installed
					     : r->pkg[i].download;
		if (v < 0)
			return -1;
		t += v;
	}
	return t;
}

void ki_resolve(KiResolution *r)
{
	Ctx c;
	Names run = { 0 }, anc = { 0 };
	const char *cache = cache_dir();

	memset(r, 0, sizeof(*r));
	memset(&c, 0, sizeof(c));
	c.r = r;
	ki_tree_dir(c.dir, sizeof(c.dir));
	c.shelves = ki_tree_shelves(c.dir);
	c.buildonly = words_load(c.dir, "buildonly");

	/* What runs: each chosen group's named ports, then each port picked
	 * alone that no chosen group holds. What is picked: those, and the
	 * groups' members. What needs: the members and the single picks,
	 * never a meta port a group names for them. */
	for (int i = 0; i < ki_nnative; i++) {
		if (!ki_native[i].chosen)
			continue;
		for (int k = 0; k < ki_native[i].nnamed; k++) {
			names_add(&run, ki_native[i].named[k]);
			names_add(&c.picked, ki_native[i].named[k]);
		}
		for (int k = 0; k < ki_native[i].nmembers; k++) {
			names_add(&c.picked, ki_native[i].members[k].name);
			names_add(&anc, ki_native[i].members[k].name);
		}
	}
	for (int i = 0; i < ki_ports_chosen(); i++) {
		if (!ki_port_in_chosen_group(ki_port_pick(i)))
			names_add(&run, ki_port_pick(i));
		names_add(&c.picked, ki_port_pick(i));
		names_add(&anc, ki_port_pick(i));
	}

	cache_env(cache);
	if (run.n && !have_index(cache))
		fetch_index(cache);
	r->from_index = have_index(cache);

	if (run.n && r->from_index) {
		Run *rs = kb_calloc((size_t)run.n, sizeof(*rs));

		c.ix = index_rows(cache, &c.nix);

		for (int i = 0; i < run.n; i++) {
			rs[i].argv[0] = "kdos";
			rs[i].argv[1] = "update";
			rs[i].argv[2] = "install";
			rs[i].argv[3] = "--dry-run";
			rs[i].argv[4] = "--prebuilt";
			rs[i].argv[5] = run.v[i];
		}
		runs_all(rs, run.n, 0);
		for (int i = 0; i < run.n; i++) {
			run_merge(&c, run.v[i], &rs[i], c.ix, c.nix);
			kb_buf_free(&rs[i].out);
		}
		free(rs);
	} else {
		c.walk++;
		for (int i = 0; i < run.n; i++)
			recipe_closure(&c, run.v[i], run.v[i]);
	}
	needs_fill(&c, &anc);

	r->download = sum(r, 0);
	r->installed = sum(r, 1);
	r->free_after = root_base();
	r->free_known = r->free_after >= 0 && r->download >= 0 &&
			r->installed >= 0;
	if (r->free_known)
		r->free_after -= r->download + r->installed;

	for (int i = 0; i < c.nrec; i++) {
		kb_strv_free(c.rec[i]->deps);
		free(c.rec[i]);
	}
	free(c.rec);
	free(c.ix);
	kb_strv_free(c.shelves);
	kb_strv_free(c.buildonly);
	free(c.picked.v);
	free(run.v);
	free(anc.v);
}

void ki_resolution_free(KiResolution *r)
{
	for (int i = 0; i < r->npkg; i++) {
		for (int k = 0; k < r->pkg[i].nneeded; k++)
			free(r->pkg[i].needed_by[k]);
		free(r->pkg[i].needed_by);
	}
	free(r->pkg);
	free(r->refused);
	memset(r, 0, sizeof(*r));
}
