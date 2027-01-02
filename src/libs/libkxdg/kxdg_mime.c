/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkxdg — what type is this file, and what is that type's icon
 *
 * THE LONGEST MATCHING SUFFIX WINS. Get it backwards and every `.tar.gz`
 * resolves to the decompressor rather than to the archiver — the rule
 * `kdos-appbox open` was written around, and the reason this is a library
 * function rather than a private copy in each program that opens a file: two
 * copies of the rule are two answers for one file name.
 *
 * EVERY DATA DIRECTORY HAS A TABLE: the user's ~/.local/share first, then
 * $XDG_DATA_DIRS, then /usr/share. The user's holds the types a boxed
 * application brings and those the user adds, and reading only the system's
 * makes `xdg-open` refuse a file Dolphin opens.
 *
 * Each `mime/globs` is COMPILED ON THE TARGET by update-mime-database; the
 * system's in shared-mime-info's postinstall — the port builds
 * -D update-mimedb=false and ships only the source XML, so on a machine where
 * that hook has not run nothing resolves and every caller falls back.
 * ---------------------------------
 */

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <sys/stat.h>

#include "kbase.h"
#include "kxdg.h"

static const char *base_of(const char *path)
{
	const char *s = strrchr(path, '/');
	return s ? s + 1 : path;
}

/*
 * A TABLE IS PARSED ONCE PER VERSION OF ITS FILE, not once per call and not
 * once per process.
 *
 * The system's is a thousand lines and it is asked per FILE: a directory
 * listing with icons asks once per row per redraw, so a read and a full parse
 * per call is a megabyte of reading and a thousand string comparisons to
 * decide the icon for one name. What is checked per call instead is the file's
 * size and mtime, because update-mime-database rewrites it while the desktop
 * is up — latch the parse on a bare flag and a type installed under a running
 * surface never gets an icon or a handler until the next login. A file that
 * cannot be stat()ed is an empty table and latches nothing, so it appears as
 * soon as the tool has created it, and its types go when it does.
 *
 * Both arrays point INTO the retained buffer, which is why the newlines and
 * the colons are overwritten in place and the buffer is freed only when it is
 * replaced wholesale. Nothing escapes a lookup — the type is copied into the
 * caller's buffer — so replacing them cannot strand a pointer.
 */
struct glob_entry {
	const char *pattern;	/* the suffix, or the whole literal name */
	size_t len;
	const char *type;
};

struct glob_table {
	char path[544];
	char *data;
	struct glob_entry *suffix, *exact;
	int nsuffix, nexact;
	struct timespec mtim;
	off_t size;
	int have;
};

#define GLOB_TABLES 17		/* 16 data directories and KXDG_MIME_GLOBS */
static struct glob_table glob_tables[GLOB_TABLES];

static void glob_drop(struct glob_table *t)
{
	free(t->data);
	free(t->suffix);
	free(t->exact);
	memset(t, 0, sizeof(*t));
}

static void glob_load(struct glob_table *t, const char *path)
{
	struct stat st;
	size_t len = 0;
	size_t lines = 1;

	if (stat(path, &st) != 0) {
		glob_drop(t);
		return;
	}
	if (t->have && !strcmp(t->path, path) && st.st_size == t->size &&
	    st.st_mtim.tv_sec == t->mtim.tv_sec &&
	    st.st_mtim.tv_nsec == t->mtim.tv_nsec)
		return;

	glob_drop(t);
	t->data = kb_read_all(path, &len);
	if (!t->data)
		return;

	/*
	 * ONE DESTRUCTIVE PASS, so the arrays are sized from the LINE COUNT
	 * rather than from a first parse: the parse terminates each line in
	 * place, and a second pass over the same buffer would find no line
	 * endings left to split on.
	 */
	for (size_t i = 0; i < len; i++)
		if (t->data[i] == '\n')
			lines++;

	t->suffix = kb_calloc(lines + 1, sizeof(*t->suffix));
	t->exact = kb_calloc(lines + 1, sizeof(*t->exact));

	for (char *p = t->data; *p;) {
		char *nl = strchr(p, '\n');

		if (nl)
			*nl = '\0';
		if (*p == '#' || !*p)
			goto next;

		char *colon = strchr(p, ':');

		if (!colon)
			goto next;
		*colon = '\0';

		const char *type = p, *glob = colon + 1;

		if (glob[0] == '*' && glob[1] == '.') {
			t->suffix[t->nsuffix].pattern = glob + 1;
			t->suffix[t->nsuffix].len = strlen(glob + 1);
			t->suffix[t->nsuffix].type = type;
			t->nsuffix++;
		} else if (!strchr(glob, '*') && !strchr(glob, '?')) {
			t->exact[t->nexact].pattern = glob;
			t->exact[t->nexact].len = strlen(glob);
			t->exact[t->nexact].type = type;
			t->nexact++;
		}
next:
		if (!nl)
			break;
		p = nl + 1;
	}
	snprintf(t->path, sizeof(t->path), "%s", path);
	t->mtim = st.st_mtim;
	t->size = st.st_size;
	t->have = 1;
}

/* KXDG_MIME_GLOBS is read whatever $XDG_DATA_DIRS says: a session that set it
 * without /usr/share would otherwise type every file as unknown. */
