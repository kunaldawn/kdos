/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   keyrec — what a toggle changed, so its `off` can put it back
 *
 * `kdos phosphor` and `kdos season` each keep one of these under
 * $XDG_CONFIG_HOME/kdos/: their own settings and state, and the raw value of
 * every KConfig key they are about to change AS THE PERSON'S OWN FILE HAD IT
 * — never the cascaded value — under [Saved], or the key's name under
 * [Unset] when the file had none. Putting a key back writes that raw value
 * through kwriteconfig6, so a file KConfig last wrote comes back byte for
 * byte, and deletes an [Unset] key. Restoring the cascaded value instead
 * would leave a copy of /etc/xdg's choice in the person's file, where it
 * would outrank every later change to the machine's default.
 *
 * A key is named file/group/key: the file runs to the first `/` and the key
 * from the last, and the group is what is between, so a nested group's `][`
 * survives.
 * ---------------------------------
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kdos-tools.h"

void kdt_rec_free(KdtRec *s)
{
	for (int i = 0; i < s->n; i++) {
		free(s->r[i].sec);
		free(s->r[i].key);
		free(s->r[i].val);
	}
	free(s->r);
	free(s->path);
	memset(s, 0, sizeof(*s));
}

KdtRecRow *kdt_rec_find(KdtRec *s, const char *sec, const char *key)
{
	for (int i = 0; i < s->n; i++)
		if (!strcmp(s->r[i].sec, sec) && !strcmp(s->r[i].key, key))
			return &s->r[i];
	return NULL;
}

const char *kdt_rec_get(KdtRec *s, const char *sec, const char *key)
{
	KdtRecRow *r = kdt_rec_find(s, sec, key);

	return r ? r->val : NULL;
}

void kdt_rec_set(KdtRec *s, const char *sec, const char *key,
		 const char *val)
{
	KdtRecRow *r = kdt_rec_find(s, sec, key);

	if (r) {
		free(r->val);
		r->val = kb_strdup(val);
		return;
	}
	if (s->n == s->cap) {
		s->cap = s->cap ? s->cap * 2 : 16;
		s->r = kb_realloc(s->r, (size_t)s->cap * sizeof(*s->r));
	}
	s->r[s->n].sec = kb_strdup(sec);
	s->r[s->n].key = kb_strdup(key);
	s->r[s->n].val = kb_strdup(val);
	s->n++;
}

void kdt_rec_del(KdtRec *s, const char *sec, const char *key)
{
	for (int i = 0; i < s->n; i++) {
		if (strcmp(s->r[i].sec, sec) ||
		    (key && strcmp(s->r[i].key, key)))
			continue;
		free(s->r[i].sec);
		free(s->r[i].key);
		free(s->r[i].val);
		s->r[i] = s->r[--s->n];
		i--;
	}
}

/* The file is ours and written whole; a value is stored exactly as the line
 * held it, so a saved raw KConfig value round-trips untouched. Keys hold a
 * `/` and a group may hold `][`, so a key runs to the first `=`. */
void kdt_rec_load(KdtRec *s, const char *rel, const char *const *order)
{
	char *data;
	char sec[128] = "";

	s->path = kdt_cfg_home(rel);
	s->order = order;
	data = kb_read_all(s->path, NULL);
	for (char *line = data, *next; line && *line; line = next) {
		char *nl = strchr(line, '\n'), *eq;

		next = nl ? nl + 1 : NULL;
		if (nl)
			*nl = '\0';
		if (line[0] == '[') {
			char *end = strrchr(line, ']');

			if (end && end > line + 1) {
				*end = '\0';
				kb_strlcpy(sec, line + 1, sizeof(sec));
			}
			continue;
		}
		if (!*sec || line[0] == '#' || !(eq = strchr(line, '=')))
			continue;
		*eq = '\0';
		kdt_rec_set(s, sec, line, eq + 1);
	}
	free(data);
}

/* The sections in `order`, each written only when it holds a row; a row in
 * a section the order does not name is not written. */
