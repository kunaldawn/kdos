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
 * What `kdos-box` says about a box to another program: the applications
 * inside it, its snapshots and what a new one can be made of, each as a table
 * for a person and as one JSON document with `--json`.
 *
 * ONE PODMAN CALL PER LISTING, however many applications or images it has:
 * an exec or a `podman images` costs about a tenth of a second, and a page
 * that asked once per row would take seconds to open.
 */

#include "kdos-appbox.h"
#include "kxdg.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ── text ──────────────────────────────────────────────────────────────── */

/* The length of the UTF-8 character at `s`, 0 when the bytes there are none:
 * a lone or missing continuation byte, an overlong form, a surrogate, or a
 * value past U+10FFFF. */
static int utf8_len(const unsigned char *s)
{
	int n;

	if (s[0] < 0x80)
		return 1;
	if (s[0] >= 0xc2 && s[0] <= 0xdf)
		n = 2;
	else if ((s[0] & 0xf0) == 0xe0)
		n = 3;
	else if (s[0] >= 0xf0 && s[0] <= 0xf4)
		n = 4;
	else
		return 0;
	for (int i = 1; i < n; i++)
		if ((s[i] & 0xc0) != 0x80)
			return 0;
	if ((s[0] == 0xe0 && s[1] < 0xa0) || (s[0] == 0xed && s[1] > 0x9f) ||
	    (s[0] == 0xf0 && s[1] < 0x90) || (s[0] == 0xf4 && s[1] > 0x8f))
		return 0;
	return n;
}

void json_text(KbBuf *b, const char *s)
{
	KbBuf t = {0};

	for (const unsigned char *c = (const unsigned char *)s; *c;) {
		int n = utf8_len(c);

		if (!n) {
			kb_buf_str(&t, "\xef\xbf\xbd");
			c++;
			continue;
		}
		kb_buf_add(&t, c, (size_t)n);
		c += n;
	}
	kb_json_str(b, t.p ? t.p : "");
	kb_buf_free(&t);
}

/* ── a box's own desktop entries ───────────────────────────────────────── */

/* A desktop entry's string value, its \s \n \t \r and \\ undone, in place. */
static void entry_unescape(char *s)
{
	char *w = s;

	for (char *r = s; *r; r++) {
		if (r[0] != '\\' || !r[1]) {
			*w++ = *r;
			continue;
		}
		r++;
		switch (*r) {
		case 's': *w++ = ' '; break;
		case 'n': *w++ = '\n'; break;
		case 't': *w++ = '\t'; break;
		case 'r': *w++ = '\r'; break;
		case '\\': *w++ = '\\'; break;
		default: *w++ = '\\'; *w++ = *r; break;
		}
	}
	*w = '\0';
}

/* `key` at the start of `line`, blanks around its `=` allowed: its value, or
 * NULL. A localised `Name[de]` is another key. */
static const char *entry_value(const char *line, const char *key)
{
	size_t n = strlen(key);

	if (strncmp(line, key, n))
		return NULL;
	line += n;
	line += strspn(line, " \t");
	if (*line != '=')
		return NULL;
	line++;
	return line + strspn(line, " \t");
}

