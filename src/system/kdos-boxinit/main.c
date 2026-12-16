/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-boxinit — pid 1 inside a pack box
 * ---------------------------------
 *
 * distrobox-init is 900 lines of shell that reconciles a container image with
 * the host it is running on: it creates the user, fixes up sudo, links host
 * paths and finally prints `container_setup_done`, which is the marker
 * `box_wait_ready()` polls for. A pack box needs a small, specific part of
 * that, because most of what distrobox-init reconciles is either fixed by the
 * flags the launcher creates the box with or has no use in a box nobody logs
 * in to.
 *
 * WHAT IT DOES, and each line of it is something the launch path already
 * depends on:
 *
 *   - creates the group and the user matching the HOST's, so `$HOME` — which
 *     is bind-mounted from the host and owned by that uid — belongs to
 *     somebody inside the container as well as outside it;
 *   - makes sure that home exists and is on the PATH's mind;
 *   - exports a PATH that includes /usr/games, because Debian's games live
 *     there and a launcher for one otherwise dies on "not found";
 *   - writes /usr/local/bin/xdg-open, so a boxed program that opens a link
 *     or a file reaches the HOST through the OpenURI portal — the box's own
 *     xdg-open would look for a browser inside the container and find none;
 *   - writes /etc/asound.conf, so ALSA's `default` in the box is the host's
 *     PipeWire and not the card: a box that opens the card directly holds it
 *     exclusively and silences the rest of the machine;
 *   - prints `container_setup_done` on stdout, where podman logs keep it, and
 *     `box_setup_done()` looks for it;
 *   - then stays alive as pid 1, reaping whatever the box's processes orphan.
 *
 * AND, AS `kdos-boxinit --launch <uid> <gid> <pid>[,<pid>…] <program> …`,
 * IT STARTS ONE APPLICATION at the first of those pids that is free.
 * kdos-appbox runs it as the box's root through `podman exec` in a box with
 * a PID namespace of its own, which the launch becomes (launch()).
 *
 * IT IS PID 1 AND MUST BEHAVE LIKE ONE. A pid 1 that exits takes the container
 * with it, and a pid 1 that does not reap leaves a zombie per exited app until
 * the pid table fills. Neither is a thing to discover in a box somebody is
 * working in.
 *
 * NO SHELL, ANYWHERE. The user name, the home path and the shell all arrive
 * from the environment the launcher set, and a shell in the middle of that is
 * an injection point in a program running as the container's root.
 */

#include <errno.h>
#include <fcntl.h>
#include <linux/sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include "kbase.h"

/* libkbase's, so pid 1's children and `podman exec` cannot disagree. */
#define BOXINIT_PATH KB_BOX_PATH

static const char *env_or(const char *name, const char *dflt)
{
	const char *v = getenv(name);
	return v && *v ? v : dflt;
}

/*
 * Put a record into a colon-separated database, REPLACING one that is already
 * there for the same name or id rather than leaving it alone. A NULL id
 * matches by name alone: /etc/shadow's third field is the last-change date,
 * not an id, and comparing the uid against it would replace another user's
 * record whose date happens to read the same.
 *
 * A pack may carry its own entry for this user, and a WRONG one is worse than
 * none: the base pack ships `kdos:*:1000:1000:KDOS Test:/:/bin/sh`, whose home
 * is `/`, so `podman exec --user=1000` gives every application HOME=/ and none
 * of them reads ~/.config, ~/.themes or ~/.icons. Measured as a boxed GTK4 app
 * in libadwaita's own light theme on a phosphor desktop, with the palette
 * sitting correctly in a $HOME the app never looked at.
 *
 * Matching this user's HOST record is the whole reason this program creates
 * the account at all, so it wins over whatever the image put there. Appending
 * a second line instead would make every lookup ambiguous, which is what the
 * name/id check was there to prevent.
 *
 * Written atomically: /etc/passwd with a failed write in the middle of it is a
 * container with no users in it.
 */
