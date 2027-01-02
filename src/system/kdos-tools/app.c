/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos app — the applications on this machine, and the ones it can build
 * ---------------------------------
 *
 *     $ kdos app search scribus
 *     app.scribus  Graphics  available  364.8M  Box app  Open Source Page Layout ...
 *     $ kdos app install graphics
 *     $ kdos app update --all
 *
 * THE CLI HALF OF THE STORE, over the same catalogue the surface reads. Every
 * verb that builds, removes, exports or imports is `kdos-appbox` run as a
 * child: one implementation, so a command line and a button cannot disagree
 * about what installing means.
 *
 * IT NEVER NAMES A PATH TO A DAEMON. `import` hands kdos-packd a filename
 * inside the daemon's own staging directory and nothing else — that is rule 3,
 * and it is what keeps something reachable from `wheel` from being
 * `mount /dev/sda2 /etc`.
 *
 * WHAT IS INSTALLED IS ASKED ONCE, of `kdos-appbox catalogue`. A second idea
 * of installed-ness here would be a second answer that drifts from the one the
 * store surface draws.
 */

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "kbase.h"
/* The entry writer quotes each field through the same library that reads one,
 * so a command survives the round trip through a file two other programs
 * parse. */
#include "kxdg.h"
#include "kpack.h"
#include "kpkg.h"
#include "kdos-tools.h"

#define APP_MAX 512
/* A pending selection is a person's tick list, not a catalogue dump. */
#define CAT_MAX_PENDING 256

/* ── the verbs ─────────────────────────────────────────────────────────── */

/*
 * Every verb that BUILDS is kdos-appbox run as a child. One implementation, so
 * a command line and a button cannot disagree about what installing means —
 * and kb_proc_verbose, because this is a person at a prompt and podman's own
 * sentence is the diagnosis when a build refuses.
 */
static int appbox_run(const char *verb, const char *arg1, const char *arg2,
		      int nrest, char **rest)
{
	KbArgv a = {0};

	kb_proc_verbose = 1;
	kb_argv_add(&a, "kdos-appbox");
	kb_argv_add(&a, verb);
	if (arg1)
		kb_argv_add(&a, arg1);
	if (arg2)
		kb_argv_add(&a, arg2);
	for (int i = 0; i < nrest; i++)
		kb_argv_add(&a, rest[i]);
	kb_argv_end(&a);
	return kb_run_tty(&a);
}

/*
 * THE CATALOGUE IS ASKED ONCE, of `kdos-appbox catalogue`, and its answer
 * already carries the install state. A second idea of installed-ness here
 * would be a second answer that drifts from the one the store surface draws.
 *
 * Tab-separated: id, name, category, bytes, parent, state, tagline, and how
 * it installs (`box`, or `proprietary` for a row whose vendor's licence
 * governs it). A row that ends in neither is a `box` row.
 */
#define CAT_FIELDS 8
#define CAT_FIELDS_MIN 7

static char *catalogue_text(void)
{
	KbArgv a = {0};
	KbBuf out = {0};

	kb_argv_add(&a, "kdos-appbox");
	kb_argv_add(&a, "catalogue");
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0 || !out.p) {
		kb_buf_free(&out);
		return NULL;
	}
	return out.p;
}

static int split_row(char *line, char *f[CAT_FIELDS])
{
	/* The method is read off the end first, so a tagline that holds a tab
	 * keeps it and is never taken for the method. */
	char *last = strrchr(line, '\t');
	char *method = (char *)"box";
	int n = 0;

	if (last && (!strcmp(last + 1, "box") ||
		     !strcmp(last + 1, "proprietary"))) {
		*last = 0;
		method = last + 1;
	}
	f[n++] = line;
	for (char *p = line; *p && n < CAT_FIELDS_MIN; p++)
		if (*p == '\t') {
			*p = 0;
			f[n++] = p + 1;
		}
	if (n == CAT_FIELDS_MIN)
		f[n++] = method;
	return n;
}

/*
 * THE WORDS DISCOVER USES. Every application a person can install is labelled
 * by how it installs, and a terminal says the same words as the button: a
 * catalogue row is a "Box app", built on this computer in a container of its
 * own, and one under its vendor's licence says so too.
 */
static const char *method_label(const char *method)
{
	return !strcmp(method, "proprietary") ? KDT_METHOD_BOX_PROPRIETARY
					      : KDT_METHOD_BOX;
}

/* `s` padded to `width` columns, counting a UTF-8 character as one. */
static void put_padded(const char *s, int width)
{
	int cols = 0;

	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		if ((*p & 0xC0) != 0x80)
			cols++;
	fputs(s, stdout);
	for (; cols < width; cols++)
		putchar(' ');
}

