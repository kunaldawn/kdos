/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-fetch-app / kdos-fetch-static
 *
 * kdos-fetch-app installs an alien app into an ad-hoc box and gives it a
 * launcher and its commands on the host. kdos-fetch-static drops a checksummed
 * upstream binary into /usr/local/bin.
 *
 * THE BOX IS kdos-box'S: made, installed into, exported from and removed by
 * it. Its launches then take the box's tagged Wayland socket, its colour and
 * its badge, and the box is in the Boxes application like any other. A
 * launcher that ran `distrobox enter` itself would connect to the session's
 * own socket, where KWin offers a linux-dmabuf version that GTK 4 programs of
 * an older GTK crash on.
 *
 * The app name reaching kdos-fetch-app is never part of a script's text: it
 * arrives as a POSITIONAL PARAMETER. Interpolated into a `sh -c` string, a
 * name containing a quote would break out of the quoting and run as the box's
 * root.
 *
 * --remove UNPINS WHAT IT DELETES. The task manager keeps an
 * `applications:` launcher whose desktop file is gone, and draws it as a
 * blank document; so every launcher the remove deleted is taken out of each
 * task manager's General/launchers through plasmashell's scripting
 * (unpin_launchers). Outside a session there is nothing to unpin.
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "kdos-tools.h"
#include "kxdg.h"

#define BOX_DEFAULT   "kdos-debian"
#define IMAGE_DEFAULT "debian:stable"
#define STATIC_DEST   "/usr/local/bin"

/* ──────────────────────────────────────────────────────────────────────── */

/* What `kdos-box install` and `kdos-box create --wait` exit with: a box with
 * no package manager it knows, and one whose first setup did not finish. */
#define NO_PKG_MANAGER 69
#define BOX_UNSET      70

/* Fixed script text, the app passed as $1. */
static const char REMOVE_SH[] =
	"if command -v apt-get >/dev/null; then\n"
	"  sudo env DEBIAN_FRONTEND=noninteractive apt-get -y remove -- \"$1\"\n"
	"elif command -v dnf >/dev/null; then sudo dnf remove -y -- \"$1\"\n"
	"elif command -v pacman >/dev/null; then sudo pacman -Rns --noconfirm -- \"$1\"\n"
	"elif command -v zypper >/dev/null; then\n"
	"  sudo zypper --non-interactive remove -- \"$1\"\n"
	"elif command -v apk >/dev/null; then sudo apk del -- \"$1\"\n"
	"else echo 'no package manager in the box' >&2; exit 1; fi\n";

/* 0 when the package is installed in the box. A remove asks this first, so a
 * name the box never had is refused with a sentence of its own instead of
 * a package manager's error and a success. */
static const char INSTALLED_SH[] =
	"if command -v dpkg-query >/dev/null; then\n"
	"  case \"$(dpkg-query -W -f='${Status}' -- \"$1\" 2>/dev/null)\" in\n"
	"    *' installed') exit 0 ;;\n"
	"  esac\n"
	"  exit 1\n"
	"elif command -v pacman >/dev/null; then pacman -Q -- \"$1\" >/dev/null 2>&1\n"
	"elif command -v apk >/dev/null; then apk info -e -- \"$1\" >/dev/null 2>&1\n"
	"elif command -v rpm >/dev/null; then rpm -q -- \"$1\" >/dev/null 2>&1\n"
	"else exit 1; fi\n";

/* The installed package's own file list, one path a line; apk leaves out the
 * leading slash, which pkg_exports puts back. */
static const char FILES_SH[] =
	"if command -v dpkg-query >/dev/null; then dpkg-query -L -- \"$1\"\n"
	"elif command -v pacman >/dev/null; then pacman -Qlq -- \"$1\"\n"
	"elif command -v apk >/dev/null; then apk info -qL -- \"$1\"\n"
	"elif command -v rpm >/dev/null; then rpm -ql -- \"$1\"\n"
	"fi\n";