static int ensure_record(const char *path, const char *name, const char *id,
			 const char *line)
{
	size_t len = 0;
	char *text = kb_read_all(path, &len);
	char *out, *cur, *save;
	size_t cap;
	int replaced = 0;
	int rc;

	if (!text) {
		FILE *f = fopen(path, "a");
		if (!f)
			return -1;
		fputs(line, f);
		return fclose(f) == 0 ? 0 : -1;
	}

	cap = len + strlen(line) + 2;
	out = calloc(1, cap);
	if (!out) {
		free(text);
		return -1;
	}

	for (cur = strtok_r(text, "\n", &save); cur;
	     cur = strtok_r(NULL, "\n", &save)) {
		char probe[512];
		char *colon, *second, *third;
		int match = 0;

		kb_strlcpy(probe, cur, sizeof(probe));
		colon = strchr(probe, ':');
		if (colon) {
			*colon = 0;
			if (!strcmp(probe, name)) {
				match = 1;
			} else if (id) {
				/* name:x:<id>: — the third field */
				second = strchr(colon + 1, ':');
				if (second) {
					third = strchr(second + 1, ':');
					if (third)
						*third = 0;
					if (!strcmp(second + 1, id))
						match = 1;
				}
			}
		}
		if (match) {
			if (!replaced) {
				strcat(out, line);
				replaced = 1;
			}
			/* a duplicate for the same user is dropped */
		} else {
			strcat(out, cur);
			strcat(out, "\n");
		}
	}
	if (!replaced)
		strcat(out, line);

	rc = kb_write_file_atomic(path, out);
	free(out);
	free(text);
	return rc;
}

/*
 * "OPEN THIS" FROM INSIDE A BOX MEANS ON THE HOST. jupyter opens its notebook
 * in a browser, every help menu opens a URL, a file manager double-click opens
 * a document — all through xdg-open, which inside a Debian rootfs walks a list
 * of browsers the box does not carry and gives up. The box's filtered bus
 * (the keeper's proxy, $DBUS_SESSION_BUS_ADDRESS) lets
 * org.freedesktop.portal.* through, so the OpenURI portal on the host is one
 * method call away. xdg-desktop-portal launches the host's default handler for
 * the type, host or boxed, and asks through xdg-desktop-portal-kde's
 * application chooser when nothing is the default. A URL goes to OpenURI. A
 * file goes to OpenFile as a descriptor the script opens on fd 3, and a
 * file:// URL is unwrapped to its path first, its percent escapes decoded
 * byte by byte (Qt and GLib encode a space or a non-ASCII name that way): OpenURI
 * refuses every file:// URI, and refuses it after the call has returned, so a
 * file sent that way opens nothing. A plain path is taken as it is, `%` and
 * all. The descriptor crosses
 * the keeper's proxy, and the portal opens the file it names.
 *
 * gdbus carries the call (`libglib2.0-bin` in the base pack); a base without
 * it — alpine — gets a script that says so rather than one that fails inside
 * a browser lookup. /usr/local/bin is first on the box PATH, so this shadows
 * the packaged xdg-open; x-www-browser and sensible-browser are the other two
 * names Debian software opens a URL through.
 */
static const char XDG_OPEN[] =
"#!/bin/sh\n"
"# KDOS: a box opens things on the host, through the OpenURI portal.\n"
"[ $# -ge 1 ] || { echo \"usage: xdg-open <file|url>\" >&2; exit 1; }\n"
"u=$1\n"
"command -v gdbus >/dev/null 2>&1 ||\n"
"  { echo \"xdg-open: no gdbus in this box, cannot reach the host portal\" >&2; exit 3; }\n"
"call() { exec gdbus call --session --dest org.freedesktop.portal.Desktop \\\n"
"  --object-path /org/freedesktop/portal/desktop \\\n"
"  --method \"org.freedesktop.portal.OpenURI.$1\" \"\" \"$2\" \"{}\" >/dev/null; }\n"
"case \"$u\" in\n"
"  file://*) u=${u#file://} d=\n"
"    while :; do\n"
"      case \"$u\" in *%*) ;; *) break ;; esac\n"
"      d=$d${u%%\\%*} u=${u#*%}\n"
"      case \"$u\" in\n"
"        [0-9A-Fa-f][0-9A-Fa-f]*) h=${u%\"${u#??}\"} u=${u#??}\n"
"          x=$(printf \"\\\\$(printf %o $((0x$h)))x\") d=$d${x%x} ;;\n"
"        *) d=$d% ;;\n"
"      esac\n"
"    done\n"
"    u=$d$u ;;\n"
"  *://*|mailto:*) call OpenURI \"$u\" ;;\n"
"esac\n"
"[ -e \"$u\" ] || { echo \"xdg-open: $u: no such file\" >&2; exit 2; }\n"
"exec 3<\"$u\"\n"
"call OpenFile \"handle 3\"\n";

