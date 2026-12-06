/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos search — every installable thing on this machine, by word
 * ---------------------------------
 *
 *     $ kdos search image editor
 *     PORTS                      sudo kdos update install <port>
 *       gimp               3.2.6      installed GNU Image Manipulation Program
 *     BOXED APPLICATIONS         kdos app install <id>
 *       app.krita          Graphics   available Digital painting
 *
 * THREE PLACES HOLD WHAT A PERSON CAN INSTALL, and each answers a different
 * command: a port (`kdos update install`), a group of ports (the same
 * command, by the group's id) and a boxed application or app group
 * (`kdos app install`). A search that looked in one would send a person
 * guessing at the other two, so this reads all three and prints each under
 * its own heading with the command that installs it.
 *
 * NOTHING HERE TOUCHES A NETWORK. The ports are the recipes of the tree
 * already at /ports (kpkg.conf's first repository, and $PORT_REPO the way
 * kpkg reads it), the groups are that tree's `groups` file, read by update.c's
 * own reader, and the boxed rows are what `kdos-appbox catalogue` prints from
 * the catalogue on this machine. A section with nothing to read is said to
 * be missing rather than silently empty, because "no port matches" and "there
 * is no tree to search" are different answers.
 *
 * EVERY WORD MUST MATCH, case-insensitively, somewhere in a row's name or
 * description, so a second word narrows. Ports are ranked so the one a person
 * most likely meant comes first: the exact name, then a name starting with
 * the first word, then a name containing a word, then a description alone.
 *
 * Exit status: 0 when anything matched, 1 when nothing did, 2 on bad usage.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "kbase.h"
#include "kpkg.h"
#include "kdos-tools.h"

#define SEARCH_WORDS 16

enum { S_PORTS = 1, S_GROUPS = 2, S_APPS = 4, S_ALL = 7 };

typedef struct {
	char *name, *version, *desc;
	int rank, installed;
} Hit;

static const char *const *g_words;
static int g_nwords;

/* Every word, case-insensitively, somewhere in one of the fields. */
static int matches(const char *const *field, int nfield)
{
	for (int w = 0; w < g_nwords; w++) {
		int found = 0;

		for (int f = 0; f < nfield && !found; f++)
			found = field[f] && strcasestr(field[f], g_words[w]);
		if (!found)
			return 0;
	}
	return 1;
}

/* 0 the exact name, 1 a name that starts with the first word, 2 a name
 * holding any word, 3 a match in the description alone. */
static int rank_of(const char *name)
{
	size_t l0 = strlen(g_words[0]);

	if (g_nwords == 1 && !strcasecmp(name, g_words[0]))
		return 0;
	if (!strncasecmp(name, g_words[0], l0))
		return 1;
	for (int w = 0; w < g_nwords; w++)
		if (strcasestr(name, g_words[w]))
			return 2;
	return 3;
}

static int hit_cmp(const void *a, const void *b)
{
	const Hit *x = a, *y = b;

	if (x->rank != y->rank)
		return x->rank - y->rank;
	return strcmp(x->name, y->name);
}

/* ── ports ─────────────────────────────────────────────────────────────── */

static int search_ports(const KpConf *c)
{
	char err[1600];
	int n = 0, nhit = 0;
	char **names;
	Hit *hits;

	if (c->nrepos < 1 || !kb_is_dir(c->repos[0])) {
		printf("PORTS\n  no ports tree at %s — `kdos update fetch` "
		       "installs one\n", c->nrepos ? c->repos[0] : "/ports");
		return 0;
	}
	names = kp_ports_scan(c, &n, err, sizeof(err));
	if (!names) {
		printf("PORTS\n  the ports tree cannot be read: %s\n", err);
		return 0;
	}
	hits = kb_calloc((size_t)n + 1, sizeof(*hits));
	for (int i = 0; i < n; i++) {
		char desc[512] = "", ver[64] = "", iver[64], irel[32];
		char *dir = NULL;
		const char *field[2];

		if (kp_port_find(c, names[i], &dir, NULL, 0) != 1)
			continue;
		kp_description(dir, desc, sizeof(desc));
		field[0] = names[i];
		field[1] = desc;
		if (matches(field, 2)) {
			kp_recipe_key(dir, "version", ver, sizeof(ver));
			hits[nhit].name = names[i];
			hits[nhit].version = kb_strdup(ver);
			hits[nhit].desc = kb_strdup(desc);
			hits[nhit].rank = rank_of(names[i]);
			hits[nhit].installed =
				kp_installed_version(c, names[i], iver,
						     sizeof(iver), irel,
						     sizeof(irel)) == 0;
			nhit++;
		}
		free(dir);
	}
	qsort(hits, (size_t)nhit, sizeof(*hits), hit_cmp);
	if (nhit) {
		printf("PORTS                      sudo kdos update install "
		       "<port>\n");
		for (int i = 0; i < nhit; i++) {
			printf("  %-18s %-10s %-9s %s\n", hits[i].name,
			       hits[i].version, hits[i].installed
				       ? "installed" : "available",
			       hits[i].desc);
			free(hits[i].version);
			free(hits[i].desc);
		}
	}
	free(hits);
	kb_strv_free(names);
	return nhit;
}

/* ── groups of ports ───────────────────────────────────────────────────── */

static int search_groups(const KpConf *c)
{
	char root[512];
	KdtGroup *g = NULL;
	int ng, nhit = 0;

	char file[600];

	kb_strlcpy(root, c->nrepos > 0 ? c->repos[0] : "/ports/core",
		   sizeof(root));
	char *slash = strrchr(root, '/');
	if (slash && slash != root)
		*slash = 0;
	snprintf(file, sizeof(file), "%s/groups", root);
	if (!kb_path_exists(file)) {
		printf("GROUPS OF PORTS\n  no groups file at %s — `kdos update "
		       "fetch` installs the tree that holds it\n", file);
		return 0;
	}
	ng = kdt_groups_read(root, &g);
	for (int i = 0; i < ng; i++) {
		const char *field[2] = { g[i].id, g[i].title };

		if (!matches(field, 2))
			continue;
		if (!nhit++)
			printf("GROUPS OF PORTS            sudo kdos update "
			       "install <group>\n");
		printf("  %-18s %s (%d port%s)\n", g[i].id, g[i].title,
		       g[i].n, g[i].n == 1 ? "" : "s");
	}
	kdt_groups_free(g, ng);
	return nhit;
}

/* ── the boxed catalogue ───────────────────────────────────────────────── */

/* What `kdos-appbox catalogue [arg]` prints, or NULL when there is no
 * kdos-appbox or no catalogue. */
static char *catalogue(const char *arg)
{
	KbArgv a = {0};
	KbBuf out = {0};

	kb_argv_add(&a, "kdos-appbox");
	kb_argv_add(&a, "catalogue");
	if (arg)
		kb_argv_add(&a, arg);
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0 || !out.p) {
		kb_buf_free(&out);
		return NULL;
	}
	return out.p;
}