static void box_sh(KbArgv *a, const char *box, const char *script,
		   const char *arg)
{
	kb_argv_add(a, "kdos-box");
	kb_argv_add(a, "enter");
	kb_argv_add(a, box);
	kb_argv_add(a, "sh");
	kb_argv_add(a, "-c");
	kb_argv_add(a, script);
	kb_argv_add(a, "sh");	/* $0 */
	kb_argv_add(a, arg);	/* $1 — the app, as data                   */
	kb_argv_end(a);
}

/*
 * WHAT IS EXPORTED IS READ FROM THE PACKAGE'S FILES, never guessed from its
 * name: Arch's neovim installs nvim.desktop and /usr/bin/nvim. Only desktop
 * files directly under /usr/share/applications and entries directly under
 * /usr/bin are exported, so a remove reading the same list takes back exactly
 * what the install gave.
 */
typedef struct {
	char **app, **bin;
	int napp, nbin;
} PkgExports;

static void list_add(char ***v, int *n, const char *s, size_t len)
{
	*v = kb_realloc(*v, (size_t)(*n + 1) * sizeof(**v));
	char *d = kb_calloc(1, len + 1);
	memcpy(d, s, len);
	(*v)[(*n)++] = d;
}

static void pkg_exports(const char *box, const char *app, PkgExports *x)
{
	static const char apps[] = "/usr/share/applications/";
	static const char bins[] = "/usr/bin/";
	KbArgv a = {0};
	KbBuf out = {0};

	memset(x, 0, sizeof(*x));
	box_sh(&a, box, FILES_SH, app);
	int verbose = kb_proc_verbose;
	kb_proc_verbose = 0;
	int rc = kb_run_capture_buf(&a, &out);
	kb_proc_verbose = verbose;
	if (rc != 0 || !out.p) {
		kb_buf_free(&out);
		return;
	}

	for (char *l = strtok(out.p, "\n"); l; l = strtok(NULL, "\n")) {
		char path[1024];
		char *line = path;
		size_t n;

		snprintf(path, sizeof(path), "%s%s", *l == '/' ? "" : "/", l);
		n = strlen(line);
		while (n && (line[n - 1] == '\r' || line[n - 1] == ' '))
			line[--n] = 0;
		if (!strncmp(line, apps, sizeof(apps) - 1)) {
			const char *f = line + sizeof(apps) - 1;
			size_t m = strlen(f);
			if (m > 8 && !strchr(f, '/') &&
			    !strcmp(f + m - 8, ".desktop"))
				list_add(&x->app, &x->napp, line, n);
		} else if (!strncmp(line, bins, sizeof(bins) - 1)) {
			const char *f = line + sizeof(bins) - 1;
			if (*f && !strchr(f, '/'))
				list_add(&x->bin, &x->nbin, line, n);
		}
	}
	kb_buf_free(&out);
}

static void pkg_exports_free(PkgExports *x)
{
	for (int i = 0; i < x->napp; i++)
		free(x->app[i]);
	for (int i = 0; i < x->nbin; i++)
		free(x->bin[i]);
	free(x->app);
	free(x->bin);
}

/* A launcher's name for the ==> lines: its desktop file's name without
 * `.desktop`, into a buffer of the caller's. */
static const char *app_stem(const char *path, char *buf, size_t cap)
{
	snprintf(buf, cap, "%s", kb_basename(path));
	size_t n = strlen(buf);
	if (n > 8 && !strcmp(buf + n - 8, ".desktop"))
		buf[n - 8] = 0;
	return buf;
}

/* The user's applications directory, where kdos-box writes its launchers. */
static char *apps_dir(void)
{
	const char *dh = getenv("XDG_DATA_HOME");

	return dh && *dh ? kb_path_join(dh, "applications")
			 : kb_path_join(kb_home_dir(),
					".local/share/applications");
}

