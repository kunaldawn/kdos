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
 * kdos-appbox keeper <box> — what a running box needs that outlives a launch.
 *
 * `kdos-appbox run` becomes `podman exec`, so nothing in it can hold a socket
 * open for the box. The keeper is one process per running box, started
 * detached by the first launch and gone with the box's container:
 *
 *   - THE BUS PROXY. xdg-dbus-proxy listens at <private>/dbus-proxy and
 *     forwards to the session bus only what proxy_policy() allows. A launch
 *     that finds a launcher the proxy does not own sends a SIGHUP, and a
 *     proxy with the new policy takes the socket path (proxy_refresh). Each
 *     proxy is given one end of a socket pair and exits when the keeper
 *     does, so no proxy outlives the box it served.
 *   - THE SOCKET LINKS. The audio and accessibility sockets in the private
 *     directory are hard links, and a link goes on naming a dead socket when
 *     the daemon behind it restarts; the keeper watches the session's runtime
 *     directory and links again.
 *   - THE LAUNCH LEDGER. Every launch writes its pid into <box>.apps. The
 *     keeper watches each one exit: closed while the session is logging out,
 *     the line is kept and marked, because KWin closes every window before
 *     plasma-shutdown runs `session save` and the application would otherwise
 *     look as if somebody had closed it; closed any other time, the line goes.
 *
 * It ends when the container's conmon does, which is the one process whose
 * life is exactly the box's: `kdos-box stop`, `kdos-box gc` and the user
 * services' stop at the last logout all end there.
 */

#include "kdos-appbox.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define KEEPER_MAX_APPS 32

/*
 * THE POLICY. Names that a dedicated process owns get `--talk`; names that a
 * desktop process owns beside everything else it serves get `--call` rules
 * scoped to their interface and path. The difference is the proxy's own
 * rule: a unique name inherits the policy of EVERY well-known name its owner
 * holds, so `--talk=org.freedesktop.Notifications` would hand the box
 * plasmashell's unique name with talk rights — and with it
 * org.kde.PlasmaShell.evaluateScript, which the policy hides by name. Scoped
 * call rules are merged into the unique name the same way, which keeps a box
 * that looks up plasmashell's unique name to the Notifications interface.
 *
 * Hidden because nothing here names them: org.kde.KWin (ScreenShot2 answers
 * any caller, /Scripting loads scripts), org.kde.kglobalaccel,
 * org.kde.plasmashell, org.kde.klipper, org.kde.krunner, org.kde.ksmserver,
 * org.freedesktop.systemd1 — and every other name on the bus.
 */
static int own_ok(const char *id)
{
	return id && strchr(id, '.') && strlen(id) <= 160 &&
	       strspn(id, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstu"
			  "vwxyz0123456789._-") == strlen(id) &&
	       !(id[0] >= '0' && id[0] <= '9');
}

int proxy_policy(const Profile *p, const char *const *owns, int nowns,
		 int a11y, char out[][192], int max)
{
	static const char *const fixed[] = {
		"--filter",
		"--talk=org.freedesktop.portal.*",
		"--call=org.freedesktop.Notifications="
			"org.freedesktop.Notifications.*@/org/freedesktop/Notifications",
		"--broadcast=org.freedesktop.Notifications="
			"org.freedesktop.Notifications.*@/org/freedesktop/Notifications",
		"--call=org.kde.StatusNotifierWatcher="
			"org.kde.StatusNotifierWatcher.*@/StatusNotifierWatcher",
		"--call=org.kde.StatusNotifierWatcher="
			"org.freedesktop.DBus.Properties.*@/StatusNotifierWatcher",
		"--broadcast=org.kde.StatusNotifierWatcher="
			"org.kde.StatusNotifierWatcher.*@/StatusNotifierWatcher",
		"--call=org.freedesktop.ScreenSaver="
			"org.freedesktop.ScreenSaver.*@/ScreenSaver",
		"--call=org.freedesktop.ScreenSaver="
			"org.freedesktop.ScreenSaver.*@/org/freedesktop/ScreenSaver",
		"--own=org.mpris.MediaPlayer2.*",
		NULL
	};
	int n = 0;

	for (int i = 0; fixed[i] && n < max; i++)
		snprintf(out[n++], 192, "%s", fixed[i]);
	if (a11y && n < max)
		snprintf(out[n++], 192, "--talk=org.a11y.Bus");
	if (profile_granted(p, "secrets") && n < max)
		snprintf(out[n++], 192, "--talk=org.freedesktop.secrets");
	/*
	 * THE APPLICATION'S OWN NAME. GApplication and KDBusService register
	 * the application id on the bus to stay single-instance, and one that
	 * cannot register exits; the id is the upstream desktop id, which only
	 * names a bus name when it is reverse-DNS.
	 */
	for (int i = 0; i < nowns && n + 2 <= max; i++) {
		const char *id = owns[i];

		if (!own_ok(id))
			continue;
		snprintf(out[n++], 192, "--own=%s", id);
		snprintf(out[n++], 192, "--own=%s.*", id);
	}
	/*
	 * THE TRAY ICONS' NAMES, one per pid an application of this box can
	 * start at and per icon of it (BOX_TRAY_PIDS, BOX_TRAY_ITEMS). Only a
	 * box with a PID namespace of its own starts its applications there;
	 * in the host's, a pid is whatever the session's count reached. An
	 * item registered under the connection's unique name, as Qt 6's
	 * QSystemTrayIcon registers it, needs none of these.
	 */
	if (profile_private_pids(p))
		for (int i = 0; i < BOX_TRAY_PIDS; i++)
			for (int k = 1; k <= BOX_TRAY_ITEMS && n + 2 <= max; k++) {
				snprintf(out[n++], 192,
					 "--own=org.kde.StatusNotifierItem-%ld-%d",
					 box_tray_pid(p->name, i), k);
				snprintf(out[n++], 192,
					 "--own=org.freedesktop.StatusNotifierItem-%ld-%d",
					 box_tray_pid(p->name, i), k);
			}
	return n;
}