int kdt_rec_save(KdtRec *s)
{
	KbBuf b = { 0 };
	int rc;

	for (int o = 0; s->order[o]; o++) {
		int head = 0;

		for (int i = 0; i < s->n; i++) {
			if (strcmp(s->r[i].sec, s->order[o]))
				continue;
			if (!head) {
				kb_buf_printf(&b, "%s[%s]\n", b.n ? "\n" : "",
					      s->order[o]);
				head = 1;
			}
			kb_buf_printf(&b, "%s=%s\n", s->r[i].key, s->r[i].val);
		}
	}
	kdt_mkparent(s->path);
	rc = kb_write_file_atomic(s->path, b.n ? b.p : "");
	kb_buf_free(&b);
	return rc;
}

/* ── saving and putting back one key ───────────────────────────────────── */

static void spec(char *out, size_t n, const char *file, const char *group,
		 const char *key)
{
	snprintf(out, n, "%s/%s/%s", file, group, key);
}

/* Record what the person's own file holds for this key, once: a key already
 * recorded keeps the value from before the FIRST change, which is the one
 * `off` must put back. */
void kdt_rec_save_key(KdtRec *s, const char *file, const char *group,
		      const char *key)
{
	char id[256], *path, *raw;

	spec(id, sizeof(id), file, group, key);
	if (kdt_rec_find(s, "Saved", id) || kdt_rec_find(s, "Unset", id))
		return;
	path = kdt_cfg_home(file);
	raw = kdt_kcfg_get_raw(path, group, key);
	if (raw)
		kdt_rec_set(s, "Saved", id, raw);
	else
		kdt_rec_set(s, "Unset", id, "true");
	free(raw);
	free(path);
}

/* Put one recorded key back. */
static int restore_key(KdtRec *s, const char *id)
{
	const char *a = strchr(id, '/'), *z = strrchr(id, '/');
	char file[64], group[160], key[96];
	const char *raw = kdt_rec_get(s, "Saved", id);
	int rc;

	if (!a || a == z || (size_t)(a - id) >= sizeof(file) ||
	    (size_t)(z - a - 1) >= sizeof(group) ||
	    strlen(z + 1) >= sizeof(key))
		return -1;
	memcpy(file, id, (size_t)(a - id));
	file[a - id] = '\0';
	memcpy(group, a + 1, (size_t)(z - a - 1));
	group[z - a - 1] = '\0';
	kb_strlcpy(key, z + 1, sizeof(key));

	if (raw) {
		char *v = kdt_kcfg_unescape(raw);

		rc = kdt_kcfg_set(file, group, key, v,
				  !strcmp(file, "kdeglobals"));
		free(v);
	} else {
		rc = kdt_kcfg_set(file, group, key, NULL,
				  !strcmp(file, "kdeglobals"));
	}
	return rc;
}

int kdt_rec_restore(KdtRec *s, const char *prefix, int forget)
{
	int rc = 0;
	char **ids = NULL;
	int n = 0;

	for (int i = 0; i < s->n; i++)
		if ((!strcmp(s->r[i].sec, "Saved") ||
		     !strcmp(s->r[i].sec, "Unset")) &&
		    !strncmp(s->r[i].key, prefix, strlen(prefix))) {
			ids = kb_realloc(ids, (size_t)(n + 1) * sizeof(*ids));
			ids[n++] = kb_strdup(s->r[i].key);
		}
	for (int i = 0; i < n; i++) {
		if (restore_key(s, ids[i]) != 0)
			rc = -1;
		if (forget) {
			kdt_rec_del(s, "Saved", ids[i]);
			kdt_rec_del(s, "Unset", ids[i]);
		}
		free(ids[i]);
	}
	free(ids);
	return rc;
}

void kdt_rec_forget(KdtRec *s, const char *prefix)
{
	for (int i = 0; i < s->n; i++)
		if ((!strcmp(s->r[i].sec, "Saved") ||
		     !strcmp(s->r[i].sec, "Unset")) &&
		    !strncmp(s->r[i].key, prefix, strlen(prefix))) {
			free(s->r[i].sec);
			free(s->r[i].key);
			free(s->r[i].val);
			s->r[i] = s->r[--s->n];
			i--;
		}
}