static void install_xdg_open(void)
{
	static const char *const names[] = {
		"/usr/local/bin/x-www-browser", "/usr/local/bin/sensible-browser",
		NULL };
	const char *path = "/usr/local/bin/xdg-open";

	kb_mkdir_p("/usr/local/bin");
	if (kb_write_file_atomic(path, XDG_OPEN) != 0) {
		kb_warn("could not write %s", path);
		return;
	}
	chmod(path, 0755);
	for (int i = 0; names[i]; i++) {
		unlink(names[i]);
		if (symlink("xdg-open", names[i]) != 0)
			kb_warn("could not link %s", names[i]);
	}
}

/*
 * ALSA'S `default` INSIDE THE BOX, and the one file that chooses it.
 * alsa.conf's @hooks read /etc/asound.conf; a box that has none resolves
 * `default` to alsa-lib's built-in plug -> softvol -> dmix card chain, and
 * because /dev is shared and the host `audio` group survives the keep-id user
 * namespace that open SUCCEEDS — it takes the card exclusively, so the box
 * gets sound and everything else on the machine, the host's PipeWire
 * included, goes silent until the box stops.
 *
 * THE `!` IS NOT STYLE. The hooks run after the rest of alsa.conf is parsed,
 * so `pcm.default` already exists there as a string. A plain `pcm.default
 * { ... }` does not lose a race, it aborts the whole config load, and every
 * program in the box then has no ALSA configuration at all rather than no
 * override.
 *
 * ONLY WHERE THE PLUGIN EXISTS. `type pulse` is libasound2-plugins', which
 * the Debian base pack carries; a base that does not — alpine — would get a
 * `default` naming a plugin it cannot load, which is louder than the card
 * chain but no more useful. The failure the guard buys is silence, not an
 * aborted configuration.
 *
 * It moves `default` and nothing else: `hw:0` and `sysdefault` still name the
 * card, which the shared /dev still reaches.
 */
static const char ASOUND_CONF[] =
"# KDOS: a box plays through the host's PipeWire, not through the card.\n"
"pcm.!default {\n"
"\ttype pulse\n"
"\thint {\n"
"\t\tshow on\n"
"\t\tdescription \"Default Audio Device (host PipeWire)\"\n"
"\t}\n"
"}\n"
"\n"
"ctl.!default {\n"
"\ttype pulse\n"
"}\n";

static void install_asound_conf(void)
{
	if (!kb_path_exists("/usr/lib/x86_64-linux-gnu/alsa-lib/"
			    "libasound_module_pcm_pulse.so"))
		return;
	if (kb_write_file_atomic("/etc/asound.conf", ASOUND_CONF) != 0)
		kb_warn("could not write /etc/asound.conf");
}

static void reap(int sig)
{
	(void)sig;
	while (waitpid(-1, NULL, WNOHANG) > 0)
		;
}

static volatile sig_atomic_t stopping;

#ifndef CAP_CHECKPOINT_RESTORE
#define CAP_CHECKPOINT_RESTORE 40
#endif
#ifndef SYS_clone3
#define SYS_clone3 435
#endif
#define LAUNCH_PIDS_MAX 16

static volatile pid_t g_app;

static void pass_on(int sig)
{
	if (g_app > 0)
		kill(g_app, sig);
}

static int number(const char *s, long lo, long hi, long *out)
{
	char *end;
	long v;

	if (!s || !*s)
		return -1;
	errno = 0;
	v = strtol(s, &end, 10);
	if (errno || *end || v < lo || v > hi)
		return -1;
	*out = v;
	return 0;
}

/* `<pid>[,<pid>…]`, each from 2 to the largest pid_max a kernel takes, with
 * no empty field. Returns how many, or -1. */