static int globs_load(void)
{
	char dirs[GLOB_TABLES - 1][512], path[544];
	int nd = kxdg_data_dirs(dirs, GLOB_TABLES - 1), n = 0, sys = 0;

	for (int i = 0; i < nd; i++) {
		snprintf(path, sizeof(path), "%.511s/mime/globs", dirs[i]);
		sys |= !strcmp(path, KXDG_MIME_GLOBS);
		glob_load(&glob_tables[n++], path);
	}
	if (!sys)
		glob_load(&glob_tables[n++], KXDG_MIME_GLOBS);
	return n;
}

int kxdg_mime_from_globs(const char *base, char *out, size_t n)
{
	size_t best = 0, bl = strlen(base);
	int nt = globs_load();

	/* The longest suffix of every table; of two as long, the earlier
	 * directory's. */
	for (int t = 0; t < nt; t++)
		for (int i = 0; i < glob_tables[t].nsuffix; i++) {
			const struct glob_entry *g = &glob_tables[t].suffix[i];

			if (bl > g->len && g->len > best &&
			    !strcasecmp(base + bl - g->len, g->pattern)) {
				best = g->len;
				snprintf(out, n, "%s", g->type);
			}
		}
	if (best)
		return 1;

	/* An exact name — `Makefile`, `.bashrc`. Only when no suffix matched:
	 * a suffix is the more specific claim. */
	for (int t = 0; t < nt; t++)
		for (int i = 0; i < glob_tables[t].nexact; i++) {
			const struct glob_entry *g = &glob_tables[t].exact[i];

			if (g->len == bl && !strcasecmp(g->pattern, base)) {
				snprintf(out, n, "%s", g->type);
				return 1;
			}
		}
	return 0;
}

void kxdg_mime_for_path(const char *path, char *out, size_t n)
{
	struct stat st;

	if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
		snprintf(out, n, "inode/directory");
		return;
	}
	if (kxdg_mime_from_globs(base_of(path), out, n))
		return;
	snprintf(out, n, "application/octet-stream");
}

const char *kxdg_mime_for_arg(const char *arg, char *out, size_t n)
{
	char scheme[32];
	struct stat st;
	size_t i, k;

	if (!arg || !*arg) {
		snprintf(out, n, "application/octet-stream");
		return arg;
	}
	/* A NAME THAT `stat()`s IS A PATH. Checked first, so a file whose name
	 * happens to carry a colon is opened rather than handed to a handler
	 * for a scheme nobody registered. It follows symlinks, so a dangling
	 * one is not a name that is there. */
	if (stat(arg, &st) == 0) {
		kxdg_mime_for_path(arg, out, n);
		return arg;
	}
	/* RFC 3986: ALPHA *( ALPHA / DIGIT / "+" / "-" / "." ) ":" */
	if (!isalpha((unsigned char)arg[0]))
		goto path;
	for (i = 1; arg[i] && arg[i] != ':'; i++)
		if (!isalnum((unsigned char)arg[i]) && arg[i] != '+' &&
		    arg[i] != '-' && arg[i] != '.')
			goto path;
	if (arg[i] != ':')
		goto path;

	if (i == 4 && !strncasecmp(arg, "file", 4)) {
		const char *p = arg + 5;

		/* `file://host/path` and `file:///path` alike: the path starts
		 * at the slash that ends the authority. `file:/path` has no
		 * authority and starts immediately. */
		if (!strncmp(p, "//", 2)) {
			p += 2;
			while (*p && *p != '/')
				p++;
		}
		if (!*p)
			p = "/";
		kxdg_mime_for_path(p, out, n);
		return p;
	}

	/* A scheme is case-insensitive; the table it is looked up in is not. */
	k = i < sizeof(scheme) - 1 ? i : sizeof(scheme) - 1;
	for (size_t j = 0; j < k; j++)
		scheme[j] = (char)tolower((unsigned char)arg[j]);
	scheme[k] = '\0';
	snprintf(out, n, "x-scheme-handler/%s", scheme);
	return arg;
path:
	kxdg_mime_for_path(arg, out, n);
	return arg;
}

/*
 * The icon names a type may be drawn with, most specific first.
 *
 * freedesktop's rule is `type/subtype` with the slash replaced, then the
 * generic `type-x-generic`, and that is all there is to it — there is no
 * subclass graph here because /usr/share/mime/subclasses is another compiled
 * file and the two extra names below catch what it would have caught for the
 * types anyone has an icon for.
 */
int kxdg_mime_icon_names(const char *mime, char out[][64], int n)
{
	int k = 0;
	char buf[64];

	if (!mime || !*mime || n <= 0)
		return 0;

	snprintf(buf, sizeof(buf), "%s", mime);
	for (char *p = buf; *p; p++)
		if (*p == '/')
			*p = '-';
	snprintf(out[k++], 64, "%s", buf);

	/* `application/x-shellscript` also answers to `text-x-script`, and a
	 * directory is the folder icon under both of its names. */
	if (!strcmp(mime, "inode/directory") && k < n)
		snprintf(out[k++], 64, "folder");

	const char *slash = strchr(mime, '/');
	if (slash && k < n) {
		size_t tl = (size_t)(slash - mime);
		if (tl > 32)
			tl = 32;
		snprintf(out[k], 64, "%.*s-x-generic", (int)tl, mime);
		k++;
	}
	if (k < n)
		snprintf(out[k++], 64, "unknown");
	return k;
}