/*
 * THE COMMAND OF A BOX ON THE HOST'S PATH, ~/.local/bin/<command>, under its
 * own name: `kdos-box export` gives one the name `<command>@<box>`, which is
 * right for a box's own shell and not what a person who fetched ripgrep types.
 *
 * It starts in the directory it was typed in when the box has that directory,
 * as a command of the host would; `kdos-box run` alone starts in the home
 * directory, and `nvim notes.txt` would open another file. In a session it is
 * a launch, with the box's socket for a window; where there is no session, as
 * over ssh, a launch is refused, so it is a command of `kdos-box enter`.
 *
 * WRAP_MARK with the box is how a remove knows its own file: one of that name
 * without it is somebody else's, and is neither replaced nor deleted.
 */
#define WRAP_MARK "# kdos-fetch-app: box "

static void sh_quote(KbBuf *b, const char *s)
{
	kb_buf_str(b, "'");
	for (; *s; s++) {
		if (*s == '\'')
			kb_buf_str(b, "'\\''");
		else
			kb_buf_add(b, s, 1);
	}
	kb_buf_str(b, "'");
}

static char *wrapper_path(const char *cmd)
{
	char *dir = kb_path_join(kb_home_dir(), ".local/bin");
	char *p = kb_path_join(dir, cmd);

	free(dir);
	return p;
}

/* 1 when the file is this box's wrapper, 0 when it is another, -1 when there
 * is none. A link is never ours: writing through it would write its target. */
static int wrapper_ours(const char *path, const char *box)
{
	struct stat st;
	char *text;
	KbBuf want = {0};
	int ours;

	if (lstat(path, &st) != 0)
		return -1;
	if (!S_ISREG(st.st_mode) || !(text = kb_read_whole(path, NULL)))
		return 0;
	kb_buf_printf(&want, "\n" WRAP_MARK "%s\n", box);
	ours = strstr(text, want.p) != NULL;
	kb_buf_free(&want);
	free(text);
	return ours;
}

/* 0 when written; -1 when it could not be, or the name is somebody else's. */
static int wrapper_write(const char *box, const char *cmd)
{
	static const char cd_sh[] =
		"'cd \"$1\" 2>/dev/null; shift; exec \"$@\"' sh \"$PWD\" ";
	char *path = wrapper_path(cmd);
	char *dir = kb_path_join(kb_home_dir(), ".local/bin");
	KbBuf b = {0}, id = {0};
	int rc = -1;

	if (wrapper_ours(path, box) == 0)
		goto out;
	/* A launcher id's characters, as `kdos-box export` folds them. */
	kb_buf_printf(&id, "%s.", box);
	for (const char *c = cmd; *c; c++)
		kb_buf_add(&id, isalnum((unsigned char)*c) || *c == '_' ||
			   (*c == '-' && c != cmd) ? c : "_", 1);

	kb_buf_printf(&b, "#!/bin/sh\n" WRAP_MARK "%s\n"
		      "if [ -n \"$WAYLAND_DISPLAY\" ]; then\n"
		      "  set -- run -l %s %s sh -c %s", box, id.p, box, cd_sh);
	sh_quote(&b, cmd);
	kb_buf_printf(&b, " \"$@\"\nelse\n  set -- enter %s sh -c %s", box,
		      cd_sh);
	sh_quote(&b, cmd);
	kb_buf_str(&b, " \"$@\"\nfi\nexec kdos-box \"$@\"\n");
	kb_mkdir_p(dir);
	if (kb_write_file_atomic(path, b.p) == 0 && chmod(path, 0755) == 0)
		rc = 0;
	kb_buf_free(&b);
	kb_buf_free(&id);
out:
	free(dir);
	free(path);
	return rc;
}

/*
 * THE PINS OF DELETED LAUNCHERS, OUT OF EVERY TASK MANAGER. `drop` is a JS
 * array literal of the launcher URLs, each built by kb_json_str and never
 * spliced in as raw text: a desktop file's name is the package's, and a
 * quote in it would otherwise end the string and run as script. An entry
 * is matched on its URL: a pin kept to some activities is stored as
 * `[<activity ids>]\n<url>`, and compared whole it would survive the
 * removal as a blank icon in those activities. A list is written back, and
 * the applet told to reread it, only where it changed.
 */
