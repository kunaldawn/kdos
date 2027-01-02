/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 *
 * THE FILE TYPES A BOXED APPLICATION BRINGS TO THE HOST.
 *
 * A launcher claims types by name, and a type the host's shared MIME database
 * does not define is no type there: Scribus's launcher names
 * `application/vnd.scribus`, and without the package Debian's Scribus ships, a
 * `.sla` in Dolphin is an unknown file with no Open With entry. So the packages
 * a box's application adds under /usr/share/mime/packages are written into the
 * user's own, ~/.local/share/mime/packages.
 *
 * THE XML IS A STRANGER'S, AND A TYPE DECIDES WHAT A DOUBLE CLICK OPENS for
 * the whole desktop. So nothing of a package is copied: it is parsed, and a
 * new one is written from what passes.
 *   - a type the host defines, or has an alias for, is refused whole;
 *   - a pattern is `*.<extension>` and nothing wider, and one the host gives
 *     to a type of its own is refused;
 *   - a type left with no pattern is not written;
 *   - of a type, only its comment, its parent types, its generic icon and its
 *     patterns are kept. Its magic is not: a rule on a file's bytes takes
 *     files of every name from the types the host would give them.
 * A file that is not well formed gives nothing at all, and so does every file
 * when the host's own tables cannot be read.
 */

#include "kdos-appbox.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#define HOST_MIME	"/usr/share/mime"
#define PKG_BYTES	(1u << 20)
#define PKG_TYPES	512
#define PKG_DEPTH	16
#define TYPE_COMMENTS	120
#define TYPE_GLOBS	32

#define LOWER "abcdefghijklmnopqrstuvwxyz"
#define UPPER "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define DIGIT "0123456789"

/* ── the host's tables ─────────────────────────────────────────────────── */

/* Each is one value a line between newlines, so a whole-line search is one
 * strstr. Patterns are lower case: the host matches them that way. */
struct MimeHost {
	KbBuf types;
	KbBuf globs;
};

static void line_add(KbBuf *b, const char *s, size_t n, int lower)
{
	if (!b->n)
		kb_buf_str(b, "\n");
	for (size_t i = 0; i < n; i++) {
		char c = lower ? (char)tolower((unsigned char)s[i]) : s[i];

		kb_buf_add(b, &c, 1);
	}
	kb_buf_str(b, "\n");
}

static int line_in(const KbBuf *b, const char *s, int lower)
{
	KbBuf w = {0};
	int found;

	line_add(&w, s, strlen(s), lower);
	found = b->n && strstr(b->p, w.p) != NULL;
	kb_buf_free(&w);
	return found;
}

static char *host_table(const char *dir, const char *leaf)
{
	char *p = kb_path_join(dir, leaf);
	size_t n = 0;
	char *text = kb_read_all(p, &n);

	free(p);
	return text;
}

