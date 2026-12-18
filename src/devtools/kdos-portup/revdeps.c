/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-portup — the installed consumers of a library, for --revdeps
 *
 * Read from a package database's run-time needs records
 * (`<db>/.needs/<name>`, kpkg.h) and resolved exactly as `kpkg needs
 * --resolve` resolves them: each `so` edge through kp_needs_where to the
 * paths on the root that would provide it, and each path to the package
 * that claims it. A second reading of the same files would be a second
 * answer to "who links this", and the two would drift.
 * ---------------------------------
 */

#include <stdlib.h>
#include <string.h>

#include "kbase.h"
#include "kpkg.h"
#include "portup.h"

typedef struct {
	const char *edge;	/* `so <soname>`, into a record's copy   */
	const char *cons;	/* the package whose record names it     */
	char *prov;		/* the package that provides it, or NULL */
} Link;

struct PuRevdeps {
	char db[1024];
	char **recs;		/* every record read, kept for `edge`    */
	int nrecs;
	Link *l;
	int n;
	int installed;
	int unmeasured;
};

static int by_edge(const void *a, const void *b)
{
	return strcmp(((const Link *)a)->edge, ((const Link *)b)->edge);
}

static int by_prov(const void *a, const void *b)
{
	const Link *x = a, *y = b;
	int c = strcmp(x->prov ? x->prov : "", y->prov ? y->prov : "");
	if (c)
		return c;
	c = strcmp(x->cons, y->cons);
	return c ? c : strcmp(x->edge, y->edge);
}

PuRevdeps *pu_revdeps_load(const KpConf *c)
{
	char *db = kp_db_dir(c);
	if (!kb_is_dir(db)) {
		free(db);
		return NULL;
	}
	PuRevdeps *rd = kb_calloc(1, sizeof(*rd));
	kb_strlcpy(rd->db, db, sizeof(rd->db));

	int count = 0;
	char **names = kb_listdir(db, &count);
	free(db);
	rd->recs = kb_calloc(2 * (size_t)count + 1, sizeof(*rd->recs));
	int cap = 0;
	for (int i = 0; i < count; i++) {
		if (names[i][0] == '.')
			continue;
		rd->installed++;
		char *rec = kp_installed_needs(c, names[i], NULL);
		if (!rec) {
			/* Absent is "installed before needs were recorded",
			 * never "needs nothing": counted apart, so a zero
			 * beside it is read as a floor. */
			rd->unmeasured++;
			continue;
		}
		rd->recs[rd->nrecs++] = rec;
		char *cons = NULL;
		for (char *line = rec, *nl; line && *line; line = nl) {
			nl = strchr(line, '\n');
			if (nl)
				*nl++ = 0;
			if (strncmp(line, "so ", 3))
				continue;
			if (!cons)
				cons = kb_strdup(names[i]);
			if (rd->n == cap) {
				cap = cap ? cap * 2 : 4096;
				Link *nlk = kb_calloc((size_t)cap, sizeof(*nlk));
				if (rd->n)
					memcpy(nlk, rd->l, (size_t)rd->n * sizeof(*nlk));
				free(rd->l);
				rd->l = nlk;
			}
			rd->l[rd->n].edge = line;
			rd->l[rd->n].cons = cons;
			rd->n++;
		}
		if (cons) {
			/* Kept with the records, freed with them. */
			rd->recs[rd->nrecs++] = cons;
		}
	}
	kb_strv_free(names);

	/* One kp_needs_where per distinct edge, and one ownership table over
	 * every path any of them named, as `kpkg needs --resolve` builds it. */
	if (rd->n)
		qsort(rd->l, (size_t)rd->n, sizeof(*rd->l), by_edge);
	int ndist = 0;
	for (int i = 0; i < rd->n; i++)
		ndist += !i || strcmp(rd->l[i].edge, rd->l[i - 1].edge);
	char ***where = kb_calloc((size_t)ndist + 1, sizeof(*where));
	int nask = 0;
	for (int i = 0, d = -1; i < rd->n; i++) {
		if (i && !strcmp(rd->l[i].edge, rd->l[i - 1].edge))
			continue;
		where[++d] = kp_needs_where(c, rd->l[i].edge, NULL);
		for (char **w = where[d]; *w; w++)
			nask++;
	}
	char **ask = kb_calloc((size_t)nask + 1, sizeof(*ask));
	int k = 0;
	for (int d = 0; d < ndist; d++)
		for (char **w = where[d]; *w; w++)
			ask[k++] = *w;
	KpOwned *owned = kp_owned_load_some(c, ask, k);
	for (int i = 0, d = -1; i < rd->n; i++) {
		if (!i || strcmp(rd->l[i].edge, rd->l[i - 1].edge))
			d++;
		const char *who = NULL;
		for (char **w = where[d]; *w && !who; w++)
			who = kp_owned_owner(owned, *w);
		rd->l[i].prov = who ? kb_strdup(who) : NULL;
	}
	kp_owned_free(owned);
	free(ask);
	for (int d = 0; d < ndist; d++)
		kb_strv_free(where[d]);
	free(where);

	if (rd->n)
		qsort(rd->l, (size_t)rd->n, sizeof(*rd->l), by_prov);
	return rd;
}

int pu_revdeps_of(const PuRevdeps *rd, const char *pkg, KbBuf *sonames)
{
	char *entry = kb_path_join(rd->db, pkg);
	char *man = kb_read_all(entry, NULL);
	free(entry);
	if (!man)
		return -1;
	free(man);

	int lo = 0, hi = rd->n;
	while (lo < hi) {
		int mid = lo + (hi - lo) / 2;
		const char *p = rd->l[mid].prov ? rd->l[mid].prov : "";
		if (strcmp(p, pkg) < 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	int count = 0;
	const char *last = NULL;
	Link *seen = kb_calloc((size_t)(rd->n - lo) + 1, sizeof(*seen));
	int nseen = 0;
	for (int i = lo; i < rd->n && rd->l[i].prov &&
	     !strcmp(rd->l[i].prov, pkg); i++) {
		if (!strcmp(rd->l[i].cons, pkg))
			continue;
		if (!last || strcmp(last, rd->l[i].cons)) {
			count++;
			last = rd->l[i].cons;
		}
		seen[nseen++] = rd->l[i];
	}
	if (sonames && nseen) {
		qsort(seen, (size_t)nseen, sizeof(*seen), by_edge);
		for (int i = 0; i < nseen; i++) {
			if (i && !strcmp(seen[i].edge, seen[i - 1].edge))
				continue;
			if (sonames->n)
				kb_buf_str(sonames, " ");
			kb_buf_str(sonames, seen[i].edge + 3);
		}
	}
	free(seen);
	return count;
}

const char *pu_revdeps_db(const PuRevdeps *rd)
{
	return rd->db;
}

int pu_revdeps_unmeasured(const PuRevdeps *rd)
{
	return rd->unmeasured;
}

int pu_revdeps_installed(const PuRevdeps *rd)
{
	return rd->installed;
}

void pu_revdeps_free(PuRevdeps *rd)
{
	if (!rd)
		return;
	for (int i = 0; i < rd->n; i++)
		free(rd->l[i].prov);
	free(rd->l);
	for (int i = 0; i < rd->nrecs; i++)
		free(rd->recs[i]);
	free(rd->recs);
	free(rd);
}