static const char UNPIN_JS[] =
	"let n = 0;"
	"panels().concat(desktops()).forEach(c => c.widgets().forEach(x => {"
	" if (x.type != 'org.kde.plasma.icontasks' &&"
	"     x.type != 'org.kde.plasma.taskmanager') return;"
	" x.currentConfigGroup = ['General'];"
	" let v = x.readConfig('launchers', []);"
	" let a = typeof v == 'string' ? v.split(',').filter(u => u)"
	"  : Array.from(v, String);"
	" let k = a.filter(u =>"
	"  drop.indexOf(u.replace(/^\\[[^\\]]*\\]\\n/, '')) < 0);"
	" if (k.length == a.length) return;"
	" x.writeConfig('launchers', k); x.reloadConfig(); n++; }));"
	"print(n);";

/* `applications:<file>` and the file:// URL of its path in the user's
 * applications directory, the two forms a pin of it takes. */
static void unpin_add(KbBuf *drop, const char *file)
{
	KbBuf u = {0};
	char *dir = apps_dir();
	kb_buf_printf(&u, "applications:%s", file);
	if (drop->n && drop->p[drop->n - 1] != '[')
		kb_buf_str(drop, ",");
	kb_json_str(drop, u.p);
	u.n = 0;
	kb_buf_printf(&u, "file://%s/%s", dir, file);
	kb_buf_str(drop, ",");
	kb_json_str(drop, u.p);
	kb_buf_free(&u);
	free(dir);
}

/* Quiet when plasmashell is not answering: no session, nothing pinned. */
static void unpin_launchers(KbBuf *drop)
{
	KdtBus *b = kdt_bus_open(0);
	if (b && kdt_bus_has_owner(b, "org.kde.plasmashell") == 1) {
		char err[256] = "";
		KbBuf js = {0};
		kb_buf_printf(&js, "%s];%s", drop->p, UNPIN_JS);
		char *out = kdt_bus_call_s(b, "org.kde.plasmashell",
					   "/PlasmaShell", "org.kde.PlasmaShell",
					   "evaluateScript", err, sizeof(err),
					   "s", js.p);
		if (out && atoi(out) > 0)
			printf("==> Unpinned from %d task manager%s\n",
			       atoi(out), atoi(out) == 1 ? "" : "s");
		free(out);
		kb_buf_free(&js);
	}
	kdt_bus_close(b);
}

/* The launchers `kdos-box export` wrote for the box's application `app`, each
 * added to what is unpinned. Read before the unexport deletes them. */
static void unpin_exports(KbBuf *drop, const char *box, const char *app)
{
	char *dir = apps_dir();
	char **names = kb_listdir(dir, NULL);

	for (char **f = names; f && *f; f++) {
		size_t l = strlen(*f);
		KxdgEntry e;
		char *p;

		if (l <= 8 || strcmp(*f + l - 8, ".desktop"))
			continue;
		p = kb_path_join(dir, *f);
		if (kxdg_load(&e, p, "Desktop Entry") == 0) {
			if (kxdg_bool(&e, "X-KDOS-Export", 0) &&
			    !strcmp(kxdg_get(&e, "X-KDOS-Box", ""), box) &&
			    !strcmp(kxdg_get(&e, "X-KDOS-Export-Id", ""), app))
				unpin_add(drop, *f);
			kxdg_free(&e);
		}
		free(p);
	}
	kb_strv_free(names);
	free(dir);
}

/* `kdos-box <verb> <box> [what] [flag] [flag]`. */
static int kdos_box(const char *verb, const char *box, const char *what,
		    const char *flag, const char *flag2)
{
	KbArgv a = {0};

	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, verb);
	kb_argv_add(&a, box);
	if (what)
		kb_argv_add(&a, what);
	if (flag)
		kb_argv_add(&a, flag);
	if (flag2)
		kb_argv_add(&a, flag2);
	kb_argv_end(&a);
	return kb_run(&a);
}

