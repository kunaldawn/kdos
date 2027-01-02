/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos doctor, the Flatpak section — what a Flatpak needs of the system
 *
 * Flatpak is built with no helper running as root, so everything it does it
 * does as the person, and each thing it leans on fails far from its cause:
 *
 *   bwrap          makes the sandbox, in a user namespace of its own. It is
 *                  not setuid, so a kernel that refuses the namespace refuses
 *                  every Flatpak. It is run, not looked at: only the kernel
 *                  knows the answer;
 *   fusermount3    mounts the document portal for a person, and can only as
 *                  a setuid root program. A package repacked or copied by a
 *                  person loses the bit without a word;
 *   XDG_DATA_DIRS  holds <data home>/flatpak/exports/share, where a Flatpak's
 *                  menu entry and D-Bus service are. Without it in Plasma's
 *                  environment the application is installed and in no menu;
 *                  without it in the bus's, a D-Bus activated one never
 *                  starts. /etc/profile.d/flatpak.sh puts it there;
 *   the document portal  hands a sandbox the file a person picked, through a
 *                  FUSE mount at $XDG_RUNTIME_DIR/doc.
 *
 * Nothing here reaches the network. Each finding goes to `say`, because
 * doctor's two output modes are kdos.c's.
 * --------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "kbase.h"
#include "kproc.h"
#include "kdos-tools.h"

/* Is `dir` one of the colon-separated `dirs`? A trailing slash is the same
 * directory. */
static int in_dirs(const char *dirs, const char *dir)
{
	size_t want = strlen(dir);

	for (const char *p = dirs; p && *p;) {
		size_t n = strcspn(p, ":"), m = n;

		while (m > 1 && p[m - 1] == '/')
			m--;
		if (m == want && !strncmp(p, dir, m))
			return 1;
		p += n;
		if (*p)
			p++;
	}
	return 0;
}

/* The file $PATH runs for `name`, or 0. */
static int path_find(const char *name, char *out, size_t cap)
{
	const char *p = getenv("PATH");

	for (p = p && *p ? p : "/usr/bin:/usr/sbin"; *p;) {
		size_t n = strcspn(p, ":");

		if (n && (size_t)snprintf(out, cap, "%.*s/%s", (int)n, p,
					  name) < cap &&
		    access(out, X_OK) == 0)
			return 1;
		p += n;
		if (*p)
			p++;
	}
	return 0;
}

/* XDG_DATA_DIRS in process `pid`'s environment: 1 and the value, 0 unset, -1
 * when the environment cannot be read. */
static int data_dirs_of(unsigned pid, char **out)
{
	char path[256];
	size_t len = 0;
	char *env;

	*out = NULL;
	snprintf(path, sizeof(path), "%s/%u/environ", kpr_proc(), pid);
	env = kb_read_all(path, &len);
	if (!env)
		return -1;
	for (size_t i = 0; i < len; i += strlen(env + i) + 1) {
		if (!strncmp(env + i, "XDG_DATA_DIRS=", 14)) {
			*out = kb_strdup(env + i + 14);
			break;
		}
	}
	free(env);
	return *out != NULL;
}

/* One owner of a bus name, and whether its environment names the exports. */
static void check_owner(KdtBus *b, const char *name, const char *who,
			const char *loss, const char *exports,
			void (*say)(int, const char *))
{
	KdtMsg *r = NULL;
	unsigned pid = 0;
	char msg[1024], *dirs = NULL;
	int rc;

	if (kdt_bus_call(b, "org.freedesktop.DBus", "/org/freedesktop/DBus",
			 "org.freedesktop.DBus", "GetConnectionUnixProcessID",
			 &r, NULL, 0, "s", name) != 0 ||
	    kdt_bus_read(b, r, "u", &pid) <= 0 || !pid) {
		kdt_bus_free(b, r);
		snprintf(msg, sizeof(msg), "%s is not running, so its "
			 "XDG_DATA_DIRS cannot be read", who);
		say(KDT_SKIP, msg);
		return;
	}
	kdt_bus_free(b, r);
	rc = data_dirs_of(pid, &dirs);
	if (rc < 0) {
		snprintf(msg, sizeof(msg), "%s's environment cannot be read",
			 who);
		say(KDT_SKIP, msg);
	} else if (in_dirs(dirs, exports)) {
		snprintf(msg, sizeof(msg), "%s looks for Flatpaks in %s", who,
			 exports);
		say(KDT_OK, msg);
	} else {
		snprintf(msg, sizeof(msg), "%s does not have %s in "
			 "XDG_DATA_DIRS — %s (log out and in)", who, exports,
			 loss);
		say(KDT_WARN, msg);
	}
	free(dirs);
}

/* Is there a FUSE mount at `dir`? Read from mountinfo and not by opening the
 * directory: a portal that died leaves a mount every stat() fails on. */
static int fuse_at(const char *dir)
{
	char path[256], *mi, *save = NULL;
	int hit = 0;

	snprintf(path, sizeof(path), "%s/self/mountinfo", kpr_proc());
	mi = kb_read_all(path, NULL);
	for (char *l = mi ? strtok_r(mi, "\n", &save) : NULL; l && !hit;
	     l = strtok_r(NULL, "\n", &save)) {
		char at[512];
		const char *type = strstr(l, " - ");

		if (type && sscanf(l, "%*s %*s %*s %*s %511s", at) == 1)
			hit = !strcmp(at, dir) &&
			      !strncmp(type + 3, "fuse", 4);
	}
	free(mi);
	return hit;
}