static int path_of(char *out, size_t n, const char *fmt, const char *a,
		   const char *b) __attribute__((format(printf, 3, 0)));
static int path_of(char *out, size_t n, const char *fmt, const char *a,
		   const char *b)
{
	int w = snprintf(out, n, fmt, a, b);

	return w < 0 || (size_t)w >= n ? -1 : 0;
}

static int keeper_lockpath(const char *box, char *out, size_t n)
{
	return path_of(out, n, "%s/kdos/box/.%s.keeper.lock", box_rundir(), box);
}

/*
 * THE NAMES THE PROXY OWNS, written by the keeper beside its lock: the
 * keeper's pid and a count that goes up each time it answers a SIGHUP, then
 * one application id per line. A launch reads it to tell whether the proxy
 * owns every launcher the box has now (keeper_ensure).
 */
static int keeper_ownspath(const char *box, char *out, size_t n)
{
	return path_of(out, n, "%s/kdos/box/.%s.keeper.owns", box_rundir(), box);
}

#define KEEPER_MAX_OWNS 16

/* The application ids of the box's launchers that name a bus name. */
static int box_owned(const char *box, char ids[][128], int max)
{
	BoxLauncher *bl = kb_calloc(KEEPER_MAX_OWNS, sizeof(*bl));
	int nl = box_launchers(box, bl, KEEPER_MAX_OWNS), n = 0;

	/* A throwaway box has no launcher of its own: it runs one of the box
	 * it was made from, and that launcher's name is the one it owns. */
	if (nl == 0 && throwaway_launcher(box, &bl[0]))
		nl = 1;
	/* An AppImage tried once has a launcher nowhere, and its id beside its
	 * state. */
	if (nl == 0 && box_ownid_read(box, bl[0].upstream,
				      sizeof(bl[0].upstream)))
		nl = 1;
	for (int i = 0; i < nl && n < max; i++)
		if (own_ok(bl[i].upstream) &&
		    (strncmp(box, STORE_APPIMAGE_PREFIX,
			     sizeof(STORE_APPIMAGE_PREFIX) - 1) ||
		     appimage_bus_ok(bl[i].upstream, "/usr/share")))
			kb_strlcpy(ids[n++], bl[i].upstream, 128);
	free(bl);
	return n;
}

/* ── the proxy ─────────────────────────────────────────────────────────── */

/*
 * THE PROXY SERVING NEW CONNECTIONS, AND THE ONES IT REPLACED. xdg-dbus-proxy
 * reads its policy once, so a launcher exported into a running box gets a new
 * proxy with the new policy, renamed over the socket path. A retired proxy
 * keeps every connection already made through it, the box's open
 * applications, and stops with the box; past KEEPER_MAX_OLD the oldest is
 * stopped, and the applications on it lose their bus.
 */
#define KEEPER_MAX_OLD 8

static pid_t g_proxy;
static int g_sync = -1;
static struct { pid_t pid; int sync; } g_old[KEEPER_MAX_OLD];
static int g_nold;
static char g_owns[KEEPER_MAX_OWNS][128];
static int g_nowns;
static long g_owns_gen;
static char g_scope[1024];
static char g_bus_scope[1024];