int box_app_parse(char *text, BoxApp *o)
{
	char *line, *save = NULL;
	char type[32] = "", flag[16];
	int in_main = 0, had = 0;

	o->name[0] = o->comment[0] = o->icon[0] = o->exec[0] = '\0';
	o->terminal = o->nodisplay = o->skip = 0;
	for (line = strtok_r(text, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		const char *v;
		size_t l = strlen(line);

		while (l && (line[l - 1] == '\r' || line[l - 1] == ' ' ||
			     line[l - 1] == '\t'))
			line[--l] = '\0';
		if (*line == '[') {
			in_main = !strcmp(line, "[Desktop Entry]");
			had |= in_main;
			continue;
		}
		if (!in_main)
			continue;
		if ((v = entry_value(line, "Name")) && !o->name[0])
			kb_strlcpy(o->name, v, sizeof(o->name));
		else if ((v = entry_value(line, "Comment")) && !o->comment[0])
			kb_strlcpy(o->comment, v, sizeof(o->comment));
		else if ((v = entry_value(line, "Icon")) && !o->icon[0])
			kb_strlcpy(o->icon, v, sizeof(o->icon));
		else if ((v = entry_value(line, "Exec")) && !o->exec[0])
			kb_strlcpy(o->exec, v, sizeof(o->exec));
		else if ((v = entry_value(line, "Type")) && !type[0])
			kb_strlcpy(type, v, sizeof(type));
		else if ((v = entry_value(line, "Terminal"))) {
			kb_strlcpy(flag, v, sizeof(flag));
			o->terminal = kb_str_ieq(flag, "true");
		} else if ((v = entry_value(line, "NoDisplay"))) {
			kb_strlcpy(flag, v, sizeof(flag));
			o->nodisplay = kb_str_ieq(flag, "true");
		} else if ((v = entry_value(line, "Hidden"))) {
			kb_strlcpy(flag, v, sizeof(flag));
			o->skip |= kb_str_ieq(flag, "true");
		}
	}
	entry_unescape(o->name);
	entry_unescape(o->comment);
	entry_unescape(o->icon);
	o->skip |= type[0] && strcmp(type, "Application");
	return had && o->exec[0];
}

/*
 * EVERY LAUNCHER `kdos-box export` WROTE, from one read of the applications
 * directory however many boxes ask. What was exported is the entry's own
 * X-KDOS-Export-Id; an entry without one names a desktop id in
 * X-KDOS-Upstream when that id has a `.`, and otherwise only the launcher
 * id's last part says it.
 */
BoxExport *box_exports(int *n)
{
	const char *xdg = getenv("XDG_DATA_HOME");
	char *dir = xdg && *xdg
		? kb_path_join(xdg, "applications")
		: kb_path_join(kb_home_dir(), ".local/share/applications");
	char **names = kb_listdir(dir, NULL);
	BoxExport *out = kb_calloc(1, sizeof(*out));

	*n = 0;
	for (char **f = names; f && *f; f++) {
		size_t l = strlen(*f);
		KxdgEntry e;
		BoxExport x;
		const char *app;
		char *p;

		if (l <= 8 || strcmp(*f + l - 8, ".desktop"))
			continue;
		p = kb_path_join(dir, *f);
		memset(&x, 0, sizeof(x));
		if (kxdg_load(&e, p, "Desktop Entry") == 0) {
			if (kxdg_bool(&e, "X-KDOS-Export", 0))
				kb_strlcpy(x.box, kxdg_get(&e, "X-KDOS-Box", ""),
					   sizeof(x.box));
			app = kxdg_get(&e, "X-KDOS-Export-Id", "");
			if (!app || !*app)
				app = kxdg_get(&e, "X-KDOS-Upstream", "");
			kb_strlcpy(x.app, app ? app : "", sizeof(x.app));
			kxdg_free(&e);
		}
		free(p);
		if (!x.box[0])
			continue;
		snprintf(x.launcher, sizeof(x.launcher), "%.*s", (int)(l - 8), *f);
		if (!x.app[0]) {
			size_t bl = strlen(x.box);

			kb_strlcpy(x.app, !strncmp(x.launcher, x.box, bl) &&
				   x.launcher[bl] == '.' ? x.launcher + bl + 1
							 : x.launcher,
				   sizeof(x.app));
		}
		out = kb_realloc(out, sizeof(*out) * (size_t)(*n + 1));
		out[(*n)++] = x;
	}
	kb_strv_free(names);
	free(dir);
	return out;
}

/* ── apps ──────────────────────────────────────────────────────────────── */

/* The script runs INSIDE the box over a fixed string with nothing of the
 * command line in it. Each file is its path and its text, each ended by a
 * NUL, which neither can hold; a link whose target is gone is no file. */
static const char APPS_SH[] =
	"for f in /usr/share/applications/*.desktop; do\n"
	"  [ -f \"$f\" ] || continue\n"
	"  printf '%s\\0' \"$f\"; cat \"$f\"; printf '\\0'\n"
	"done";

/* The launcher on this desktop that runs the box's application `a`, written
 * by genlaunchers or by an export, or "". */
static const char *app_launcher(const BoxApp *a, const char *box,
				const BoxLauncher *bl, int nbl,
				const BoxExport *ex, int nex, int *exported)
{
	char key[256], k2[256];

	*exported = 0;
	app_exec_key(a->exec, key, sizeof(key));
	for (int i = 0; i < nex; i++) {
		char stem[192];

		if (strcmp(ex[i].box, box))
			continue;
		launcher_id(box, key, 1, stem, sizeof(stem));
		if (!strcmp(ex[i].app, a->id) ||
		    !strcmp(ex[i].launcher, stem)) {
			*exported = 1;
			return ex[i].launcher;
		}
	}
	for (int i = 0; i < nbl; i++)
		if (bl[i].upstream[0] && !strcmp(bl[i].upstream, a->id))
			return bl[i].id;
	for (int i = 0; i < nbl; i++) {
		app_exec_key(bl[i].exec, k2, sizeof(k2));
		if (key[0] && !strcmp(key, k2))
			return bl[i].id;
	}
	return "";
}

static int by_name(const void *a, const void *b)
{
	const BoxApp *x = a, *y = b;
	int c = strcasecmp(x->name, y->name);

	return c ? c : strcmp(x->id, y->id);
}

/* `script` run in the box, what it printed in `out`: podman's exit code. */
static int apps_ask(const char *box, const char *script, KbBuf *out)
{
	KbArgv a = {0};
	int rc;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "exec");
	kb_argv_add(&a, box);
	kb_argv_add(&a, "/bin/sh");
	kb_argv_add(&a, "-c");
	kb_argv_add(&a, script);
	kb_argv_end(&a);
	rc = kb_run_capture_buf(&a, out);
	if (rc != 0)
		kb_buf_free(out);
	return rc;
}