static void cat_row_print(char *f[CAT_FIELDS])
{
	printf("  %-22s %-12s %-10s %9s  ", f[0], f[2], f[5],
	       kb_human_size(strtoull(f[3], NULL, 10)));
	put_padded(method_label(f[7]), KDT_METHOD_WIDTH);
	printf("  %s\n", f[6]);
}

/* A box of the lanes no catalogue row describes: `deb.<package>`, a Debian
 * package, and `appimage.<id>`, an AppImage. */
static int lane_box(const char *name)
{
	return !strncmp(name, "deb.", 4) || !strncmp(name, "appimage.", 9);
}

/*
 * THE BOXES OF THOSE LANES. Discover's kdos-store installs a Debian package
 * the catalogue does not name into a box of its own, and an AppImage is
 * installed from its file; `kdos-box list --json` is where they are, the
 * same answer Discover's Installed page reads. A box described but not yet
 * created is not installed. Returns the rows printed.
 */
static int lane_rows(void)
{
	KbArgv a = {0};
	KbBuf out = {0};
	const char *p;
	int n = 0;

	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "list");
	kb_argv_add(&a, "--json");
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0 || !out.p) {
		kb_buf_free(&out);
		return 0;
	}
	/* Box names are safe ids — no quote, no backslash — so a name field
	 * ends at the next quote, and each object's fields stay in order. */
	for (p = out.p; (p = strstr(p, "{\"name\":\"")); ) {
		const char *nm = p + 9, *end = strchr(nm, '"');
		const char *next = strstr(nm, "{\"name\":");
		const char *st = strstr(nm, "\"state\":\"");
		const char *dk = strstr(nm, "\"disk\":");
		char *f[CAT_FIELDS], id[96], bytes[32], what[160];

		if (!end)
			break;
		p = end;
		if (!lane_box(nm))
			continue;
		if ((size_t)(end - nm) >= sizeof(id) || !st ||
		    (next && st > next) || !strncmp(st + 9, "not created", 11))
			continue;
		snprintf(id, sizeof(id), "%.*s", (int)(end - nm), nm);
		snprintf(bytes, sizeof(bytes), "%llu",
			 dk && (!next || dk < next)
				 ? strtoull(dk + 7, NULL, 10) : 0ULL);
		if (!strncmp(id, "deb.", 4))
			snprintf(what, sizeof(what), "the Debian package %s, "
				 "from Discover", id + 4);
		else
			snprintf(what, sizeof(what), "an AppImage, installed "
				 "from its file");
		f[0] = id;
		f[2] = !strncmp(id, "deb.", 4) ? "Debian" : "AppImage";
		f[3] = bytes;
		f[5] = "installed";
		f[6] = what;
		f[7] = "box";
		cat_row_print(f);
		n++;
	}
	kb_buf_free(&out);
	return n;
}

/*
 * WHICH INSTALLED BOXES ARE OUT OF DATE, asked once of `kdos-appbox catalogue
 * --updates`: one `<id> TAB <built> TAB <wanted>` line each. The text is
 * returned whole and an id is looked up in it as a whole first field, so the
 * answer is the store's own and nothing here judges a digest.
 */
static char *updates_text(void)
{
	KbArgv a = {0};
	KbBuf out = {0};

	kb_argv_add(&a, "kdos-appbox");
	kb_argv_add(&a, "catalogue");
	kb_argv_add(&a, "--updates");
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0 || !out.p) {
		kb_buf_free(&out);
		return NULL;
	}
	return out.p;
}

static int listed_first(const char *text, const char *id)
{
	size_t l = strlen(id);

	for (const char *p = text; p && *p; ) {
		if (!strncmp(p, id, l) && p[l] == '\t')
			return 1;
		p = strchr(p, '\n');
		if (p)
			p++;
	}
	return 0;
}

/*
 * `--all` is every row; the default is what is INSTALLED. The whole catalogue
 * printed whenever somebody types `kdos app list` buries the handful they
 * actually have. Both end with the Debian lane's boxes, which are installed
 * or absent. An installed box the catalogue would build differently today
 * reads `update`, which `kdos app update` acts on.
 */