static void proxy_kill(pid_t pid, int sync)
{
	if (sync >= 0)
		close(sync);
	if (pid > 0) {
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
	}
}

static void proxy_stop(void)
{
	proxy_kill(g_proxy, g_sync);
	g_sync = -1;
	g_proxy = 0;
}

static void proxy_stop_all(void)
{
	proxy_stop();
	for (int i = 0; i < g_nold; i++)
		proxy_kill(g_old[i].pid, g_old[i].sync);
	g_nold = 0;
}

static void proxy_retire(void)
{
	if (g_proxy <= 0)
		return;
	if (g_nold == KEEPER_MAX_OLD) {
		proxy_kill(g_old[0].pid, g_old[0].sync);
		memmove(&g_old[0], &g_old[1], sizeof(g_old[0]) * (KEEPER_MAX_OLD - 1));
		g_nold--;
	}
	g_old[g_nold].pid = g_proxy;
	g_old[g_nold++].sync = g_sync;
	g_proxy = 0;
	g_sync = -1;
}

static void owns_write(const char *box)
{
	char path[MAX_LINE], tmp[MAX_LINE + 8];
	KbBuf b = {0};

	if (keeper_ownspath(box, path, sizeof(path)) != 0)
		return;
	snprintf(tmp, sizeof(tmp), "%s.new", path);
	kb_buf_printf(&b, "%ld %ld\n", (long)getpid(), ++g_owns_gen);
	for (int i = 0; i < g_nowns; i++)
		kb_buf_printf(&b, "%s\n", g_owns[i]);
	if (kb_write_file(tmp, b.p) != 0 || rename(tmp, path) != 0)
		unlink(tmp);
	kb_buf_free(&b);
}

/*
 * The proxy gets one end of a socket pair as --fd: it writes `x` there once
 * it listens and exits when the other end closes. The arguments go through
 * --args on a pipe, so a policy with many owned names is not an argv a
 * `/proc/<pid>/cmdline` reader has to read through.
 */
/*
 * THE PROXY JOINS THE BOX'S SCOPE. Every call a box makes on the bus arrives
 * from the proxy's pid, and the desktop portal names a caller's application
 * from the `app-<launcher>-<id>-<n>.scope` its pid's cgroup is in; a proxy
 * left in the login's cgroup makes every box the host's anonymous caller,
 * and the portal's permission store records nothing per box. So the proxy is
 * moved into a leaf of its own under the scope the container was created in
 * (a scope that holds child cgroups holds no process itself). Only a scope
 * this program chose is used, and a refusal leaves the proxy where it is.
 * The scope is kept in g_scope for the keeper's end (scope_reap_at_stop).
 *
 * A CONTAINER WITH NO SCOPE LEAVES THE PROXY TO ONE OF ITS OWN
 * (box_bus_scope): every store box, whose container is made without a parent,
 * and a pack box made in a login that could hold none. The portal looks the
 * name up as a desktop entry, so it names a box with one launcher, whose
 * launcher id is the box's name, and one with several stays unnamed. A
 * development box is given none: the programs in it are not one application.
 */
static void proxy_own_scope(const Profile *p, long pid)
{
	char cg[1024], *self, *nl;

	if (box_lane(p) == BOX_LANE_DISTROBOX)
		return;
	/* One scope a keeper: a proxy that replaces another joins it. */
	if (!g_bus_scope[0] &&
	    !box_bus_scope(p->name, g_bus_scope, sizeof(g_bus_scope)))
		return;
	self = kb_read_file("/proc/self/cgroup", cg, sizeof(cg)) > 0
	     ? strstr(cg, "0::") : NULL;
	if (self && (nl = strchr(self, '\n')))
		*nl = '\0';
	if (!self || !box_cgroup_movable("/sys/fs/cgroup", self + 3, g_bus_scope) ||
	    box_bus_scope_enter("/sys/fs/cgroup", g_bus_scope, pid) != 0) {
		tracef("keeper %s: the proxy stays in the login's cgroup: %s",
		       p->name, self ? strerror(errno) : "it cannot be read");
		return;
	}
	box_bus_scope_sweep("/sys/fs/cgroup", p->name, g_bus_scope);
}