/* Splits a tab-separated row into at most `max` fields; returns how many. */
static int split_tabs(char *line, char **f, int max)
{
	int n = 0;

	f[n++] = line;
	for (char *p = line; *p && n < max; p++)
		if (*p == '\t') {
			*p = 0;
			f[n++] = p + 1;
		}
	return n;
}

/*
 * The rows are `id name category bytes parent state tagline`, and the
 * groups `id description members`: the formats `kdos app` reads.
 */
static int search_apps(void)
{
	char *rows = catalogue(NULL), *groups, *line, *save;
	int nhit = 0, ngrp = 0;

	if (!rows) {
		printf("BOXED APPLICATIONS\n  no catalogue on this machine — "
		       "`kdos-appbox catalogue` read none\n");
		return 0;
	}
	for (line = strtok_r(rows, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[7];

		if (split_tabs(line, f, 7) < 7)
			continue;
		const char *field[4] = { f[0], f[1], f[2], f[6] };
		if (!matches(field, 4))
			continue;
		if (!nhit++)
			printf("BOXED APPLICATIONS         kdos app install "
			       "<id>\n");
		printf("  %-18s %-10s %-9s %s\n", f[0], f[2], f[5], f[6]);
	}
	free(rows);
	groups = catalogue("--groups");
	for (line = groups ? strtok_r(groups, "\n", &save) : NULL; line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[3];

		if (split_tabs(line, f, 3) < 3)
			continue;
		const char *field[2] = { f[0], f[1] };
		if (!matches(field, 2))
			continue;
		if (!ngrp++)
			printf("GROUPS OF APPLICATIONS     kdos app install "
			       "<group>\n");
		printf("  %-18s %s: %s\n", f[0], f[1], f[2]);
	}
	free(groups);
	return nhit + ngrp;
}

/* ── the verb ──────────────────────────────────────────────────────────── */

static int usage(FILE *o, int rc)
{
	fputs("usage: kdos search [--ports | --groups | --apps] [--] <word>...\n"
	      "  the ports, groups of ports, boxed applications and their\n"
	      "  groups whose name or description holds every word; read\n"
	      "  from this machine, never from a network\n", o);
	return rc;
}

int kdt_search_main(int argc, char **argv)
{
	const char *words[SEARCH_WORDS];
	int only = 0, nw = 0, found = 0, opts = 1;
	KpConf c;

	for (int i = 0; i < argc; i++) {
		const char *w = argv[i];

		if (opts && w[0] == '-' && w[1]) {
			if (!strcmp(w, "--"))
				opts = 0;
			else if (!strcmp(w, "-h") || !strcmp(w, "--help"))
				return usage(stdout, 0);
			else if (!strcmp(w, "--ports"))
				only |= S_PORTS;
			else if (!strcmp(w, "--groups"))
				only |= S_GROUPS;
			else if (!strcmp(w, "--apps"))
				only |= S_APPS;
			else {
				fprintf(stderr, "kdos search: unknown option "
						"'%s' — try: kdos search "
						"--help\n", w);
				return 2;
			}
			continue;
		}
		if (!w[0])
			continue;
		if (nw == SEARCH_WORDS) {
			fprintf(stderr, "kdos search: at most %d words\n",
				SEARCH_WORDS);
			return 2;
		}
		words[nw++] = w;
	}
	if (!nw)
		return usage(stderr, 2);
	if (!only)
		only = S_ALL;
	g_words = words;
	g_nwords = nw;

	kp_conf_load(&c);
	if (only & S_PORTS)
		found += search_ports(&c);
	if (only & S_GROUPS)
		found += search_groups(&c);
	if (only & S_APPS)
		found += search_apps();
	if (!found) {
		printf("nothing matches");
		for (int i = 0; i < nw; i++)
			printf(" '%s'", words[i]);
		printf("\n");
		return 1;
	}
	return 0;
}