/* What APPS_SH printed, as the applications `export` takes: an entry that is
 * Hidden, whose Type is not Application or whose id is refused is left out.
 * `out` is written in and freed. */
static BoxApp *apps_parse(KbBuf *out, int *napp)
{
	BoxApp *apps = NULL;

	*napp = 0;
	kb_buf_add(out, "", 1);
	for (size_t at = 0; at + 1 < out->n;) {
		const char *path = out->p + at;
		const char *leaf = kb_basename(path);
		size_t l = strlen(leaf);
		char *text = out->p + at + strlen(path) + 1;
		BoxApp x = {0};

		if (text >= out->p + out->n)
			break;
		at = (size_t)(text - out->p) + strlen(text) + 1;
		if (l <= 8 || l - 8 >= sizeof(x.id))
			continue;
		snprintf(x.id, sizeof(x.id), "%.*s", (int)(l - 8), leaf);
		if (!desktop_id_ok(x.id) || !box_app_parse(text, &x) || x.skip)
			continue;
		apps = kb_realloc(apps, sizeof(*apps) * (size_t)(*napp + 1));
		apps[(*napp)++] = x;
	}
	kb_buf_free(out);
	return apps;
}

/*
 * THE MENU ENTRY THAT IS THE COMMAND `cmd`: its Exec runs `cmd` and hands it
 * nothing but field codes, and the menu shows it. An entry that adds words
 * (`mousepad --preferences`) is another thing than the command. The box must
 * be running. 1 and the desktop id, or 0.
 */
int box_app_of_command(const char *box, const char *cmd, char *id, size_t n)
{
	KbBuf out = {0};
	BoxApp *apps;
	int napp, got = 0;

	if (apps_ask(box, APPS_SH, &out) != 0)
		return 0;
	apps = apps_parse(&out, &napp);
	for (int i = 0; i < napp && !got; i++) {
		char key[256], store[1024];
		const char *w[KB_MAX_ARGV];

		if (apps[i].nodisplay ||
		    kxdg_exec_split(apps[i].exec, NULL, 0, store,
				    sizeof(store), w, KB_MAX_ARGV) != 1)
			continue;
		app_exec_key(apps[i].exec, key, sizeof(key));
		if (strcmp(key, cmd))
			continue;
		kb_strlcpy(id, apps[i].id, n);
		got = 1;
	}
	free(apps);
	return got;
}

/*
 * `kdos-box apps <box> [--json]`. The text is every desktop id in the box,
 * one a line, which is what `export` takes. The JSON is the applications a
 * menu would show a person: an entry that is Hidden, or whose Type is not
 * Application, or whose id `export` refuses, is left out, and one with
 * NoDisplay is kept and says so.
 * A box that cannot be asked is an error, never an empty list.
 */