static void proxy_into_scope(const Profile *p, long pid)
{
	const char *box = p->name;
	KbArgv a = {0};
	char parent[1024] = "", dir[1200], procs[1300], num[32];
	int w;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--type");
	kb_argv_add(&a, "container");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.HostConfig.CgroupParent}}");
	kb_argv_add(&a, box);
	kb_argv_end(&a);
	if (kb_run_capture(&a, parent, sizeof(parent)) != 0)
		return;
	parent[strcspn(parent, "\r\n")] = '\0';
	if (!strstr(parent, "/delegated/app-kdos-") || strstr(parent, "..")) {
		proxy_own_scope(p, pid);
		return;
	}
	kb_strlcpy(g_scope, parent, sizeof(g_scope));
	w = snprintf(dir, sizeof(dir), "/sys/fs/cgroup%s/kdos-dbus-proxy", parent);
	if (w < 0 || (size_t)w >= sizeof(dir))
		return;
	if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
		tracef("keeper %s: %s: %s", box, dir, strerror(errno));
		return;
	}
	snprintf(procs, sizeof(procs), "%s/cgroup.procs", dir);
	snprintf(num, sizeof(num), "%ld", pid);
	if (kb_write_file(procs, num) != 0)
		tracef("keeper %s: the proxy stays in the login's cgroup: %s",
		       box, strerror(errno));
}

static int proxy_start(const Profile *p, const char *pdir)
{
	char upstream[MAX_LINE], sock[MAX_LINE + 32], bind[MAX_LINE + 48];
	char policy[PROXY_POLICY_MAX][192], ids[KEEPER_MAX_OWNS][128];
	const char *owns[KEEPER_MAX_OWNS];
	int nl = box_owned(p->name, ids, KEEPER_MAX_OWNS), np, sv[2], ap[2];
	KbBuf args = {0};
	char ready = 0;
	struct pollfd pf;
	pid_t pid;

	for (int i = 0; i < nl; i++)
		owns[i] = ids[i];
	np = proxy_policy(p, owns, nl, box_a11y_wanted(), policy,
			  PROXY_POLICY_MAX);

	/* The proxy listens at a name of its own and is renamed over the
	 * box's socket once it answers: a box connecting meanwhile reaches
	 * the proxy it had, never a path with nothing behind it. */
	snprintf(upstream, sizeof(upstream), "unix:path=%s/bus", box_rundir());
	snprintf(sock, sizeof(sock), "%s/%s", pdir, BOX_PROXY_LEAF);
	snprintf(bind, sizeof(bind), "%s/.%s.new", pdir, BOX_PROXY_LEAF);
	unlink(bind);

	kb_buf_add(&args, upstream, strlen(upstream) + 1);
	kb_buf_add(&args, bind, strlen(bind) + 1);
	for (int i = 0; i < np; i++)
		kb_buf_add(&args, policy[i], strlen(policy[i]) + 1);

	if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv) != 0 ||
	    pipe2(ap, O_CLOEXEC) != 0) {
		kb_buf_free(&args);
		return -1;
	}
	pid = fork();
	if (pid < 0) {
		kb_buf_free(&args);
		return -1;
	}
	if (pid == 0) {
		int null = open("/dev/null", O_RDWR);

		if (null >= 0) {
			dup2(null, STDIN_FILENO);
			dup2(null, STDOUT_FILENO);
		}
		/* Fixed numbers, past the three standard ones; dup2 clears
		 * close-on-exec on the copy. Each end is first moved above
		 * both targets: an end that already is 3 or 4 would otherwise
		 * keep its close-on-exec (dup2 onto itself changes nothing),
		 * or be overwritten by the other's dup2 before its own. */
		{
			int s = fcntl(sv[1], F_DUPFD_CLOEXEC, 10);
			int r = fcntl(ap[0], F_DUPFD_CLOEXEC, 10);

			if (s < 0 || r < 0 || dup2(s, 3) < 0 || dup2(r, 4) < 0)
				_exit(127);
		}
		kb_child_reset_signals();
		execlp("xdg-dbus-proxy", "xdg-dbus-proxy", "--fd=3", "--args=4",
		       (char *)NULL);
		_exit(127);
	}
	close(sv[1]);
	close(ap[0]);
	(void)!write(ap[1], args.p, args.n);
	close(ap[1]);
	kb_buf_free(&args);

	pf.fd = sv[0];
	pf.events = POLLIN;
	if (poll(&pf, 1, 5000) == 1 && read(sv[0], &ready, 1) == 1 &&
	    ready == 'x') {
		if (rename(bind, sock) == 0) {
			proxy_retire();
			g_proxy = pid;
			g_sync = sv[0];
			g_nowns = nl;
			for (int i = 0; i < nl; i++)
				kb_strlcpy(g_owns[i], ids[i], sizeof(g_owns[i]));
			owns_write(p->name);
			proxy_into_scope(p, (long)pid);
			tracef("keeper %s: proxy %ld listening (%d policy words)",
			       p->name, (long)pid, np);
			return 0;
		}
		tracef("keeper %s: %s: %s", p->name, sock, strerror(errno));
	}
	close(sv[0]);
	kill(pid, SIGTERM);
	waitpid(pid, NULL, 0);
	unlink(bind);
	tracef("keeper %s: xdg-dbus-proxy did not come up", p->name);
	return -1;
}