static int box_exists_named(const char *box)
{
	KbArgv a = {0};
	char buf[1 << 15];
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "ps");
	kb_argv_add(&a, "--all");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Names}}");
	kb_argv_end(&a);
	if (kb_run_capture(&a, buf, sizeof(buf)) != 0)
		return 0;

	for (char *line = strtok(buf, "\n"); line; line = strtok(NULL, "\n"))
		if (!strcmp(line, box))
			return 1;
	return 0;
}

/* The status of the create: BOX_UNSET for a box made whose first setup did
 * not finish, which the install then reports. */
static int box_create(const char *box, const char *image)
{
	KbBuf base = {0};
	int rc;

	printf("==> Creating the box '%s' (image: %s)\n", box, image);
	kb_buf_printf(&base, "base=image:%s", image);
	rc = kdos_box("create", box, base.p, "--wait", NULL);
	kb_buf_free(&base);
	if (rc != 0 && rc != BOX_UNSET)
		kb_die("could not create the box");
	return rc;
}

/*
 * 1 WHEN THE BOX ITSELF ANSWERS THAT IT HAS NO SUDO: distrobox-init installs
 * it with the rest of its packages on the first start, so such a box never
 * finished its setup and holds nothing anybody installed. An install also
 * exits BOX_UNSET for a start that was slow or died, and that box may be full
 * of the user's applications.
 */
static int box_bare(const char *box)
{
	KbArgv a = {0};
	char out[64] = "";

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "exec");
	kb_argv_add(&a, box);
	kb_argv_add(&a, "sh");
	kb_argv_add(&a, "-c");
	kb_argv_add(&a, "command -v sudo >/dev/null || echo none");
	kb_argv_end(&a);
	return kb_run_capture(&a, out, sizeof(out)) == 0 &&
	       !strncmp(out, "none", 4);
}

/* The box gone, profile and all; a failure is a warning, since the caller is
 * already on its way to an error of its own. */
static void box_remove(const char *box)
{
	printf("==> Removing the box '%s'\n", box);
	int verbose = kb_proc_verbose;
	kb_proc_verbose = 0;
	if (kdos_box("remove", box, NULL, "--force", "--purge") != 0)
		kb_warn("could not remove the box '%s'", box);
	kb_proc_verbose = verbose;
}

/*
 * A DISTROBOX MADE WITHOUT kdos-box HAS NO PROFILE, and kdos-box takes a box
 * that says nothing of its base for a pack box, whose launches go through an
 * init a distrobox does not have. Its image is asked of podman and recorded.
 */
static void box_adopt(const char *box)
{
	KbArgv a = {0};
	char img[300] = "", rel[160];
	char *conf;
	KbBuf base = {0};
	int have;

	snprintf(rel, sizeof(rel), ".config/kdos/boxes/%s.conf", box);
	conf = kb_path_join(kb_home_dir(), rel);
	have = kb_path_exists(conf);
	free(conf);
	if (have)
		return;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--type");
	kb_argv_add(&a, "container");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.ImageName}}");
	kb_argv_add(&a, box);
	kb_argv_end(&a);
	if (kb_run_capture(&a, img, sizeof(img)) != 0 || !img[0])
		return;
	img[strcspn(img, "\r\n")] = 0;
	kb_buf_printf(&base, "base=image:%s", img);
	if (kdos_box("profile", box, base.p, NULL, NULL) == 0)
		printf("==> '%s' is now one of kdos-box's boxes\n", box);
	kb_buf_free(&base);
}

static void fetch_app_usage(void)
{
	printf("Usage: kdos-fetch-app [--box <name>] [--image <image>] <app>\n"
	       "       kdos-fetch-app --remove [--box <name>] <app>\n"
	       "\n"
	       "Defaults:\n"
	       "  --box    %s\n"
	       "  --image  %s  (only used if the box doesn't exist yet)\n"
	       "\n"
	       "The image needs apt-get, dnf, pacman, zypper or apk.\n"
	       "\n"
	       "Examples:\n"
	       "  kdos-fetch-app firefox-esr\n"
	       "  kdos-fetch-app --box arch --image archlinux:latest neovim\n"
	       "  kdos-fetch-app --remove firefox-esr\n",
	       BOX_DEFAULT, IMAGE_DEFAULT);
}