static int cmd_list(int all)
{
	char *text = catalogue_text(), *line, *save;
	char *stale = updates_text();
	int n = 0;

	if (!text) {
		fprintf(stderr, "kdos app: no catalogue — is kdos-appbox "
				"installed?\n");
		return 2;
	}
	printf("  %-22s %-12s %-10s %9s  %s\n", "ID", "CATEGORY", "STATE",
	       "SIZE~", "METHOD");
	for (line = strtok_r(text, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[CAT_FIELDS];

		if (split_row(line, f) < CAT_FIELDS)
			continue;
		if (!all && strcmp(f[5], "installed"))
			continue;
		if (!strcmp(f[5], "installed") && listed_first(stale, f[0]))
			f[5] = "update";
		cat_row_print(f);
		n++;
	}
	n += lane_rows();
	if (!n)
		printf("  nothing%s\n",
		       all ? "" : " installed — `kdos app list --all`");
	free(text);
	free(stale);
	return 0;
}

/*
 * THE CHAIN AN INSTALL STILL HAS TO BUILD. `kdos-appbox catalogue --chain`
 * is every base and runtime row, tab-separated: id, bytes, parent, and
 * `built` or `absent`. A first install on a base builds the base and its
 * runtime too, so the size a person is told counts every absent row up the
 * application's chain — the same sum Discover adds to its estimate. The walk
 * stops after 16 rows, where kdos-appbox refuses a chain, and at a row the
 * listing does not name. `names` gets the absent ids, nearest first.
 */
#define CHAIN_ROWS 64
#define CHAIN_DEPTH 16

static unsigned long long chain_unbuilt(const char *parent, char *names,
					size_t cap)
{
	KbArgv a = {0};
	KbBuf out = {0};
	char *id[CHAIN_ROWS], *up[CHAIN_ROWS], *line, *save;
	unsigned long long bytes[CHAIN_ROWS], sum = 0;
	int built[CHAIN_ROWS], n = 0;
	size_t used = 0;

	names[0] = 0;
	kb_argv_add(&a, "kdos-appbox");
	kb_argv_add(&a, "catalogue");
	kb_argv_add(&a, "--chain");
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0 || !out.p) {
		kb_buf_free(&out);
		return 0;
	}
	for (line = strtok_r(out.p, "\n", &save); line && n < CHAIN_ROWS;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[4];
		int k = 0;

		f[k++] = line;
		for (char *p = line; *p && k < 4; p++)
			if (*p == '\t') {
				*p = 0;
				f[k++] = p + 1;
			}
		if (k < 4)
			continue;
		id[n] = f[0];
		bytes[n] = strtoull(f[1], NULL, 10);
		up[n] = f[2];
		built[n] = !strcmp(f[3], "built");
		n++;
	}
	for (int depth = 0; depth < CHAIN_DEPTH && strcmp(parent, "-");
	     depth++) {
		int r = -1;

		for (int i = 0; i < n && r < 0; i++)
			if (!strcmp(id[i], parent))
				r = i;
		if (r < 0)
			break;
		if (!built[r]) {
			sum += bytes[r];
			if (used < cap)
				used += (size_t)snprintf(names + used,
							 cap - used, "%s%s",
							 used ? " and " : "",
							 id[r]);
		}
		parent = up[r];
	}
	kb_buf_free(&out);
	return sum;
}

/* A name `kdos app` does not know may be a port: this catalogue holds the
 * applications built in a box, and everything native installs through
 * `kdos update install`. */
static void port_hint(FILE *o, const char *name)
{
	fprintf(o, "  a port by that name: `kdos update install --dry-run %s` "
		"shows what installing it takes\n", name);
}