/*
 * A BOX PODMAN HAS REMOVED TAKES ITS SCOPE WITH IT. An ephemeral box is
 * created --rm, so no `kdos-box remove` runs for it, and podman leaves the
 * scope it was given with the proxy's emptied leaf in it: run after run, the
 * box would gather scopes at `max` that System Monitor's KDOS page keeps
 * listing. So once the keeper has let go of its lock, the scope of a box
 * that is ephemeral or whose container is gone is removed when it is empty
 * (box_scope_reap). A kept box's scope stays: its container is started in
 * it again. The proxy's own scope goes with the keeper whatever the box is.
 */
static void scope_reap_at_stop(const Profile *p, const char *box)
{
	char state[64];

	if (g_bus_scope[0] &&
	    box_scope_reap("/sys/fs/cgroup", g_bus_scope, BOX_SCOPE_WAIT_MS) != 0)
		tracef("keeper %s: %s is left as it is", box, g_bus_scope);
	if (!g_scope[0])
		return;
	if (p->persist != PERSIST_EPHEMERAL) {
		box_state(box, state, sizeof(state));
		if (strcmp(state, "absent"))
			return;
	}
	if (box_scope_reap("/sys/fs/cgroup", g_scope, BOX_SCOPE_WAIT_MS) != 0)
		tracef("keeper %s: %s is left as it is", box, g_scope);
}

/*
 * A SIGHUP FROM A LAUNCH: the box has a launcher whose name the proxy does
 * not own. A proxy with the box's launchers as they are now replaces it for
 * new connections; the count in the names file goes up whether or not one
 * was needed or came up, which is what the launch waits for.
 */
static void proxy_refresh(const Profile *p, const char *pdir)
{
	char ids[KEEPER_MAX_OWNS][128];
	int n = box_owned(p->name, ids, KEEPER_MAX_OWNS), missing = 0;

	for (int i = 0; i < n && !missing; i++) {
		int have = 0;

		for (int k = 0; k < g_nowns && !have; k++)
			have = !strcmp(ids[i], g_owns[k]);
		missing = !have;
	}
	if (!missing || proxy_start(p, pdir) != 0)
		owns_write(p->name);
}

/* ── the box's container ───────────────────────────────────────────────── */

static long conmon_pid(const char *box)
{
	KbArgv a = {0};
	char buf[64] = "";

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--type");
	kb_argv_add(&a, "container");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.State.Status}} {{.State.ConmonPid}}");
	kb_argv_add(&a, box);
	kb_argv_end(&a);
	if (kb_run_capture(&a, buf, sizeof(buf)) != 0 ||
	    strncmp(buf, "running ", 8))
		return 0;
	return strtol(buf + 8, NULL, 10);
}

static int pid_fd(long pid)
{
#ifdef SYS_pidfd_open
	return (int)syscall(SYS_pidfd_open, (pid_t)pid, 0);
#else
	(void)pid;
	errno = ENOSYS;
	return -1;
#endif
}

/* ── the ledger ────────────────────────────────────────────────────────── */

typedef struct {
	long pid;
	int fd;		/* pidfd, or -1 where the kernel has none */
} App;

static App g_apps[KEEPER_MAX_APPS];
static int g_napps;

static int ledger_path(const char *box, char *out, size_t n)
{
	char sd[MAX_LINE];

	if (box_state_dir(sd, sizeof(sd)) != 0)
		return -1;
	return path_of(out, n, "%s/%s.apps", sd, box);
}

/*
 * WHETHER THE SESSION IS LOGGING OUT, asked of ksmserver when an application
 * exits. Its state is past Shutdown from the moment a logout starts until it
 * is cancelled, which covers KWin closing every window.
 */
static int session_ending(void)
{
	KbArgv a = {0};
	char out[64] = "";

	kb_argv_add(&a, "gdbus");
	kb_argv_add(&a, "call");
	kb_argv_add(&a, "--session");
	kb_argv_add(&a, "--timeout");
	kb_argv_add(&a, "2");
	kb_argv_add(&a, "--dest");
	kb_argv_add(&a, "org.kde.ksmserver");
	kb_argv_add(&a, "--object-path");
	kb_argv_add(&a, "/KSMServer");
	kb_argv_add(&a, "--method");
	kb_argv_add(&a, "org.kde.KSMServerInterface.isShuttingDown");
	kb_argv_end(&a);
	return kb_run_capture(&a, out, sizeof(out)) == 0 && strstr(out, "true");
}