MimeHost *mimehost_load(const char *dir)
{
	char *types = host_table(dir, "types");
	char *globs = host_table(dir, "globs2");
	char *alias = host_table(dir, "aliases");
	MimeHost *h;
	char *save;

	if (!types || !globs || !*types || !*globs) {
		free(types);
		free(globs);
		free(alias);
		return NULL;
	}
	h = kb_calloc(1, sizeof(*h));
	for (char *l = strtok_r(types, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save))
		line_add(&h->types, l, strlen(l), 1);
	for (char *l = alias ? strtok_r(alias, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save))
		line_add(&h->types, l, strcspn(l, " "), 1);
	/* <weight>:<type>:<pattern>[:<flags>] */
	for (char *l = strtok_r(globs, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		char *t = *l == '#' ? NULL : strchr(l, ':');
		char *g = t ? strchr(t + 1, ':') : NULL;

		if (g)
			line_add(&h->globs, g + 1, strcspn(g + 1, ":"), 1);
	}
	free(types);
	free(globs);
	free(alias);
	return h;
}

void mimehost_free(MimeHost *h)
{
	if (!h)
		return;
	kb_buf_free(&h->types);
	kb_buf_free(&h->globs);
	free(h);
}

/* ── the reader ────────────────────────────────────────────────────────── */

enum { X_END, X_TEXT, X_OPEN, X_CLOSE, X_BAD };

typedef struct {
	char name[24];
	char val[160];
} XAttr;

typedef struct {
	const char *p, *end;
	const char *text;	/* X_TEXT: the bytes, entities as written    */
	size_t ntext;
	char name[48];		/* X_OPEN and X_CLOSE                        */
	int empty;		/* `<name/>`, which has no X_CLOSE           */
	XAttr at[8];
	int nat;
} Xml;

static int at_lit(const Xml *x, const char *lit)
{
	size_t n = strlen(lit);

	return (size_t)(x->end - x->p) >= n && !memcmp(x->p, lit, n);
}

static const char *find_lit(const char *p, const char *end, const char *lit)
{
	size_t n = strlen(lit);

	for (; (size_t)(end - p) >= n; p++)
		if (!memcmp(p, lit, n))
			return p;
	return NULL;
}

static int skip_ws(Xml *x)
{
	const char *s = x->p;

	while (x->p < x->end && strchr(" \t\r\n", *x->p))
		x->p++;
	return x->p > s;
}

/* A name that does not fit is no name this reads, and the file is refused. */
static int take_name(Xml *x, char *out, size_t n)
{
	size_t l = 0;

	while (x->p < x->end && *x->p && strchr(LOWER UPPER DIGIT ":_.-", *x->p)) {
		if (l + 1 >= n)
			return -1;
		out[l++] = *x->p++;
	}
	out[l] = '\0';
	return l ? 0 : -1;
}

static int take_attrs(Xml *x)
{
	for (;;) {
		int ws = skip_ws(x);
		XAttr a;
		const char *v;
		char q;

		if (x->p >= x->end)
			return -1;
		if (*x->p == '>' || *x->p == '/')
			return 0;
		if (!ws || take_name(x, a.name, sizeof(a.name)) != 0)
			return -1;
		skip_ws(x);
		if (x->p >= x->end || *x->p++ != '=')
			return -1;
		skip_ws(x);
		if (x->p >= x->end || (*x->p != '"' && *x->p != '\''))
			return -1;
		q = *x->p++;
		for (v = x->p; x->p < x->end && *x->p != q; x->p++)
			if (*x->p == '<')
				return -1;
		if (x->p >= x->end)
			return -1;
		/* A value past the field is one nothing here accepts: kept
		 * empty, so it is refused where it is used. */
		a.val[0] = '\0';
		if ((size_t)(x->p - v) < sizeof(a.val)) {
			memcpy(a.val, v, (size_t)(x->p - v));
			a.val[x->p - v] = '\0';
		}
		x->p++;
		if (x->nat < 8)
			x->at[x->nat++] = a;
	}
}

/*
 * One token. Comments and processing instructions are passed over; a document
 * type is passed over when it only names a DTD and refuses the file when it
 * carries one, because an internal subset can define entities, which is how a
 * small file becomes a large one. CDATA is refused: no package uses it.
 */
static int xml_next(Xml *x)
{
	for (;;) {
		const char *e;

		if (x->p >= x->end)
			return X_END;
		if (*x->p != '<') {
			x->text = x->p;
			while (x->p < x->end && *x->p != '<')
				x->p++;
			x->ntext = (size_t)(x->p - x->text);
			return X_TEXT;
		}
		if (at_lit(x, "<!--")) {
			if (!(e = find_lit(x->p + 4, x->end, "-->")))
				return X_BAD;
			x->p = e + 3;
			continue;
		}
		if (at_lit(x, "<?")) {
			if (!(e = find_lit(x->p + 2, x->end, "?>")))
				return X_BAD;
			x->p = e + 2;
			continue;
		}
		if (at_lit(x, "<!DOCTYPE")) {
			for (e = x->p; e < x->end && *e != '>' && *e != '['; e++)
				;
			if (e >= x->end || *e == '[')
				return X_BAD;
			x->p = e + 1;
			continue;
		}
		if (at_lit(x, "<!"))
			return X_BAD;
		x->p++;
		x->nat = 0;
		x->empty = 0;
		if (x->p < x->end && *x->p == '/') {
			x->p++;
			if (take_name(x, x->name, sizeof(x->name)) != 0)
				return X_BAD;
			skip_ws(x);
			if (x->p >= x->end || *x->p++ != '>')
				return X_BAD;
			return X_CLOSE;
		}
		if (take_name(x, x->name, sizeof(x->name)) != 0 ||
		    take_attrs(x) != 0)
			return X_BAD;
		if (*x->p == '/') {
			x->empty = 1;
			x->p++;
		}
		if (x->p >= x->end || *x->p++ != '>')
			return X_BAD;
		return X_OPEN;
	}
}

static const char *attr(const Xml *x, const char *name)
{
	for (int i = 0; i < x->nat; i++)
		if (!strcmp(x->at[i].name, name))
			return x->at[i].val;
	return "";
}

/* ── what may pass ─────────────────────────────────────────────────────── */

/* <media>/<subtype>, in the media a file can have: never `inode/`,
 * `x-scheme-handler/` or `x-content/`, which are not file types and which the
 * desktop acts on. */
static int type_ok(const char *t)
{
	static const char *const media[] = {
		"application/", "audio/", "chemical/", "font/", "image/",
		"message/", "model/", "multipart/", "text/", "video/", NULL
	};

	for (int i = 0; media[i]; i++) {
		size_t n = strlen(media[i]);

		if (!strncmp(t, media[i], n))
			return t[n] && strlen(t) < 128 &&
			       strspn(t + n, LOWER UPPER DIGIT ".+_-") ==
				       strlen(t + n);
	}
	return 0;
}

static int glob_ok(const char *g)
{
	size_t n = strlen(g);

	return n > 2 && n <= 34 && g[0] == '*' && g[1] == '.' &&
	       strspn(g + 2, LOWER UPPER DIGIT "._+-~") == n - 2;
}

/* A comment is copied as it is written, so it has to be text a parser takes
 * back: UTF-8, no control character, no `]]>`, and no `&` that is not one of
 * XML's five names. One that is not costs the box every type in the file. */
static int comment_ok(const char *s, size_t n)
{
	static const char *const ent[] = { "&amp;", "&lt;", "&gt;", "&quot;",
					   "&apos;", NULL };

	if (!n || n > 200)
		return 0;
	for (size_t i = 0; i < n; ) {
		unsigned char c = (unsigned char)s[i];
		size_t more = 0;

		if (c == '&') {
			int k = 0;

			while (ent[k] && (strlen(ent[k]) > n - i ||
					  memcmp(s + i, ent[k], strlen(ent[k]))))
				k++;
			if (!ent[k])
				return 0;
			i += strlen(ent[k]);
			continue;
		}
		if (c < 0x20 || c == 0x7f ||
		    (c == ']' && n - i >= 3 && !memcmp(s + i, "]]>", 3)))
			return 0;
		if (c >= 0x80) {
			unsigned long v;

			if (c >= 0xc2 && c <= 0xdf)
				more = 1;
			else if (c >= 0xe0 && c <= 0xef)
				more = 2;
			else if (c >= 0xf0 && c <= 0xf4)
				more = 3;
			else
				return 0;
			if (more > n - i - 1)
				return 0;
			v = c & (0x3f >> more);
			for (size_t k = 1; k <= more; k++) {
				unsigned char d = (unsigned char)s[i + k];

				if ((d & 0xc0) != 0x80)
					return 0;
				v = v << 6 | (d & 0x3f);
			}
			/* Overlong, a surrogate, past the last plane, or one
			 * of the two XML has no character for. */
			if ((more == 2 && v < 0x800) ||
			    (more == 3 && v < 0x10000) || v > 0x10ffff ||
			    (v >= 0xd800 && v <= 0xdfff) || v == 0xfffe ||
			    v == 0xffff)
				return 0;
		}
		i += more + 1;
	}
	return 1;
}

/* ── one package ───────────────────────────────────────────────────────── */

typedef struct {
	char name[160];
	KbBuf body;		/* comment, parents and icon, ready to write */
	KbBuf globs;
	KbBuf seen;		/* this type's patterns, each once           */
	int ncomment, nglob, icon;
} Type;

static void type_reset(Type *t)
{
	kb_buf_free(&t->body);
	kb_buf_free(&t->globs);
	kb_buf_free(&t->seen);
	memset(t, 0, sizeof(*t));
}

static void type_child(Type *t, const MimeHost *h, const Xml *x)
{
	if (!strcmp(x->name, "glob")) {
		const char *g = attr(x, "pattern");

		if (t->nglob < TYPE_GLOBS && glob_ok(g) &&
		    !line_in(&h->globs, g, 1) && !line_in(&t->seen, g, 1)) {
			line_add(&t->seen, g, strlen(g), 1);
			kb_buf_printf(&t->globs, "    <glob pattern=\"%s\"/>\n", g);
			t->nglob++;
		}
	} else if (!strcmp(x->name, "sub-class-of")) {
		const char *p = attr(x, "type");

		if (type_ok(p) && strcmp(p, t->name))
			kb_buf_printf(&t->body, "    <sub-class-of type=\"%s\"/>\n", p);
	} else if (!strcmp(x->name, "generic-icon") && !t->icon) {
		const char *n = attr(x, "name");

		if (*n && strspn(n, LOWER UPPER DIGIT "._+-") == strlen(n)) {
			kb_buf_printf(&t->body, "    <generic-icon name=\"%s\"/>\n", n);
			t->icon = 1;
		}
	}
}

static void type_comment(Type *t, const char *lang, const char *s, size_t n)
{
	while (n && strchr(" \t\r\n", *s)) {
		s++;
		n--;
	}
	while (n && strchr(" \t\r\n", s[n - 1]))
		n--;
	if (t->ncomment >= TYPE_COMMENTS || !comment_ok(s, n) ||
	    strspn(lang, LOWER UPPER DIGIT "_-@") != strlen(lang))
		return;
	kb_buf_printf(&t->body, "    <comment%s%s%s>%.*s</comment>\n",
		      *lang ? " xml:lang=\"" : "", lang, *lang ? "\"" : "",
		      (int)n, s);
	t->ncomment++;
}

int mimepkg_filter(const MimeHost *h, const char *xml, size_t len, KbBuf *out)
{
	Xml x = { .p = xml, .end = xml + len };
	char stack[PKG_DEPTH][48], lang[160] = "";
	KbBuf b = {0};
	Type t = {0};
	const char *ctext = NULL;
	size_t nctext = 0;
	int depth = 0, kept = 0, seen = 0, roots = 0, tok, on = 0, com = 0;

	if (!h || !len || len > PKG_BYTES || memchr(xml, '\0', len))
		return -1;
	/* A byte order mark is the one thing allowed before the markup. */
	if (len >= 3 && !memcmp(xml, "\xef\xbb\xbf", 3))
		x.p += 3;

	while ((tok = xml_next(&x)) != X_END) {
		if (tok == X_BAD)
			goto bad;
		if (tok == X_TEXT) {
			if (!depth) {
				for (size_t i = 0; i < x.ntext; i++)
					if (!strchr(" \t\r\n", x.text[i]))
						goto bad;
			} else if (com && depth == 3) {
				/* Text a comment inside the element splits is
				 * two runs, and the last one is not the name. */
				com = ctext ? 0 : com;
				ctext = x.text;
				nctext = x.ntext;
			}
			continue;
		}
		if (tok == X_OPEN) {
			if (!depth && (roots++ || strcmp(x.name, "mime-info")))
				goto bad;
			if (depth == 1 && !strcmp(x.name, "mime-type") &&
			    ++seen <= PKG_TYPES) {
				type_reset(&t);
				kb_strlcpy(t.name, attr(&x, "type"), sizeof(t.name));
				on = !x.empty && type_ok(t.name) &&
				     !line_in(&h->types, t.name, 1);
			}
			if (depth == 2 && on) {
				com = !strcmp(x.name, "comment") && !x.empty;
				ctext = NULL;
				nctext = 0;
				if (com)
					kb_strlcpy(lang, attr(&x, "xml:lang"),
						   sizeof(lang));
				else
					type_child(&t, h, &x);
			} else if (depth > 2) {
				com = 0;
			}
			if (x.empty)
				continue;
			if (depth == PKG_DEPTH)
				goto bad;
			kb_strlcpy(stack[depth++], x.name, sizeof(stack[0]));
			continue;
		}
		if (!depth || strcmp(stack[--depth], x.name))
			goto bad;
		if (depth == 2 && on && com && ctext)
			type_comment(&t, lang, ctext, nctext);
		if (depth == 2)
			com = 0;
		if (depth == 1 && on) {
			if (t.nglob) {
				kb_buf_printf(&b, "  <mime-type type=\"%s\">\n%s%s"
						  "  </mime-type>\n", t.name,
					      t.body.n ? t.body.p : "", t.globs.p);
				kept++;
			}
			on = 0;
		}
	}
	if (depth || !roots)
		goto bad;
	if (kept) {
		kb_buf_printf(out, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
				   "<!-- written by kdos-appbox from a box's own "
				   "file types -->\n"
				   "<mime-info xmlns=\"http://www.freedesktop.org/"
				   "standards/shared-mime-info\">\n%s</mime-info>\n",
			      b.p);
	}
	type_reset(&t);
	kb_buf_free(&b);
	return kept;
bad:
	type_reset(&t);
	kb_buf_free(&b);
	return -1;
}

/* ── the set ───────────────────────────────────────────────────────────── */

typedef struct {
	char leaf[256];
	char *text;
} MimeFile;

static MimeFile *files;
static int nfiles;
static MimeHost *host;
static int host_asked;

void mimepkg_reset(void)
{
	for (int i = 0; i < nfiles; i++)
		free(files[i].text);
	free(files);
	files = NULL;
	nfiles = 0;
	mimehost_free(host);
	host = NULL;
	host_asked = 0;
}

/* $KDOS_HOST_MIME names other tables, which is how the selftest has a host
 * whose types it knows; it can only change what the user who set it is given. */
static const MimeHost *host_mime(void)
{
	const char *dir = getenv("KDOS_HOST_MIME");

	if (!host_asked) {
		host_asked = 1;
		host = mimehost_load(dir && *dir ? dir : HOST_MIME);
	}
	return host;
}

void mimepkg_collect(const char *root, const char *box)
{
	char *dir = kb_path_join(root, "usr/share/mime/packages");
	char **names = kb_listdir(dir, NULL);

	for (char **f = names; f && *f; f++) {
		size_t l = strlen(*f), len = 0;
		KbBuf out = {0};
		char *p, *xml;
		int n;

		/* freedesktop.org.xml is the database every image has, and the
		 * host has it too. */
		if (l < 5 || strcmp(*f + l - 4, ".xml") ||
		    !strcmp(*f, "freedesktop.org.xml") || !box_name_ok(box) ||
		    strspn(*f, LOWER UPPER DIGIT "._+-") != l || l > 128)
			continue;
		p = kb_path_join(dir, *f);
		/* A link in an image names a file of the image, and here it
		 * would be read as one of the host's. */
		xml = kb_is_link(p) ? NULL : kb_read_all(p, &len);
		free(p);
		if (!xml)
			continue;
		n = host_mime() ? mimepkg_filter(host, xml, len, &out) : 0;
		free(xml);
		if (n < 0)
			kb_warn("%s: its file types in %s are not in a form the "
				"host takes, and are left out", box, *f);
		if (n <= 0) {
			kb_buf_free(&out);
			continue;
		}
		files = kb_realloc(files, (size_t)(nfiles + 1) * sizeof(*files));
		snprintf(files[nfiles].leaf, sizeof(files[0].leaf), "kdos-%s-%s",
			 box, *f);
		files[nfiles].text = kb_strdup(out.p);
		nfiles++;
		kb_buf_free(&out);
	}
	kb_strv_free(names);
	free(dir);
}

/*
 * THE USER'S DIRECTORY HOLDS THIS SET, so the types of an application that is
 * gone go with it. What an earlier run wrote is the list it left in
 * <data>/kdos/launcher-mime, and nothing else in the directory is touched. The
 * database is compiled again only when a file changed: every program on the
 * desktop reads it again when it is. Returns how many files changed.
 */
int mimepkg_commit(const char *data)
{
	char *dir = kb_path_join(data, "mime/packages");
	char *state = kb_path_join(data, "kdos");
	char *list = kb_path_join(state, "launcher-mime");
	char *save = NULL, *old;
	size_t len = 0;
	KbBuf manifest = {0};
	int changed = 0;

	old = kb_read_all(list, &len);
	for (char *l = old ? strtok_r(old, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save)) {
		char *p;
		int keep = 0;

		if (strncmp(l, "kdos-", 5) || strchr(l, '/'))
			continue;
		for (int i = 0; i < nfiles && !keep; i++)
			keep = !strcmp(files[i].leaf, l);
		if (keep)
			continue;
		p = kb_path_join(dir, l);
		changed += unlink(p) == 0;
		free(p);
	}
	free(old);
	if (nfiles)
		kb_mkdir_p(dir);
	for (int i = 0; i < nfiles; i++) {
		char *p = kb_path_join(dir, files[i].leaf);
		char *have = kb_read_all(p, &len);

		if (!have || strcmp(have, files[i].text))
			changed += kb_write_all(p, files[i].text,
						strlen(files[i].text)) == 0;
		kb_buf_printf(&manifest, "%s\n", files[i].leaf);
		free(have);
		free(p);
	}
	if (manifest.n) {
		kb_mkdir_p(state);
		kb_write_all(list, manifest.p, manifest.n);
	} else {
		unlink(list);
	}
	kb_buf_free(&manifest);
	if (changed && kb_have_prog("update-mime-database")) {
		KbArgv a = {0};
		char *mime = kb_path_join(data, "mime");
		int v = kb_proc_verbose;

		kb_argv_add(&a, "update-mime-database");
		kb_argv_add(&a, mime);
		kb_argv_end(&a);
		kb_proc_verbose = 0;
		kb_run(&a);
		kb_proc_verbose = v;
		free(mime);
	}
	free(list);
	free(state);
	free(dir);
	return changed;
}