int fetch_app_main(int argc, char **argv)
{
	const char *box = BOX_DEFAULT, *image = IMAGE_DEFAULT, *app = NULL;
	int remove = 0, created = 0;

	/* Line-buffered, because every `==>` line is followed by a child that
	 * writes to the same terminal or pipe: fully buffered, the lines would
	 * arrive after the children's output, or after the error they announce. */
	setvbuf(stdout, NULL, _IOLBF, 0);

	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--box") && i + 1 < argc)
			box = argv[++i];
		else if (!strcmp(argv[i], "--image") && i + 1 < argc)
			image = argv[++i];
		else if (!strcmp(argv[i], "--remove"))
			remove = 1;
		else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
			fetch_app_usage();
			return 0;
		} else if (argv[i][0] == '-')
			kb_die("unknown flag: %s", argv[i]);
		else
			app = argv[i];
	}

	if (!app) {
		fetch_app_usage();
		return 1;
	}
	if (!kb_have_prog("kdos-box"))
		kb_die("kdos-box not installed");
	if (!kb_have_prog("podman"))
		kb_die("podman not installed");

	if (!kb_name_ok(box))
		kb_die("'%s' is no box name", box);
	kb_proc_verbose = 1;
	int rc = 0;
	if (!box_exists_named(box)) {
		if (remove)
			kb_die("box '%s' does not exist", box);
		rc = box_create(box, image);
		created = 1;
	} else {
		box_adopt(box);
	}

	PkgExports x;

	if (remove) {
		KbArgv q = {0};
		box_sh(&q, box, INSTALLED_SH, app);
		kb_proc_verbose = 0;
		if (kb_run(&q) != 0)
			kb_die("'%s' is not installed inside '%s'", app, box);

		pkg_exports(box, app, &x);
		KbBuf drop = {0};
		kb_buf_str(&drop, "let drop = [");
		for (int i = 0; i < x.napp; i++) {
			char stem[256];
			printf("==> Removing exported launcher '%s'\n",
			       app_stem(x.app[i], stem, sizeof(stem)));
			unpin_exports(&drop, box, stem);
			kdos_box("unexport", box, stem, NULL, NULL);
		}
		if (drop.p[drop.n - 1] != '[')
			unpin_launchers(&drop);
		kb_buf_free(&drop);
		for (int i = 0; i < x.nbin; i++) {
			const char *name = kb_basename(x.bin[i]);
			char *w = wrapper_path(name);
			if (wrapper_ours(w, box) == 1) {
				printf("==> Removing command '%s'\n", name);
				if (unlink(w) != 0)
					kb_warn("could not remove %s: %s", w,
						strerror(errno));
			}
			free(w);
		}
		pkg_exports_free(&x);
		kb_proc_verbose = 1;

		printf("==> Uninstalling '%s' inside '%s'\n", app, box);
		KbArgv c = {0};
		box_sh(&c, box, REMOVE_SH, app);
		return kb_run(&c);
	}

	printf("==> Installing '%s' inside '%s'\n", app, box);
	if (rc == 0)
		rc = kdos_box("install", box, app, NULL, NULL);
	/*
	 * A box whose first setup never finished is removed when this run
	 * made it, so the next run online starts it afresh. The default box
	 * found in that state is recreated once: it holds nothing of the
	 * user's, since no install in it can have succeeded. A box named
	 * with --box is the user's, and is left for them to remove.
	 */
	if (rc == BOX_UNSET && !created) {
		if (!box_bare(box))
			kb_die("'%s' did not become ready, and is left as it "
			       "is; `podman logs %s` says why — run again", box,
			       box);
		if (strcmp(box, BOX_DEFAULT))
			kb_die("'%s' never finished its first setup; remove it "
			       "with `kdos-box remove %s --force --purge` and "
			       "run again when online", box, box);
		printf("==> '%s' never finished its first setup\n", box);
		box_remove(box);
		/* A box the remove could not take would make the create
		 * below fail with nothing to say how to get out. */
		if (box_exists_named(box))
			kb_die("'%s' never finished its first setup and could "
			       "not be removed; remove it with `kdos-box remove "
			       "%s --force --purge` and run again when online",
			       box, box);
		rc = box_create(box, image);
		created = 1;
		printf("==> Installing '%s' inside '%s'\n", app, box);
		if (rc == 0)
			rc = kdos_box("install", box, app, NULL, NULL);
	}
	if (rc == BOX_UNSET) {
		box_remove(box);
		kb_die("the box %s did not finish its first setup — the "
		       "network is needed the first time; run again when "
		       "online", box);
	}
	if (rc == NO_PKG_MANAGER) {
		/* A box this run made for an image it cannot drive is of no
		 * use to anyone and would otherwise stay running. A box that
		 * was already there is the user's, and stays. */
		if (!created)
			kb_die("'%s' has no package manager kdos-fetch-app "
			       "knows", box);
		box_remove(box);
		kb_die("%s has no package manager kdos-fetch-app knows", image);
	}
	if (rc != 0)
		kb_die("install failed inside '%s'", box);

	/* Neither kind of export is fatal on its own: a GUI app has a desktop
	 * file but often no command of its own, a CLI tool has the reverse,
	 * and plenty have both. */
	int launchers = 0;
	pkg_exports(box, app, &x);

	for (int i = 0; i < x.napp; i++) {
		char stem[256];
		app_stem(x.app[i], stem, sizeof(stem));
		printf("==> Exporting launcher '%s'\n", stem);
		if (kdos_box("export", box, stem, NULL, NULL) == 0)
			launchers++;
		else
			printf("    could not export the launcher '%s'\n", stem);
	}

	KbBuf cmds = {0};
	for (int i = 0; i < x.nbin; i++) {
		const char *name = kb_basename(x.bin[i]);
		printf("==> Exporting command '%s'\n", name);
		if (wrapper_write(box, name) == 0)
			kb_buf_printf(&cmds, "%s'%s'", cmds.n ? ", " : "",
				      name);
		else
			printf("    ~/.local/bin/%s is not this box's, and is "
			       "left as it is\n", name);
	}
	pkg_exports_free(&x);

	if (!cmds.n && !launchers)
		kb_die("'%s' installs no desktop file under "
		       "/usr/share/applications and no command under /usr/bin",
		       app);

	printf("\nDone.\n");
	if (launchers)
		printf("  launcher : ~/.local/share/applications/  "
		       "(Super opens the KDOS launcher)\n");
	if (cmds.n)
		printf("  command  : %s — ~/.local/bin is on PATH\n", cmds.p);
	kb_buf_free(&cmds);
	return 0;
}