/*
 * Rewrite the ledger with the line for `pid` dropped, or marked as closed by
 * the logout. Under the file's own lock, which every appender takes too, so a
 * launch that lands during the rewrite is neither lost nor duplicated.
 */
static void ledger_settle(const char *box, long pid, int by_logout)
{
	char path[MAX_LINE];
	size_t len = 0;
	char *text;
	KbBuf out = {0};
	int fd;

	if (ledger_path(box, path, sizeof(path)) != 0)
		return;
	fd = open(path, O_RDWR | O_CLOEXEC);
	if (fd < 0)
		return;
	if (flock(fd, LOCK_EX) != 0) {
		close(fd);
		return;
	}
	text = kb_read_all(path, &len);
	for (char *line = text, *nl; line && *line; line = nl) {
		long lp;
		char *rest;

		nl = strchr(line, '\n');
		if (nl)
			*nl++ = '\0';
		lp = strtol(line, &rest, 10);
		if (lp != pid) {
			kb_buf_printf(&out, "%s\n", line);
			continue;
		}
		if (!by_logout)
			continue;
		/* `<pid> <start> run <rest>` becomes `<pid> <start>
		 * logout:<time> <rest>`. */
		{
			unsigned long long st = strtoull(rest, &rest, 10);
			char *sp;

			while (*rest == ' ')
				rest++;
			sp = strchr(rest, ' ');
			kb_buf_printf(&out, "%ld %llu logout:%ld %s\n", lp, st,
				      (long)time(NULL), sp ? sp + 1 : "");
		}
	}
	free(text);
	if (ftruncate(fd, 0) == 0 && out.n)
		(void)!pwrite(fd, out.p, out.n, 0);
	kb_buf_free(&out);
	close(fd);
}

/* Watch every running launch the ledger names that is not watched yet. */
static void ledger_watch(const char *box)
{
	char path[MAX_LINE];
	size_t len = 0;
	char *text;

	if (ledger_path(box, path, sizeof(path)) != 0)
		return;
	text = kb_read_all(path, &len);
	for (char *line = text, *nl; line && *line; line = nl) {
		long pid;
		char *rest;
		unsigned long long st;
		int known = 0;

		nl = strchr(line, '\n');
		if (nl)
			*nl++ = '\0';
		pid = strtol(line, &rest, 10);
		st = strtoull(rest, &rest, 10);
		while (*rest == ' ')
			rest++;
		if (pid <= 1 || strncmp(rest, "run ", 4))
			continue;
		for (int i = 0; i < g_napps && !known; i++)
			known = g_apps[i].pid == pid;
		if (known || g_napps == KEEPER_MAX_APPS)
			continue;
		if (proc_start_time(pid) != st) {
			/* Gone before it was watched: nothing can say how it
			 * ended, and a guess would restore it. */
			ledger_settle(box, pid, 0);
			continue;
		}
		g_apps[g_napps].pid = pid;
		g_apps[g_napps].fd = pid_fd(pid);
		g_napps++;
	}
	free(text);
}

static void app_gone(const char *box, int i)
{
	ledger_settle(box, g_apps[i].pid, session_ending());
	if (g_apps[i].fd >= 0)
		close(g_apps[i].fd);
	g_apps[i] = g_apps[--g_napps];
}

/* ── the keeper ────────────────────────────────────────────────────────── */

static void watch_dirs(int in, const char *box, char *ledger_dir, size_t n)
{
	char d[MAX_LINE];

	inotify_add_watch(in, box_rundir(), IN_CREATE | IN_MOVED_TO);
	snprintf(d, sizeof(d), "%s/pulse", box_rundir());
	inotify_add_watch(in, d, IN_CREATE | IN_MOVED_TO);
	snprintf(d, sizeof(d), "%s/at-spi", box_rundir());
	inotify_add_watch(in, d, IN_CREATE | IN_MOVED_TO | IN_DELETE);
	if (box_state_dir(ledger_dir, n) == 0)
		inotify_add_watch(in, ledger_dir, IN_CLOSE_WRITE | IN_MODIFY);
	(void)box;
}