static int cmd_search(const char *q)
{
	char *text = catalogue_text(), *line, *save;
	int n = 0;

	if (!text)
		return 2;
	for (line = strtok_r(text, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[CAT_FIELDS];

		if (split_row(line, f) < CAT_FIELDS)
			continue;
		if (!strcasestr(f[0], q) && !strcasestr(f[1], q) &&
		    !strcasestr(f[2], q) && !strcasestr(f[6], q))
			continue;
		cat_row_print(f);
		n++;
	}
	free(text);
	if (!n) {
		printf("  nothing matches '%s'\n", q);
		port_hint(stdout, q);
		return 1;
	}
	return 0;
}

/*
 * THE SIZE IS LABELLED AN ESTIMATE, here and on every surface. What apt
 * resolves on the day depends on the snapshot, and shared runtime layers are
 * counted once on disk however many applications name them — a number
 * presented as fact that the install then contradicts is worse than none.
 * An application not yet installed adds the base and runtime rows its
 * install would build first, named, because on a fresh machine they are
 * most of the bytes.
 */
static int cmd_info(const char *id)
{
	char *text = catalogue_text(), *line, *save;
	int found = 0;

	if (!text)
		return 2;
	for (line = strtok_r(text, "\n", &save); line && !found;
	     line = strtok_r(NULL, "\n", &save)) {
		char *f[CAT_FIELDS];

		if (split_row(line, f) < CAT_FIELDS || strcmp(f[0], id))
			continue;
		found = 1;
		printf("%s\n", f[0]);
		printf("  name        %s\n", f[1]);
		printf("  category    %s\n", f[2]);
		printf("  method      %s\n", method_label(f[7]));
		printf("  state       %s\n", f[5]);
		printf("  built on    %s\n", f[4]);
		unsigned long long own = strtoull(f[3], NULL, 10), extra = 0;
		char chain[256];

		if (strcmp(f[5], "installed"))
			extra = chain_unbuilt(f[4], chain, sizeof(chain));
		if (extra)
			printf("  size        %s (an estimate), %s with %s, "
			       "which this computer has not built\n",
			       kb_human_size(own), kb_human_size(own + extra),
			       chain);
		else
			printf("  size        %s (an estimate)\n",
			       kb_human_size(own));
		if (f[6][0])
			printf("  %s\n", f[6]);
	}
	free(text);
	if (!found) {
		fprintf(stderr, "kdos app: %s is not in the catalogue\n", id);
		port_hint(stderr, id);
		return 1;
	}
	return 0;
}

/*
 * WHAT THE INSTALLER CHOSE, OFFERED RATHER THAN BUILT. kinstall writes the
 * ticked set here on every install that chose applications, and builds none
 * of it: kdos-appbox has no target root, so anything it made during the
 * install would land in the live session and end with the medium. Building
 * is minutes of apt and belongs to a person who asked for it now.
 *
 * The file is cleared only on a CLEAN run. A partial one leaves it, so a
 * second attempt does the rest rather than forgetting what was wanted.
 * Cleared is removed when the directory allows it (root) and emptied when
 * it does not: kinstall hands the file to the account it creates, and
 * /var/lib/kdos is root's, so the person can write the file and not unlink
 * it. An empty file is nothing pending, to this command, the first-login
 * notice and Discover alike.
 */
#define PENDING_PATH "/var/lib/kdos/apps-pending"

static int cmd_pending(void)
{
	char buf[8192];
	char *argv[CAT_MAX_PENDING];
	char *line, *save;
	int n = 0, rc;

	if (kb_read_file(PENDING_PATH, buf, sizeof(buf)) <= 0) {
		printf("nothing pending\n");
		return 0;
	}
	for (line = strtok_r(buf, "\n", &save); line && n < CAT_MAX_PENDING;
	     line = strtok_r(NULL, "\n", &save)) {
		while (*line == ' ' || *line == '\t')
			line++;
		if (!*line || *line == '#')
			continue;
		line[strcspn(line, " \t\r")] = 0;
		argv[n++] = line;
	}
	if (!n) {
		printf("nothing pending\n");
		return 0;
	}
	printf("==> %d chosen during installation\n", n);
	rc = appbox_run("install", NULL, NULL, n, argv);
	if (rc == 0) {
		if (unlink(PENDING_PATH) != 0 && truncate(PENDING_PATH, 0) != 0)
			fprintf(stderr, "kdos app: %s could not be cleared (%s); "
				"remove it as root\n", PENDING_PATH,
				strerror(errno));
	} else
		fprintf(stderr, "kdos app: %s kept — run `kdos app install "
				"--pending` again for the rest\n", PENDING_PATH);
	return rc;
}

static char *user_table(void)
{
	char *p = kb_calloc(1, 512);
	const char *data = getenv("XDG_DATA_HOME");
	if (data && *data)
		snprintf(p, 512, "%s/kdos/alien-apps", data);
	else
		snprintf(p, 512, "%s/.local/share/kdos/alien-apps", kb_home_dir());
	return p;
}

/*
 * The click that installs is the click that opens. The user's name-to-command
 * table, written by genlaunchers, names what to run: `name`, `command`, then
 * the optional `pack` and `launcher` columns. A row is the id's when its
 * pack column — cut at the next tab, since a launcher column may follow — is
 * the id.
 *
 * A ROW WITH A LAUNCHER IS RUN THE WAY ITS MENU ENTRY RUNS IT, `kdos-appbox
 * -b <pack> -l <launcher> run <command>`: the shim in `~/.local/bin` is not
 * written for a name the host already carries, and the launcher id is what
 * the window's app id must be for the Task Manager to match it. Of several
 * launchers, the one whose launcher id is the pack id (a pack's only one) or
 * whose name is the id less `app.` goes first, the names compared without
 * their `-` and `_`: app.sonicpi's own launcher is `sonic-pi`, and without
 * the match whichever of its rows the table lists first, Pure Data's or
 * SuperCollider's IDE, opens in its place.
 * A command row, which has no launcher, runs through its shim.
 */
#define LAUNCH_ROW 512

/* `a` and `b` equal once every `-` and `_` is left out of both. */
static int same_name(const char *a, const char *b)
{
	for (;;) {
		while (*a == '-' || *a == '_')
			a++;
		while (*b == '-' || *b == '_')
			b++;
		if (*a != *b)
			return 0;
		if (!*a)
			return 1;
		a++;
		b++;
	}
}

/*
 * A BOX OF THOSE LANES IS LAUNCHED BY ITS OWN ENTRY. It is in no
 * catalogue row and no launcher table: the store wrote the box's launcher as
 * `<data>/applications/<box>.desktop`, and its Exec is the launch, through
 * kdos-appbox and nothing else. A box with no such entry is not installed, or
 * is a command; neither is launched.
 */
static int launch_lane(const char *id)
{
	const char *data = getenv("XDG_DATA_HOME");
	char path[512], store[LAUNCH_ROW];
	const char *w[64];
	const char *exec;
	KxdgEntry e;
	KbArgv a = {0};
	int nw;

	if (data && *data)
		snprintf(path, sizeof(path), "%s/applications/%s.desktop", data,
			 id);
	else
		snprintf(path, sizeof(path), "%s/.local/share/applications/"
			 "%s.desktop", kb_home_dir(), id);
	if (kxdg_load(&e, path, "Desktop Entry") != 0) {
		if (!strncmp(id, "deb.", 4))
			fprintf(stderr, "kdos app: %s is not installed — "
					"`kdos app install deb:%s` installs "
					"it\n", id, id + 4);
		else
			fprintf(stderr, "kdos app: %s is not installed — "
					"`kdos app install appimage:<file>` "
					"installs it from its file\n", id);
		return 1;
	}
	exec = kxdg_get(&e, "Exec", "");
	nw = kxdg_exec_split(exec, NULL, 0, store, sizeof(store), w, 64);
	if (nw < 1 || strcmp(kb_basename(w[0]), "kdos-appbox")) {
		fprintf(stderr, "kdos app: %s's launcher %s does not run "
				"kdos-appbox\n", id, path);
		kxdg_free(&e);
		return 1;
	}
	kb_argv_add(&a, "kdos-appbox");
	for (int i = 1; i < nw && a.n < KB_MAX_ARGV - 1; i++)
		kb_argv_add(&a, w[i]);
	kb_argv_end(&a);
	kxdg_free(&e);
	execvp(a.v[0], (char *const *)a.v);
	fprintf(stderr, "kdos app: cannot run kdos-appbox: %s\n",
		strerror(errno));
	return 1;
}

static int cmd_launch(const char *id)
{
	char *text = catalogue_text(), *line, *save;
	char state[32] = "";
	char *ut, *buf;
	char best[LAUNCH_ROW] = "", gui[LAUNCH_ROW] = "", any[LAUNCH_ROW] = "";
	const char *want = !strncmp(id, "app.", 4) ? id + 4 : id;
	char path[512];
	char *f[4];
	int nf = 0;

	if (!text)
		return 2;
	for (line = strtok_r(text, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *c[CAT_FIELDS];

		if (split_row(line, c) < CAT_FIELDS || strcmp(c[0], id))
			continue;
		kb_strlcpy(state, c[5], sizeof(state));
		break;
	}
	free(text);
	if (!state[0] && lane_box(id))
		return launch_lane(id);
	if (!state[0]) {
		fprintf(stderr, "kdos app: %s is not in the catalogue\n", id);
		return 1;
	}
	if (strcmp(state, "installed")) {
		char *one[1];
		int rc;

		one[0] = (char *)id;
		rc = appbox_run("install", NULL, NULL, 1, one);
		if (rc != 0)
			return rc;
	}

	ut = user_table();
	buf = kb_calloc(1, 1 << 18);
	if (kb_read_file(ut, buf, 1 << 18) > 0)
		for (line = strtok_r(buf, "\n", &save); line;
		     line = strtok_r(NULL, "\n", &save)) {
			char row[LAUNCH_ROW], *r[4];
			int n = 0;

			if (*line == '#' || strlen(line) >= sizeof(row))
				continue;
			kb_strlcpy(row, line, sizeof(row));
			r[n++] = row;
			for (char *p = row; *p && n < 4; p++)
				if (*p == '\t') {
					*p = 0;
					r[n++] = p + 1;
				}
			if (n < 3 || strcmp(r[2], id) || !*r[0])
				continue;
			if (!any[0])
				kb_strlcpy(any, line, sizeof(any));
			if (n < 4 || !*r[3])
				continue;
			if (!gui[0])
				kb_strlcpy(gui, line, sizeof(gui));
			if (!best[0] && (!strcmp(r[3], id) || same_name(r[0], want)))
				kb_strlcpy(best, line, sizeof(best));
		}
	free(buf);
	free(ut);
	if (!best[0])
		kb_strlcpy(best, gui[0] ? gui : any, sizeof(best));
	if (!best[0]) {
		fprintf(stderr, "kdos app: %s carries no launcher — it is a "
				"command; see `kdos app info %s`\n", id, id);
		return 1;
	}
	f[nf++] = best;
	for (char *p = best; *p && nf < 4; p++)
		if (*p == '\t') {
			*p = 0;
			f[nf++] = p + 1;
		}
	if (nf == 4 && *f[3]) {
		KbArgv a = {0};
		char store[LAUNCH_ROW];
		const char *w[64];
		int nw;

		kb_argv_add(&a, "kdos-appbox");
		kb_argv_add(&a, "-b");
		kb_argv_add(&a, f[2]);
		kb_argv_add(&a, "-l");
		kb_argv_add(&a, f[3]);
		kb_argv_add(&a, "run");
		/* The command column is an Exec value, quoted per word by
		 * genlaunchers: split it the way an Exec is read, or a quoted
		 * path keeps its quotes and `sh -c "…"` falls into fragments.
		 * No file is picked, so every field code vanishes. */
		nw = kxdg_exec_split(f[1], NULL, 0, store, sizeof(store), w, 64);
		for (int i = 0; i < nw && a.n < KB_MAX_ARGV - 1; i++)
			kb_argv_add(&a, w[i]);
		if (a.n == 6)
			kb_argv_add(&a, f[0]);
		kb_argv_end(&a);
		execvp(a.v[0], (char *const *)a.v);
		fprintf(stderr, "kdos app: cannot run kdos-appbox: %s\n",
			strerror(errno));
		return 1;
	}
	snprintf(path, sizeof(path), "%s/.local/bin/%s", kb_home_dir(), f[0]);
	execl(path, f[0], (char *)NULL);
	fprintf(stderr, "kdos app: cannot run %s: %s\n", path, strerror(errno));
	return 1;
}

/* ── kdos app tui ───────────────────────────────────────────────────────
 *
 * A TERMINAL PROGRAM BECOMES AN APPLICATION, without anybody editing a file
 * by hand. Everything the catalogue's own entries carry, written the way the
 * spec says to write it: `Terminal=true`, an `Exec` quoted per field rather
 * than concatenated, and the two KDOS keys that say how the window should
 * open.
 *
 * `X-KDOS-TUI=true` IS WHAT `rm` CHECKS. This command deletes only a file it
 * wrote — a slug is a person's word and the same word can name an entry the
 * image shipped, so the marker is what keeps `kdos app tui rm` from being a
 * way to delete somebody else's application.
 *
 * AND THE SLUG IS PREFIXED for the other half of that: a file called
 * `mc.desktop` in the user's directory SHADOWS the one in `/usr/share`, so a
 * name that happened to collide would take the shipped entry off the menu
 * rather than adding a row beside it.
 */
#define TUI_PREFIX "kdos-tui-"

/* The whole command's usage, which every wrong shape here answers with. */
static int usage(void);

/* ~/.local/share/applications, made if it is not there — the same directory
 * `genlaunchers --user` writes into, and the one XDG says a person's own
 * entries live in. */
static char *tui_dir(void)
{
	const char *xdg = getenv("XDG_DATA_HOME");
	char *base = xdg && *xdg ? kb_strdup(xdg)
				 : kb_path_join(kb_home_dir(), ".local/share");
	char *dir = kb_path_join(base, "applications");

	free(base);
	kb_mkdir_p(dir);
	return dir;
}

/*
 * A DISPLAY NAME BECOMES A FILENAME. Lower case, and anything that is not a
 * letter or a digit becomes one dash — a filename with a space in it is a
 * filename half the tools that read this directory will hand to a shell.
 */
static int tui_slug(const char *name, char *out, size_t n)
{
	size_t o = 0;
	int last_dash = 1;	/* so a leading run produces nothing */

	for (const char *p = name; *p && o + 1 < n; p++) {
		unsigned char c = (unsigned char)*p;

		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
		    (c >= '0' && c <= '9')) {
			out[o++] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
			last_dash = 0;
			continue;
		}
		if (last_dash)
			continue;
		out[o++] = '-';
		last_dash = 1;
	}
	while (o && out[o - 1] == '-')
		o--;
	out[o] = '\0';
	return o > 0;
}

/*
 * THE EXEC LINE, QUOTED PER FIELD AND NEVER CONCATENATED.
 *
 * The command is split by the library that READS an Exec and each word is
 * quoted by the one that writes one, so a path with a space in it survives the
 * round trip through a file two other programs parse.
 *
 * `%` IS DOUBLED. A percent begins a field code in an Exec line, so a literal
 * one has to be `%%` — `kxdg_exec_quote` does not do it, because it is
 * quoting a word rather than writing an Exec, and a filename with a percent in
 * it would otherwise reach the launcher as half a field code.
 */
static int tui_exec(const char *cmd, char *out, size_t n)
{
	char store[1024];
	const char *av[32];
	int argc = kxdg_exec_split(cmd, NULL, -1, store, sizeof(store), av, 32);
	size_t o = 0;

	if (argc <= 0)
		return 0;
	for (int i = 0; i < argc; i++) {
		char q[512];

		if (kxdg_exec_quote(av[i], q, sizeof(q)) != 0)
			return 0;
		for (const char *p = q; *p; p++) {
			if (o + 3 >= n)
				return 0;
			if (*p == '%')
				out[o++] = '%';
			out[o++] = *p;
		}
		if (i + 1 < argc) {
			if (o + 2 >= n)
				return 0;
			out[o++] = ' ';
		}
	}
	out[o] = '\0';
	return 1;
}

/* True when this file is one this command wrote. */
static int tui_ours(const char *path, char *name, size_t nn)
{
	KxdgEntry e = { 0 };
	int ours;

	if (kxdg_load(&e, path, "Desktop Entry") != 0)
		return 0;
	ours = kxdg_bool(&e, "X-KDOS-TUI", 0);
	if (ours && name)
		snprintf(name, nn, "%s", kxdg_get(&e, "Name", ""));
	kxdg_free(&e);
	return ours;
}

static int tui_add(int argc, char **argv)
{
	const char *name = NULL, *cmd = NULL;
	const char *icon = "system-run", *cat = "Utility";
	char slug[128], exec[2048], path[1024];
	char *dir;
	FILE *f;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--icon") && i + 1 < argc) {
			icon = argv[++i];
		} else if (!strcmp(argv[i], "--category") && i + 1 < argc) {
			cat = argv[++i];
		} else if (argv[i][0] == '-') {
			return usage();
		} else if (!name) {
			name = argv[i];
		} else if (!cmd) {
			cmd = argv[i];
		} else {
			return usage();
		}
	}
	if (!name || !cmd)
		return usage();
	if (!tui_slug(name, slug, sizeof(slug))) {
		fprintf(stderr, "kdos app tui: '%s' has no letters or digits "
				"to make a filename from\n", name);
		return 2;
	}
	if (!tui_exec(cmd, exec, sizeof(exec))) {
		fprintf(stderr, "kdos app tui: cannot write '%s' as an Exec "
				"line\n", cmd);
		return 2;
	}

	dir = tui_dir();
	snprintf(path, sizeof(path), "%s/" TUI_PREFIX "%s.desktop", dir, slug);
	free(dir);

	f = fopen(path, "we");
	if (!f) {
		fprintf(stderr, "kdos app tui: %s: %s\n", path,
			strerror(errno));
		return 1;
	}
	fprintf(f, "[Desktop Entry]\n");
	fprintf(f, "Type=Application\n");
	fprintf(f, "Name=%s\n", name);
	fprintf(f, "Exec=%s\n", exec);
	fprintf(f, "Icon=%s\n", icon);
	fprintf(f, "Terminal=true\n");
	fprintf(f, "Categories=%s;\n", cat);
	fprintf(f, "X-KDOS-TUI=true\n");
	fclose(f);

	printf("%s%s\n", TUI_PREFIX, slug);
	return 0;
}