int cmd_box_apps(const char *box, int json)
{
	KbBuf out = {0}, j = {0};
	BoxApp *apps;
	BoxLauncher *bl;
	BoxExport *ex;
	int napp, nbl, nex, rc, n = 0;

	if (!box_name_ok(box))
		kb_die(BOX_NAME_RULE);
	/* A name that is no box is answered as every other verb answers it,
	 * before the start below tries to make one. */
	if (!box_known(box))
		kb_die("there is no box named %s", box);
	if (pack_box_start(box) != 0)
		kb_die("could not start %s", box);
	rc = apps_ask(box, json ? APPS_SH
				: "ls /usr/share/applications 2>/dev/null | "
				  "sed 's/\\.desktop$//'", &out);
	if (rc != 0) {
		kb_warn("%s could not be asked for its applications (podman "
			"exec exited %d)", box, rc);
		return 1;
	}
	if (!json) {
		if (out.n)
			fwrite(out.p, 1, out.n, stdout);
		kb_buf_free(&out);
		return 0;
	}

	apps = apps_parse(&out, &napp);
	if (napp)
		qsort(apps, (size_t)napp, sizeof(*apps), by_name);

	bl = kb_calloc(256, sizeof(*bl));
	nbl = box_launchers(box, bl, 256);
	ex = box_exports(&nex);
	kb_buf_str(&j, "[");
	for (int i = 0; i < napp; i++) {
		int exported;
		const char *lid = app_launcher(&apps[i], box, bl, nbl, ex, nex,
					       &exported);

		kb_buf_str(&j, n++ ? ",{\"id\":" : "{\"id\":");
		json_text(&j, apps[i].id);
		kb_buf_str(&j, ",\"name\":");
		json_text(&j, apps[i].name[0] ? apps[i].name : apps[i].id);
		kb_buf_str(&j, ",\"comment\":");
		json_text(&j, apps[i].comment);
		kb_buf_str(&j, ",\"icon\":");
		json_text(&j, apps[i].icon);
		kb_buf_printf(&j, ",\"terminal\":%s,\"nodisplay\":%s,"
			      "\"exported\":%s,\"launcher\":",
			      apps[i].terminal ? "true" : "false",
			      apps[i].nodisplay ? "true" : "false",
			      exported ? "true" : "false");
		json_text(&j, lid);
		kb_buf_str(&j, "}");
	}
	kb_buf_str(&j, "]\n");
	fputs(j.p, stdout);
	kb_buf_free(&j);
	free(apps);
	free(bl);
	free(ex);
	return 0;
}

/* ── snapshots ─────────────────────────────────────────────────────────── */

/*
 * `kdos-box snapshots <box> [--json]`. A snapshot's time is its directory's
 * status-change time: the copy that makes it carries the upper's own
 * modification time over, which is when the box last wrote and says nothing
 * about when the snapshot was taken.
 */
int cmd_box_snapshots(const char *box, int json)
{
	char *bd, *dir;
	char **names;
	KbBuf j = {0};
	int n = 0;

	if (!box_name_ok(box))
		kb_die(BOX_NAME_RULE);
	bd = box_dir(box);
	dir = kb_path_join(bd, "snapshots");
	free(bd);
	names = kb_listdir(dir, NULL);
	/* Snapshots outlive a box removed without --data, and are still that
	 * name's to list. */
	if ((!names || !*names) && !box_known(box))
		kb_die("there is no box named %s", box);
	if (json)
		kb_buf_str(&j, "[");
	for (char **s = names; s && *s; s++) {
		char *p = kb_path_join(dir, *s);
		struct stat st;

		if (lstat(p, &st) != 0 || !S_ISDIR(st.st_mode)) {
			free(p);
			continue;
		}
		if (json) {
			kb_buf_str(&j, n ? ",{\"tag\":" : "{\"tag\":");
			json_text(&j, *s);
			kb_buf_printf(&j, ",\"time\":%lld,\"bytes\":%llu}",
				      (long long)st.st_ctime, dir_bytes(p));
		} else {
			printf("  %-24s %8s\n", *s, kb_human_size(dir_bytes(p)));
		}
		n++;
		free(p);
	}
	if (json) {
		kb_buf_str(&j, "]\n");
		fputs(j.p, stdout);
		kb_buf_free(&j);
	} else if (!n) {
		printf("%s has no snapshots\n", box);
	}
	kb_strv_free(names);
	free(dir);
	return 0;
}

/* ── bases ─────────────────────────────────────────────────────────────── */