int cmd_keeper(const char *box)
{
	Profile p;
	char lockpath[MAX_LINE], pdir[MAX_LINE], ledger_dir[MAX_LINE];
	long conmon = 0;
	int lock, cfd = -1, in, hfd, restarts = 0, a11y = box_a11y_wanted();

	if (!box_name_ok(box) || box_private_dir(box, pdir, sizeof(pdir)) != 0 ||
	    keeper_lockpath(box, lockpath, sizeof(lockpath)) != 0)
		return 2;
	lock = kb_lock_file(lockpath, 1);
	if (lock < 0)
		return 0;
	profile_load(&p, box);
	signal(SIGPIPE, SIG_IGN);
	/* Blocked before the names file names this pid, so a launch's SIGHUP
	 * waits in the signalfd and never ends the keeper. */
	{
		sigset_t hup;

		sigemptyset(&hup);
		sigaddset(&hup, SIGHUP);
		sigprocmask(SIG_BLOCK, &hup, NULL);
		hfd = signalfd(-1, &hup, SFD_NONBLOCK | SFD_CLOEXEC);
	}

	if (proxy_start(&p, pdir) != 0) {
		close(lock);
		return 1;
	}

	/* The launch starts the container before it starts the keeper, but a
	 * start can still be settling; a minute is the longest a launch waits
	 * for a box to come up. */
	for (int i = 0; i < 120 && !conmon; i++) {
		conmon = conmon_pid(box);
		if (!conmon)
			usleep(500 * 1000);
	}
	if (!conmon) {
		char op[MAX_LINE];

		tracef("keeper %s: the box never ran", box);
		proxy_stop();
		if (g_bus_scope[0])
			box_scope_reap("/sys/fs/cgroup", g_bus_scope,
				       BOX_SCOPE_WAIT_MS);
		if (keeper_ownspath(box, op, sizeof(op)) == 0)
			unlink(op);
		close(lock);
		return 1;
	}
	cfd = pid_fd(conmon);

	in = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	if (in >= 0)
		watch_dirs(in, box, ledger_dir, sizeof(ledger_dir));
	rundir_link_sockets(box, p.audio, a11y);
	ledger_watch(box);
	tracef("keeper %s: watching conmon %ld", box, conmon);

	for (;;) {
		struct pollfd pf[4 + KEEPER_MAX_APPS];
		int n = 0, ci = -1, si = -1, ii = -1, hi = -1, ab, na, timeout = -1;

		if (cfd >= 0) {
			ci = n;
			pf[n].fd = cfd;
			pf[n++].events = POLLIN;
		} else {
			timeout = 2000;
		}
		if (g_sync >= 0) {
			si = n;
			pf[n].fd = g_sync;
			pf[n++].events = POLLIN;
		}
		if (in >= 0) {
			ii = n;
			pf[n].fd = in;
			pf[n++].events = POLLIN;
		}
		if (hfd >= 0) {
			hi = n;
			pf[n].fd = hfd;
			pf[n++].events = POLLIN;
		}
		ab = n;
		na = g_napps;
		for (int i = 0; i < na; i++) {
			pf[n].fd = g_apps[i].fd;
			pf[n++].events = POLLIN;
			if (g_apps[i].fd < 0)
				timeout = 2000;
		}
		if (poll(pf, (nfds_t)n, timeout) < 0 && errno != EINTR)
			break;

		if ((ci >= 0 && pf[ci].revents) || (cfd < 0 && kill(conmon, 0) != 0))
			break;
		if (si >= 0 && pf[si].revents) {
			/* The proxy died under a running box: the box has no
			 * bus until it is back. Bounded, so a proxy that dies
			 * at once is not restarted at the speed of fork. */
			proxy_stop();
			if (++restarts > 5 || proxy_start(&p, pdir) != 0)
				tracef("keeper %s: the proxy is gone", box);
		}
		if (hi >= 0 && pf[hi].revents) {
			struct signalfd_siginfo si_hup;

			while (read(hfd, &si_hup, sizeof(si_hup)) > 0)
				;
			proxy_refresh(&p, pdir);
		}
		/* Downwards, because app_gone() moves the last entry into the
		 * slot it empties, and that entry has then been looked at. */
		for (int i = na - 1; i >= 0; i--) {
			int gone = g_apps[i].fd >= 0 ? pf[ab + i].revents != 0
						     : kill(g_apps[i].pid, 0) != 0;
			if (gone)
				app_gone(box, i);
		}
		if (ii >= 0 && pf[ii].revents) {
			char ev[4096];

			while (read(in, ev, sizeof(ev)) > 0)
				;
			rundir_link_sockets(box, p.audio, a11y);
			ledger_watch(box);
		}
	}

	tracef("keeper %s: the box stopped", box);
	proxy_stop_all();
	{
		char sock[MAX_LINE + 32];

		snprintf(sock, sizeof(sock), "%s/%s", pdir, BOX_PROXY_LEAF);
		unlink(sock);
		if (keeper_ownspath(box, sock, sizeof(sock)) == 0)
			unlink(sock);
	}
	if (hfd >= 0)
		close(hfd);
	box_state_clear(box);
	/* Its stack goes with it, whatever stopped it (pack_box_release). An
	 * ephemeral box was created --rm and podman has removed it, so this is
	 * the last of it. */
	pack_box_release(box);
	if (cfd >= 0)
		close(cfd);
	close(lock);
	/* After the lock: a launch that finds no keeper starts a new one at
	 * once, and the wait for the scope to empty never delays it. */
	scope_reap_at_stop(&p, box);
	return 0;
}