static int tui_rm(const char *slug)
{
	char *dir = tui_dir();
	char path[1024];

	if (strchr(slug, '/')) {
		free(dir);
		fprintf(stderr, "kdos app tui: a slug is a name, not a path\n");
		return 2;
	}
	/* Either spelling: what `add` printed, or the same without the prefix
	 * it added — a person reading `ls` sees the whole filename. */
	if (!strncmp(slug, TUI_PREFIX, sizeof(TUI_PREFIX) - 1))
		snprintf(path, sizeof(path), "%s/%s.desktop", dir, slug);
	else
		snprintf(path, sizeof(path), "%s/" TUI_PREFIX "%s.desktop",
			 dir, slug);
	free(dir);

	if (!tui_ours(path, NULL, 0)) {
		fprintf(stderr, "kdos app tui: %s is not one this command "
				"wrote\n", path);
		return 2;
	}
	if (unlink(path) != 0) {
		fprintf(stderr, "kdos app tui: %s: %s\n", path,
			strerror(errno));
		return 1;
	}
	return 0;
}

static int tui_ls(void)
{
	char *dir = tui_dir();
	DIR *d = opendir(dir);
	struct dirent *e;
	int n = 0;

	if (!d) {
		free(dir);
		return 0;
	}
	while ((e = readdir(d))) {
		char path[1024], name[256];
		size_t len = strlen(e->d_name);

		if (len < 9 || strcmp(e->d_name + len - 8, ".desktop"))
			continue;
		snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
		if (!tui_ours(path, name, sizeof(name)))
			continue;
		printf("%-32.*s  %s\n", (int)(len - 8), e->d_name, name);
		n++;
	}
	closedir(d);
	free(dir);
	/* The setup.tui route opens this in a window with no shell, so the
	 * empty list says how to add one. */
	if (!n)
		printf("no terminal applications added here\n"
		       "add one in a terminal: kdos app tui add <name> <command>\n");
	return 0;
}