static int pid_list(const char *s, long *pids, int max)
{
	char *end;
	int n = 0;

	if (!s)
		return -1;
	for (;;) {
		if (n == max || *s < '0' || *s > '9')
			return -1;
		errno = 0;
		pids[n] = strtol(s, &end, 10);
		if (errno || pids[n] < 2 || pids[n] > 4194303L)
			return -1;
		n++;
		if (!*end)
			return n;
		if (*end != ',')
			return -1;
		s = end + 1;
	}
}

/*
 * THE APPLICATION'S PROCESS, MADE AT THE FIRST OF `pids` THAT NO PROCESS
 * HOLDS. clone3() with set_tid asks the kernel for that pid in the box's PID
 * namespace and fails with EEXIST while a process holds it, so the next is
 * tried; the pid is taken by the same call that makes the process, and no
 * other process of the box can take it in between. Only a holder of
 * CAP_CHECKPOINT_RESTORE in the user namespace that owns the PID namespace
 * may name a pid, which kdos-appbox gives the box's root: a box created
 * without it, or sharing the host's namespace, refuses (EPERM), as does a
 * kernel or a seccomp filter without clone3 (ENOSYS), and the application is
 * forked at whatever pid comes next, with a warning.
 *
 * The child of a raw clone3() is not fork()'s: libc's record of its thread
 * is still the parent's, so the child makes system calls and the exec and
 * nothing that reads that record.
 */
static pid_t fork_at(const long *pids, int n)
{
	struct clone_args ca;
	pid_t want;
	long r;

	for (int i = 0; i < n; i++) {
		want = (pid_t)pids[i];
		memset(&ca, 0, sizeof(ca));
		ca.exit_signal = SIGCHLD;
		ca.set_tid = (uint64_t)(uintptr_t)&want;
		ca.set_tid_size = 1;
		r = syscall(SYS_clone3, &ca, sizeof(ca));
		if (r >= 0)
			return (pid_t)r;
		if (errno != EEXIST) {
			kb_warn("cannot choose the application's pid (%s): its "
				"tray icon may not show", strerror(errno));
			return fork();
		}
	}
	kb_warn("every tray pid of the box is taken: the application starts "
		"at the next pid and its tray icon may not show");
	return fork();
}

/*
 * THE LAUNCH. It runs as the box's root, the one account that may choose a
 * pid, and the application must not: the child drops CAP_CHECKPOINT_RESTORE
 * from its bounding set, so not even a set-user-ID program of the box can
 * gain it, then takes the user's gid and uid and checks it holds them before
 * the exec, and exits 126 rather than run anything as root. The
 * supplementary groups are left as podman gave them, which keeps the host
 * groups (`audio`, `video`, `render`) a box reaches its devices through: the
 * user namespace maps none of them, so no call could give them back.
 *
 * THIS PROCESS STAYS AS THE APPLICATION'S PARENT, because it is what `podman
 * exec` waits for: it exits with the application's status, 128 plus the
 * signal for one a signal ended. SIGTERM, SIGHUP, SIGUSR1 and SIGUSR2 are
 * passed on; SIGINT and SIGQUIT are ignored, because a terminal sends them to
 * its whole foreground group, the application included, and passing them on
 * would deliver each twice. The signals are blocked across the clone, so
 * none arrives before there is a child to pass it to.
 */