int box_bases_load(BoxBase *out, int max)
{
	const char *path = getenv("KDOS_BASES");
	char *text, *line, *save = NULL;
	int n = 0;

	text = kb_read_whole(path && *path ? path : BASES_PATH, NULL);
	if (!text)
		return -1;
	for (line = strtok_r(text, "\n", &save); line && n < max;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[4], *sv = NULL;
		int nf = 0;

		if (*line == '#')
			continue;
		for (char *t = strtok_r(line, "\t", &sv); t && nf < 4;
		     t = strtok_r(NULL, "\t", &sv))
			f[nf++] = t;
		/* A row cut short names no reference, and a name offered
		 * without one is a button that can only fail. */
		if (nf < 4)
			continue;
		memset(&out[n], 0, sizeof(out[n]));
		kb_strlcpy(out[n].id, f[0], sizeof(out[n].id));
		kb_strlcpy(out[n].title, f[1], sizeof(out[n].title));
		out[n].bytes = strtoull(f[2], NULL, 10);
		kb_strlcpy(out[n].ref, f[3], sizeof(out[n].ref));
		n++;
	}
	free(text);
	return n;
}

/* `ref` as a line of the local store's listing. */
static int listed(const char *images, const char *ref)
{
	char want[320];

	snprintf(want, sizeof(want), "\n%s\n", ref);
	return images && strstr(images, want) != NULL;
}

/* The k-th tab-separated field of the line at `s`, into `out`. */
static void field(const char *s, int k, char *out, size_t n)
{
	size_t l;

	while (k-- > 0) {
		s += strcspn(s, "\t\n");
		if (*s == '\t')
			s++;
	}
	l = strcspn(s, "\t\n");
	snprintf(out, n, "%.*s", (int)l, s);
}

/*
 * `kdos-box bases [--json]`: what `base=` can name here. The distributions
 * are the shipped list (BASES_PATH); `bytes` is what one downloads,
 * compressed. The packs are kdos-packd's, none when it is not running. The
 * images are the store's, built on this machine. A box can be the base of
 * another: `clone` is "full" when `kdos-box clone` copies what the box wrote
 * and "software" when it copies the base and the settings alone.
 *
 * A podman that fails leaves `present` false on every distribution and no
 * images, says so on stderr and exits 1, as `list` does.
 */