static void check_bwrap(void (*say)(int, const char *))
{
	KbArgv a = { 0 };
	char err[512] = "", msg[1024];

	if (geteuid() == 0) {
		say(KDT_SKIP, "root may always make a user namespace — run "
		    "this as the person who starts Flatpaks");
		return;
	}
	if (!kb_have_prog("bwrap")) {
		say(KDT_WARN, "bwrap missing — no Flatpak can start");
		return;
	}
	kb_argv_add(&a, "bwrap");
	kb_argv_add(&a, "--unshare-user");
	kb_argv_add(&a, "--unshare-pid");
	kb_argv_add(&a, "--ro-bind");
	kb_argv_add(&a, "/");
	kb_argv_add(&a, "/");
	kb_argv_add(&a, "--proc");
	kb_argv_add(&a, "/proc");
	kb_argv_add(&a, "--dev");
	kb_argv_add(&a, "/dev");
	kb_argv_add(&a, "true");
	kb_argv_end(&a);
	if (kb_run_feed_env(&a, NULL, 0, "", 0, err, sizeof(err)) == 0) {
		say(KDT_OK, "bwrap makes a sandbox in a user namespace of its "
		    "own");
		return;
	}
	err[strcspn(err, "\n")] = 0;
	snprintf(msg, sizeof(msg), "bwrap cannot make a sandbox, so no "
		 "Flatpak can start — %s", err[0] ? err : "no reason given");
	say(KDT_WARN, msg);
}

static void check_fusermount(void (*say)(int, const char *))
{
	char path[512], msg[1024];
	struct stat st;

	if (!path_find("fusermount3", path, sizeof(path)) ||
	    stat(path, &st) != 0) {
		say(KDT_WARN, "fusermount3 missing — the document portal "
		    "cannot mount, so a Flatpak cannot open a file picked "
		    "for it");
		return;
	}
	if (st.st_uid == 0 && (st.st_mode & S_ISUID)) {
		snprintf(msg, sizeof(msg), "%s is setuid root", path);
		say(KDT_OK, msg);
		return;
	}
	snprintf(msg, sizeof(msg), "%s is not setuid root (owner %u, mode "
		 "%04o) — the document portal cannot mount, so a Flatpak "
		 "cannot open a file picked for it", path,
		 (unsigned)st.st_uid, (unsigned)(st.st_mode & 07777));
	say(KDT_WARN, msg);
}

void kdt_flatpak_check(void (*say)(int level, const char *msg))
{
	char *exports, *doc, msg[1024], err[256] = "";
	KdtBus *b;

	if (!kb_have_prog("flatpak")) {
		say(KDT_SKIP, "flatpak is not installed");
		return;
	}
	check_bwrap(say);
	check_fusermount(say);
	if (geteuid() == 0) {
		say(KDT_SKIP, "root has no session, so the exports path and "
		    "the document portal are not checked");
		return;
	}

	exports = kdt_data_home("flatpak/exports/share");
	if (in_dirs(getenv("XDG_DATA_DIRS"), exports)) {
		snprintf(msg, sizeof(msg), "this shell looks for Flatpaks in "
			 "%s", exports);
		say(KDT_OK, msg);
	} else {
		snprintf(msg, sizeof(msg), "this shell does not have %s in "
			 "XDG_DATA_DIRS — /etc/profile.d/flatpak.sh did not "
			 "run", exports);
		say(KDT_WARN, msg);
	}

	b = kdt_bus_open(0);
	if (!b) {
		say(KDT_SKIP, "no session bus, so the session's own "
		    "XDG_DATA_DIRS and the document portal are not checked");
		free(exports);
		return;
	}
	check_owner(b, "org.freedesktop.DBus", "the session bus",
		    "a Flatpak the bus should start never does", exports, say);
	check_owner(b, "org.kde.plasmashell", "Plasma",
		    "an installed Flatpak is in no menu", exports, say);
	free(exports);

	/* The portal mounts when it is first asked, so it is asked. */
	doc = kb_path_join(kb_runtime_dir(), "doc");
	if (kdt_bus_call(b, "org.freedesktop.portal.Documents",
			 "/org/freedesktop/portal/documents",
			 "org.freedesktop.portal.Documents", "GetMountPoint",
			 NULL, err, sizeof(err), "") != 0) {
		snprintf(msg, sizeof(msg), "the document portal does not "
			 "answer, so a Flatpak cannot open a file picked for "
			 "it — %s", err[0] ? err : "no reason given");
		say(KDT_WARN, msg);
	} else if (!fuse_at(doc)) {
		snprintf(msg, sizeof(msg), "the document portal answers but "
			 "nothing is mounted at %s, so a Flatpak cannot open a "
			 "file picked for it", doc);
		say(KDT_WARN, msg);
	} else {
		snprintf(msg, sizeof(msg), "the document portal is mounted at "
			 "%s", doc);
		say(KDT_OK, msg);
	}
	free(doc);
	kdt_bus_close(b);
}