static int launch(int argc, char **argv)
{
	static const int passed[] = { SIGTERM, SIGHUP, SIGUSR1, SIGUSR2 };
	long uid, gid, pids[LAUNCH_PIDS_MAX];
	sigset_t block, old;
	struct sigaction sa;
	int npids, st = 0;
	pid_t pid;

	if (argc < 6 || number(argv[2], 0, 4294967294L, &uid) ||
	    number(argv[3], 0, 4294967294L, &gid) ||
	    (npids = pid_list(argv[4], pids, LAUNCH_PIDS_MAX)) < 0) {
		kb_warn("usage: kdos-boxinit --launch <uid> <gid> "
			"<pid>[,<pid>…] <program> [argument …]");
		return 125;
	}

	sigemptyset(&block);
	for (size_t i = 0; i < sizeof(passed) / sizeof(passed[0]); i++)
		sigaddset(&block, passed[i]);
	sigprocmask(SIG_BLOCK, &block, &old);
	pid = fork_at(pids, npids);
	if (pid < 0) {
		kb_warn("fork: %s", strerror(errno));
		return 125;
	}
	if (pid == 0) {
		sigprocmask(SIG_SETMASK, &old, NULL);
		prctl(PR_CAPBSET_DROP, CAP_CHECKPOINT_RESTORE, 0, 0, 0);
		if (setgid((gid_t)gid) != 0 || setuid((uid_t)uid) != 0 ||
		    getuid() != (uid_t)uid || geteuid() != (uid_t)uid ||
		    getgid() != (gid_t)gid || getegid() != (gid_t)gid) {
			kb_warn("cannot become %ld:%ld: %s", uid, gid,
				strerror(errno));
			_exit(126);
		}
		execvp(argv[5], argv + 5);
		kb_warn("%s: %s", argv[5], strerror(errno));
		_exit(127);
	}

	g_app = pid;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = pass_on;
	for (size_t i = 0; i < sizeof(passed) / sizeof(passed[0]); i++)
		sigaction(passed[i], &sa, NULL);
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	sigprocmask(SIG_SETMASK, &old, NULL);

	while (waitpid(pid, &st, 0) < 0)
		if (errno != EINTR)
			return 125;
	if (WIFSIGNALED(st))
		return 128 + WTERMSIG(st);
	return WEXITSTATUS(st);
}

static void stop(int sig)
{
	(void)sig;
	stopping = 1;
}

int main(int argc, char **argv)
{
	const char *user = env_or("KDOS_BOX_USER", "kdos");
	const char *uid = env_or("KDOS_BOX_UID", "1000");
	const char *gid = env_or("KDOS_BOX_GID", "1000");
	const char *home = env_or("KDOS_BOX_HOME", "/home/kdos");
	const char *shell = env_or("KDOS_BOX_SHELL", "/bin/bash");
	const char *box = env_or("KDOS_BOX", "box");
	char line[1024];
	struct sigaction sa;

	kb_set_progname("kdos-boxinit");
	if (argc > 1 && !strcmp(argv[1], "--launch"))
		return launch(argc, argv);

	snprintf(line, sizeof(line), "%s:x:%s:\n", user, gid);
	ensure_record("/etc/group", user, gid, line);

	snprintf(line, sizeof(line), "%s:x:%s:%s::%s:%s\n", user, uid, gid, home,
		 shell);
	ensure_record("/etc/passwd", user, uid, line);

	/*
	 * A locked password, not an empty one. Nothing in this design logs in
	 * to a box — every entry is a `podman exec` from a process that is
	 * already the user — so an account that can be authenticated to is a
	 * surface with no purpose.
	 */
	snprintf(line, sizeof(line), "%s:!:20000:0:99999:7:::\n", user);
	ensure_record("/etc/shadow", user, NULL, line);

	/* The home is bind-mounted from the host and already exists; making it
	 * covers the private-home case, where the profile pointed somewhere
	 * that does not exist yet. */
	kb_mkdir_p(home);
	install_xdg_open();
	install_asound_conf();

	setenv("PATH", BOXINIT_PATH, 1);
	setenv("HOME", home, 1);

	/*
	 * The readiness marker. `box_setup_done()` greps podman's logs for it,
	 * and `box_wait_ready()` polls that — so this line, on stdout,
	 * unbuffered, IS the contract between the container and the launcher.
	 * Printing it before the records above were written would let a launch
	 * exec into a box with no user in it.
	 */
	printf("container_setup_done\n");
	fflush(stdout);

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = reap;
	sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
	sigaction(SIGCHLD, &sa, NULL);
	sa.sa_handler = stop;
	sa.sa_flags = 0;
	sigaction(SIGTERM, &sa, NULL);
	sigaction(SIGINT, &sa, NULL);

	/*
	 * pid 1 for the life of the box. `pause()` rather than a sleep loop:
	 * there is nothing to poll, the signal handlers do the work, and a
	 * process that wakes up once a second inside every running box is a
	 * cost the energy report would eventually have to explain.
	 */
	while (!stopping)
		pause();
	fprintf(stderr, "kdos-boxinit: %s stopping\n", box);
	return 0;
}