int cmd_box_bases(int json)
{
	static const char *const LANES[] = { "pack", "store", "distrobox" };
	BoxBase *b = kb_calloc(64, sizeof(*b));
	int nb = box_bases_load(b, 64), n, failed, have_cat;
	KbArgv a = {0};
	KbBuf im = {0}, j = {0};
	char pdir[MAX_LINE], err[256];
	char *packs, **names;

	if (nb < 0) {
		kb_warn("%s: cannot read the distributions",
			getenv("KDOS_BASES") ? getenv("KDOS_BASES") : BASES_PATH);
		nb = 0;
	}
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "images");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Repository}}:{{.Tag}}");
	kb_argv_end(&a);
	kb_buf_str(&im, "\n");
	failed = kb_run_capture_buf(&a, &im) != 0;
	if (im.p[im.n - 1] != '\n')
		kb_buf_str(&im, "\n");
	kb_buf_add(&im, "", 0);

	if (json)
		kb_buf_str(&j, "{\"distributions\":[");
	else if (nb)
		printf("%-12s %-22s %9s  %s\n", "ID", "DISTRIBUTION",
		       "DOWNLOAD", "base=");
	for (int i = 0; i < nb; i++) {
		int here = listed(im.p, b[i].ref);

		if (!json) {
			printf("%-12s %-22s %9s  image:%s\n", b[i].id, b[i].title,
			       here ? "here" : kb_human_size(b[i].bytes),
			       b[i].ref);
			continue;
		}
		kb_buf_str(&j, i ? ",{\"id\":" : "{\"id\":");
		json_text(&j, b[i].id);
		kb_buf_str(&j, ",\"title\":");
		json_text(&j, b[i].title);
		kb_buf_str(&j, ",\"base\":");
		{
			char base[300];

			snprintf(base, sizeof(base), "image:%s", b[i].ref);
			json_text(&j, base);
		}
		kb_buf_printf(&j, ",\"bytes\":%llu,\"present\":%s}", b[i].bytes,
			      here ? "true" : "false");
	}
	free(b);

	/* A `data` pack holds files an application reads and no root a box
	 * could start from. */
	if (json)
		kb_buf_str(&j, "],\"packs\":[");
	packs = pack_list();
	n = 0;
	for (char *line = packs, *nl; line && *line; line = nl) {
		char id[128], ver[64], kind[32], base[160];

		nl = strchr(line, '\n');
		if (nl)
			nl++;
		field(line, 0, id, sizeof(id));
		field(line, 1, ver, sizeof(ver));
		field(line, 2, kind, sizeof(kind));
		if (!id[0] || !strcmp(kind, "data"))
			continue;
		snprintf(base, sizeof(base), "pack:%s", id);
		if (!json) {
			printf("%s%-12s %-22s %9s  %s\n", n++ ? "" : "\n", kind,
			       ver, "here", base);
			continue;
		}
		kb_buf_str(&j, n++ ? ",{\"id\":" : "{\"id\":");
		json_text(&j, id);
		kb_buf_str(&j, ",\"version\":");
		json_text(&j, ver);
		kb_buf_str(&j, ",\"kind\":");
		json_text(&j, kind);
		kb_buf_str(&j, ",\"base\":");
		json_text(&j, base);
		kb_buf_str(&j, "}");
	}
	free(packs);

	have_cat = cat_load(NULL, err, sizeof(err)) == 0;
	if (json)
		kb_buf_str(&j, "],\"images\":[");
	n = 0;
	for (char *line = im.p + 1, *nl; *line; line = nl) {
		const CatPack *cp;
		char id[CAT_ID_MAX], base[CAT_ID_MAX + 16], *c;

		nl = strchr(line, '\n');
		*nl++ = '\0';
		if (strncmp(line, "localhost/" STORE_IMG_PREFIX,
			    sizeof("localhost/" STORE_IMG_PREFIX) - 1))
			continue;
		kb_strlcpy(id, line + sizeof("localhost/" STORE_IMG_PREFIX) - 1,
			   sizeof(id));
		if ((c = strchr(id, ':')))
			*c = '\0';
		cp = have_cat ? cat_find(id) : NULL;
		snprintf(base, sizeof(base), "image:" STORE_IMG_PREFIX "%s", id);
		if (!json) {
			printf("%s%-12s %-22s %9s  %s\n", n++ ? "" : "\n",
			       "image", cp ? cp->name : id, "here", base);
			continue;
		}
		kb_buf_str(&j, n++ ? ",{\"id\":" : "{\"id\":");
		json_text(&j, id);
		kb_buf_str(&j, ",\"title\":");
		json_text(&j, cp && cp->name[0] ? cp->name : id);
		kb_buf_str(&j, ",\"kind\":");
		json_text(&j, cp ? cp->kind : "app");
		kb_buf_str(&j, ",\"base\":");
		json_text(&j, base);
		kb_buf_str(&j, "}");
	}
	if (have_cat)
		cat_free();
	kb_buf_free(&im);

	if (json)
		kb_buf_str(&j, "],\"boxes\":[");
	snprintf(pdir, sizeof(pdir), "%s/.config/kdos/boxes", kb_home_dir());
	names = kb_listdir(pdir, NULL);
	n = 0;
	for (char **f = names; f && *f; f++) {
		size_t l = strlen(*f);
		char nm[64];
		Profile p;

		if (l < 6 || l - 5 >= sizeof(nm) || strcmp(*f + l - 5, ".conf"))
			continue;
		memcpy(nm, *f, l - 5);
		nm[l - 5] = '\0';
		if (!box_name_ok(nm))
			continue;
		profile_load(&p, nm);
		if (!p.base[0])
			continue;
		if (!json) {
			printf("%s%-12s %-22s %9s  box:%s\n", n++ ? "" : "\n",
			       "box", p.base, "here", nm);
			continue;
		}
		kb_buf_str(&j, n++ ? ",{\"name\":" : "{\"name\":");
		json_text(&j, nm);
		kb_buf_str(&j, ",\"title\":");
		json_text(&j, p.title);
		kb_buf_str(&j, ",\"base\":");
		json_text(&j, p.base);
		kb_buf_printf(&j, ",\"lane\":\"%s\",\"clone\":\"%s\"}",
			      LANES[box_lane(&p)],
			      box_lane(&p) == BOX_LANE_PACK ? "full" : "software");
	}
	kb_strv_free(names);
	if (json) {
		kb_buf_str(&j, "]}\n");
		fputs(j.p, stdout);
		kb_buf_free(&j);
	}
	if (failed) {
		fflush(stdout);
		kb_warn("podman images failed, so which images are here is not "
			"known");
		return 1;
	}
	return 0;
}