static int cmd_tui(int argc, char **argv)
{
	if (argc < 1)
		return usage();
	if (!strcmp(argv[0], "add"))
		return tui_add(argc - 1, argv + 1);
	if (!strcmp(argv[0], "rm") && argc > 1)
		return tui_rm(argv[1]);
	if (!strcmp(argv[0], "ls"))
		return tui_ls();
	return usage();
}

static int usage(void)
{
	fprintf(stderr,
		"usage: kdos app list [--all]\n"
		"       kdos app search <text>\n"
		"       kdos app info <id>\n"
		"       kdos app groups\n"
		"       kdos app install <id|group|deb:package|appimage:file>...\n"
		"                       [--dry-run]  an AppImage gets a box of\n"
		"                       its own, made from the file\n"
		"       kdos app install --pending  what the installer chose\n"
		"       kdos app launch <id>        install if needed, then run it\n"
		"       kdos app update <id|group|deb:package|appimage:id>... | --all\n"
		"                       [--dry-run]  build again what the\n"
		"                       catalogue would build differently today\n"
		"       kdos app remove <id|group|deb:package|appimage:id>...\n"
		"       kdos app export <file.ktar> <id|group>...\n"
		"       kdos app import <file.ktar> [<id>...]\n"
		"       kdos app tui add <name> <command> [--icon NAME]\n"
		"                       [--category X]\n"
		"       kdos app tui rm <slug> | ls\n"
		"\nInstalling or updating builds the application here, which needs a\n"
		"network. An update keeps the box's profile and its files.\n"
		"An exported set installs offline and is verified at the mount.\n");
	return 2;
}