/* ──────────────────────────────────────────────────────────────────────── */

static int ends_with(const char *s, const char *suffix)
{
	size_t n = strlen(s), m = strlen(suffix);
	return n >= m && !strcmp(s + n - m, suffix);
}

int fetch_static_main(int argc, char **argv)
{
	if (argc != 4) {
		printf("Usage: kdos-fetch-static <name> <url> <sha256>\n"
		       "\n"
		       "Downloads <url>, checks its sha256, and installs the "
		       "binary\n(or extracts <name> from a tarball) into %s/"
		       "<name>.\n"
		       "\n"
		       "Tarball detection by extension: .tar, .tar.gz, .tgz, "
		       ".tar.xz, .tar.bz2, .tar.zst\nPlain binary: anything "
		       "else.\n", STATIC_DEST);
		return 1;
	}

	const char *name = argv[1], *url = argv[2], *want = argv[3];
	if (geteuid() != 0)
		kb_die("must run as root (writes to %s)", STATIC_DEST);

	char tmp[] = "/tmp/kdos-fetch-static.XXXXXX";
	if (!mkdtemp(tmp))
		kb_die("cannot create a work directory: %s", strerror(errno));

	char *archive = kb_path_join(tmp, kb_basename(url));

	printf("==> Downloading %s\n", url);
	kb_proc_verbose = 1;
	KbArgv c = {0};
	kb_argv_add(&c, "curl");
	kb_argv_add(&c, "-fL");
	kb_argv_add(&c, "-o");
	kb_argv_add(&c, archive);
	kb_argv_add(&c, "--");
	kb_argv_add(&c, url);
	kb_argv_end(&c);
	if (kb_run(&c) != 0)
		kb_die("download failed");

	printf("==> Verifying sha256\n");
	char sum[256] = {0};
	KbArgv s = {0};
	kb_argv_add(&s, "sha256sum");
	kb_argv_add(&s, "--");
	kb_argv_add(&s, archive);
	kb_argv_end(&s);
	if (kb_run_capture(&s, sum, sizeof(sum)) != 0)
		kb_die("sha256sum failed");
	char *sp = strchr(sum, ' ');
	if (sp)
		*sp = 0;
	if (strcmp(sum, want))
		kb_die("sha256 mismatch\n  expected: %s\n  actual:   %s", want,
		       sum);

	char *dest = kb_path_join(STATIC_DEST, name);

	const char *taropt = NULL;
	if (ends_with(archive, ".tar.gz") || ends_with(archive, ".tgz"))
		taropt = "-xzf";
	else if (ends_with(archive, ".tar.xz"))
		taropt = "-xJf";
	else if (ends_with(archive, ".tar.bz2"))
		taropt = "-xjf";
	else if (ends_with(archive, ".tar.zst"))
		taropt = "--zstd";
	else if (ends_with(archive, ".tar"))
		taropt = "-xf";

	if (!taropt) {
		KbArgv i = {0};
		kb_argv_add(&i, "install");
		kb_argv_add(&i, "-Dm755");
		kb_argv_add(&i, archive);
		kb_argv_add(&i, dest);
		kb_argv_end(&i);
		if (kb_run(&i) != 0)
			kb_die("could not install %s", dest);
		printf("==> Installed %s\n", dest);
		return 0;
	}

	KbArgv t = {0};
	kb_argv_add(&t, "tar");
	if (!strcmp(taropt, "--zstd")) {
		kb_argv_add(&t, "--zstd");
		kb_argv_add(&t, "-xf");
	} else {
		kb_argv_add(&t, taropt);
	}
	kb_argv_add(&t, archive);
	kb_argv_add(&t, "-C");
	kb_argv_add(&t, tmp);
	kb_argv_end(&t);
	if (kb_run(&t) != 0)
		kb_die("could not extract %s", archive);

	/* Locate <name> anywhere under the extraction dir. */
	char found[1024] = {0};
	KbArgv f = {0};
	kb_argv_add(&f, "find");
	kb_argv_add(&f, tmp);
	kb_argv_add(&f, "-type");
	kb_argv_add(&f, "f");
	kb_argv_add(&f, "-name");
	kb_argv_add(&f, name);
	kb_argv_add(&f, "-perm");
	kb_argv_add(&f, "-u+x");
	kb_argv_end(&f);
	kb_proc_verbose = 0;
	kb_run_capture(&f, found, sizeof(found));
	kb_proc_verbose = 1;
	char *nl = strchr(found, '\n');
	if (nl)
		*nl = 0;
	if (!found[0])
		kb_die("could not find binary '%s' inside the tarball", name);

	KbArgv i = {0};
	kb_argv_add(&i, "install");
	kb_argv_add(&i, "-Dm755");
	kb_argv_add(&i, found);
	kb_argv_add(&i, dest);
	kb_argv_end(&i);
	if (kb_run(&i) != 0)
		kb_die("could not install %s", dest);

	printf("==> Installed %s\n", dest);
	free(archive);
	free(dest);
	return 0;
}