/*
 * THE PROXY OWNS EVERY LAUNCHER THE BOX HAS NOW, or the keeper is asked to
 * make one that does and the launch waits for its answer. A launcher
 * exported into a running box names an application the running proxy was
 * never told of, and a GApplication that cannot own its id exits. No names
 * file is a keeper that has just started and read the launchers itself.
 */
static void owns_settle(const char *box)
{
	char path[MAX_LINE], ids[KEEPER_MAX_OWNS][128];
	int n = box_owned(box, ids, KEEPER_MAX_OWNS);
	long asked = -1;

	if (n == 0 || keeper_ownspath(box, path, sizeof(path)) != 0)
		return;
	for (int t = 0; t < 250; t++) {
		size_t len = 0;
		char *text = kb_read_all(path, &len), *end;
		long pid, gen;
		int missing = 0;

		if (!text)
			return;
		pid = strtol(text, &end, 10);
		gen = strtol(end, &end, 10);
		if (asked >= 0 && gen != asked) {
			free(text);
			return;
		}
		for (int i = 0; i < n && !missing && asked < 0; i++) {
			int have = 0;

			for (char *l = strchr(text, '\n'); l && !have;
			     l = strchr(l, '\n')) {
				size_t il = strlen(ids[i]);

				l++;
				have = !strncmp(l, ids[i], il) &&
				       (l[il] == '\n' || l[il] == '\0');
			}
			missing = !have;
		}
		free(text);
		if (asked < 0) {
			if (!missing || pid <= 1 || kill((pid_t)pid, SIGHUP) != 0)
				return;
			asked = gen;
		}
		usleep(20 * 1000);
	}
	tracef("keeper %s: no answer from the keeper for a new launcher", box);
}

/*
 * A launch's half: a keeper running for this box, and its socket there.
 * The lock answers whether one runs — a socket file can be a dead keeper's —
 * and a stale socket goes before a new keeper is started, so a launch never
 * hands the box a bus that does not answer.
 */
int keeper_ensure(const char *box, char *why, size_t n)
{
	char lockpath[MAX_LINE], pdir[MAX_LINE], sock[MAX_LINE + 32];
	char self[MAX_LINE];
	ssize_t sl;
	int fd;

	if (box_private_dir(box, pdir, sizeof(pdir)) != 0 ||
	    keeper_lockpath(box, lockpath, sizeof(lockpath)) != 0) {
		snprintf(why, n, "the box's runtime paths do not fit");
		return -1;
	}
	snprintf(sock, sizeof(sock), "%s/%s", pdir, BOX_PROXY_LEAF);
	fd = open(lockpath, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
	if (fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0) {
		char op[MAX_LINE];

		unlink(sock);
		/* A dead keeper's names file would name a pid that is no
		 * keeper's, and owns_settle signals that pid. */
		if (keeper_ownspath(box, op, sizeof(op)) == 0)
			unlink(op);
		close(fd);
		fd = -1;
		if (!kb_have_prog("xdg-dbus-proxy")) {
			snprintf(why, n, "xdg-dbus-proxy is not installed, so "
				 "the box would have no session bus");
			return -1;
		}
		sl = readlink("/proc/self/exe", self, sizeof(self) - 1);
		if (sl <= 0) {
			snprintf(why, n, "cannot find this program to start "
				 "the box's keeper");
			return -1;
		}
		self[sl] = '\0';
		{
			KbArgv a = {0};

			kb_argv_add(&a, self);
			kb_argv_add(&a, "keeper");
			kb_argv_add(&a, box);
			kb_argv_end(&a);
			kb_run_detach(&a);
		}
	}
	if (fd >= 0)
		close(fd);
	for (int i = 0; i < 250; i++) {
		struct stat st;

		if (stat(sock, &st) == 0 && S_ISSOCK(st.st_mode)) {
			owns_settle(box);
			return 0;
		}
		usleep(20 * 1000);
	}
	snprintf(why, n, "the box's bus proxy did not start within 5 s");
	return -1;
}