int kdt_app(int argc, char **argv)
{
	const char *cmd;

	if (argc < 1)
		return usage();
	cmd = argv[0];

	if (!strcmp(cmd, "-h") || !strcmp(cmd, "--help"))
		return usage();

	/*
	 * BEFORE THE DAEMON GATE. `tui` writes a file in this person's own
	 * data directory and asks `kdos-packd` nothing — a verb that needed
	 * the pack daemon to be running, and the caller to be in `wheel`,
	 * before it could add a menu row for `ncdu` would be a verb refused
	 * for a reason that has nothing to do with it.
	 */
	if (!strcmp(cmd, "tui"))
		return cmd_tui(argc - 1, argv + 1);

	/*
	 * NO DAEMON GATE. kdos-packd is needed only by `import`, which is the
	 * one verb that mounts anything; listing what this machine can build
	 * is a file read, and refusing it because a daemon is down would
	 * refuse the store on every machine that has never imported a set.
	 */
	if (!strcmp(cmd, "list"))
		return cmd_list(argc > 1 && !strcmp(argv[1], "--all"));
	if (!strcmp(cmd, "search") && argc > 1)
		return cmd_search(argv[1]);
	if ((!strcmp(cmd, "info") || !strcmp(cmd, "show")) && argc > 1)
		return cmd_info(argv[1]);
	if (!strcmp(cmd, "groups"))
		return appbox_run("catalogue", "--groups", NULL, 0, NULL);
	if (!strcmp(cmd, "launch") && argc > 1)
		return cmd_launch(argv[1]);

	if (!strcmp(cmd, "install") || !strcmp(cmd, "remove")) {
		const char *verb = !strcmp(cmd, "install") ? "install"
							   : "uninstall";
		if (argc > 1 && !strcmp(argv[1], "--pending"))
			return cmd_pending();
		if (argc < 2)
			return usage();
		return appbox_run(verb, NULL, NULL, argc - 1, argv + 1);
	}
	/* `update` keeps the box and its profile and rebuilds its image from
	 * today's catalogue; kdos-appbox decides what is out of date. */
	if (!strcmp(cmd, "update")) {
		if (argc < 2)
			return usage();
		return appbox_run("update", NULL, NULL, argc - 1, argv + 1);
	}
	if ((!strcmp(cmd, "export") || !strcmp(cmd, "import")) && argc > 1)
		return appbox_run(cmd, argv[1], NULL, argc - 2, argv + 2);

	return usage();
}
