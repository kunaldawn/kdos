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
 * Process, path and locking helpers belong in libkbase and not here: a second
 * copy of them beside the installer's drifts from it quietly, and the two
 * disagree about the cases nobody tests. What stays in this file is what only
 * appbox has a use for.
 *
 * The no-shell rule holds here as it does there: app names, package names
 * and file arguments all reach this program from .desktop files and the
 * command line, and a shell in the middle turns any of them into an injection
 * point.
 */

#include "kdos-appbox.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/vfs.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* A process's start time in clock ticks, field 22 of /proc/<pid>/stat: what
 * tells the pid a ledger line names from a later process given the same
 * number. 0 when the process is gone. The command name is skipped past its
 * LAST `)`, because a name may itself contain one. */
unsigned long long proc_start_time(long pid)
{
	char path[64], st[1024], *rp, *tok, *save = NULL;
	int field = 3;

	snprintf(path, sizeof(path), "/proc/%ld/stat", pid);
	if (kb_read_file(path, st, sizeof(st)) <= 0)
		return 0;
	rp = strrchr(st, ')');
	if (!rp || !rp[1])
		return 0;
	for (tok = strtok_r(rp + 2, " ", &save); tok;
	     tok = strtok_r(NULL, " ", &save), field++)
		if (field == 22)
			return strtoull(tok, NULL, 10);
	return 0;
}

void usage_die(const char *fmt, ...)
{
	va_list ap;

	fflush(stdout);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(2);
}

/* Stage timings, so "why did that take so long" stays answerable afterwards. */
void tracef(const char *fmt, ...)
{
	char *path = kb_path_join(kb_runtime_dir(), "kdos-appbox.trace");
	FILE *f = fopen(path, "a");
	struct timespec ts;
	va_list ap;

	free(path);
	if (!f)
		return;
	clock_gettime(CLOCK_REALTIME, &ts);
	fprintf(f, "%ld.%06ld ", (long)ts.tv_sec, ts.tv_nsec / 1000);
	va_start(ap, fmt);
	vfprintf(f, fmt, ap);
	va_end(ap);
	fputc('\n', f);
	fclose(f);
}

/*
 * Desktop notification straight over the bus, through gdbus, which glib
 * already puts on the host: this program compiles in its libk* sources and
 * links no library of anybody else's, libnotify included. Only reachable at
 * all because the session bus lives at a fixed path in $XDG_RUNTIME_DIR,
 * which the appbox shares. The sender and the x-kde-appname hint are
 * kb_notify's, "KDOS Tools" and kdos, so a box's notices join the KDOS tools'
 * one history group in Plasma.
 */
static void call_args(KbArgv *a, const char *method)
{
	kb_argv_add(a, "gdbus");
	kb_argv_add(a, "call");
	kb_argv_add(a, "--timeout");
	kb_argv_add(a, "2");
	kb_argv_add(a, "--session");
	kb_argv_add(a, "--dest");
	kb_argv_add(a, "org.freedesktop.Notifications");
	kb_argv_add(a, "--object-path");
	kb_argv_add(a, "/org/freedesktop/Notifications");
	kb_argv_add(a, "--method");
	kb_argv_addf(a, "org.freedesktop.Notifications.%s", method);
}

/*
 * A STRING gdbus READS BACK AS ITSELF. It parses each argument as a GVariant
 * and only then falls back to the bare text, so an application's name that
 * holds a quote is a value cut short, or no call at all.
 */
static void add_string(KbArgv *a, const char *s)
{
	KbBuf b = {0};

	kb_buf_str(&b, "'");
	for (; *s; s++) {
		if (*s == '\'' || *s == '\\')
			kb_buf_str(&b, "\\");
		kb_buf_add(&b, (unsigned char)*s < 0x20 ? " " : s, 1);
	}
	kb_buf_str(&b, "'");
	kb_argv_addf(a, "%s", b.p);
	kb_buf_free(&b);
}

static void notify_args(KbArgv *a, unsigned id, const char *summary,
			const char *body, const char *icon, int ms)
{
	call_args(a, "Notify");
	kb_argv_add(a, "KDOS Tools");
	kb_argv_addf(a, "%u", id);
	add_string(a, icon);
	add_string(a, summary);
	add_string(a, body);
	kb_argv_add(a, "[]");
	kb_argv_add(a, "{'x-kde-appname': <'kdos'>}");
	kb_argv_addf(a, "%d", ms);
	kb_argv_end(a);
}

/*
 * THE NOTICE A COLD LAUNCH PUTS UP. Its id comes back from the notification
 * server, and the launch does not wait for it: gdbus is left running on a
 * pipe, and the answer is read when the notice is taken down or written over,
 * by when it has long been given. It stands for as long as Plasma's own
 * starting feedback does (klaunchrc), should the launch be killed. A launch
 * that gives up takes it down as it exits; the keeper it forked, which has a
 * copy of all this, never does.
 */
#define NOTICE_MS 30000

static pid_t notice_pid, notice_owner;
static int notice_fd = -1;

void notice_start(const char *summary, const char *body, const char *icon)
{
	KbArgv a = {0};
	int fd[2];

	if (notice_fd >= 0 || pipe2(fd, O_CLOEXEC) != 0)
		return;
	notify_args(&a, 0, summary, body, icon, NOTICE_MS);
	notice_pid = fork();
	if (notice_pid == 0) {
		int null = open("/dev/null", O_RDWR);

		if (null >= 0) {
			dup2(null, STDIN_FILENO);
			dup2(null, STDERR_FILENO);
		}
		dup2(fd[1], STDOUT_FILENO);
		kb_child_reset_signals();
		execvp(a.v[0], (char *const *)a.v);
		_exit(127);
	}
	close(fd[1]);
	if (notice_pid < 0) {
		close(fd[0]);
		return;
	}
	notice_fd = fd[0];
	notice_owner = getpid();
	atexit(notice_end);
}

/* The notice's id, and the notice no longer ours to take down; 0 when there is
 * none. gdbus answers `(uint32 7,)`, and ends within its own timeout. */
static unsigned notice_take(void)
{
	char buf[64];
	size_t got = 0;
	const char *p;

	if (notice_fd < 0 || notice_owner != getpid())
		return 0;
	while (got < sizeof(buf) - 1) {
		struct pollfd pf = { .fd = notice_fd, .events = POLLIN };
		ssize_t r;

		if (poll(&pf, 1, 2500) <= 0)
			break;
		r = read(notice_fd, buf + got, sizeof(buf) - 1 - got);
		if (r < 0 && errno == EINTR)
			continue;
		if (r <= 0)
			break;
		got += (size_t)r;
	}
	buf[got] = '\0';
	close(notice_fd);
	notice_fd = -1;
	p = strstr(buf, "uint32 ");
	/* One that has not answered by now is stuck on a bus that does not
	 * answer either, and is not waited for. */
	if (!p)
		kill(notice_pid, SIGKILL);
	waitpid(notice_pid, NULL, 0);
	return p ? (unsigned)strtoul(p + 7, NULL, 10) : 0;
}

void notice_end(void)
{
	unsigned id = notice_take();
	KbArgv a = {0};

	if (!id)
		return;
	call_args(&a, "CloseNotification");
	kb_argv_addf(&a, "%u", id);
	kb_argv_end(&a);
	kb_run_detach(&a);
}

/* The body is markup to Plasma, and a reason is podman's or a file's words: a
 * `<` in one would take what follows it out of sight. */
void notify(const char *summary, const char *body)
{
	KbArgv a = {0};
	KbBuf b = {0};

	kb_buf_str(&b, "");
	for (; *body; body++) {
		if (*body == '&')
			kb_buf_str(&b, "&amp;");
		else if (*body == '<')
			kb_buf_str(&b, "&lt;");
		else
			kb_buf_add(&b, body, 1);
	}
	notify_args(&a, notice_take(), summary, b.p, "distributor-logo-kdos",
		    8000);
	kb_buf_free(&b);
	kb_run_detach(&a);
}

/*
 * THE FILESYSTEM A PATH'S WRITES WOULD LAND ON, asked of the nearest directory
 * that exists: a box's layer directory or podman's storage is often not made
 * yet when the question is asked, and its parent is where it will be made.
 */
static int nearest_dir(const char *path, char *out, size_t n)
{
	kb_strlcpy(out, path, n);
	while (out[0] && !kb_is_dir(out)) {
		char *slash = strrchr(out, '/');

		if (!slash)
			return -1;
		if (slash == out) {
			out[1] = '\0';
			break;
		}
		*slash = '\0';
	}
	return out[0] ? 0 : -1;
}

/*
 * AN OVERLAY IS MEMORY UNLESS ITS UPPER IS THE PERSISTENCE STORE. A live
 * session whose `kdos persist` store is in use mounts it at /mnt/persist and
 * puts the overlay's upper there, so its writes outlast the session; any other
 * overlay on a live medium has a tmpfs upper.
 */
int fs_in_memory(const char *path)
{
	char dir[MAX_LINE];
	struct statfs st;

	if (nearest_dir(path, dir, sizeof(dir)) != 0 || statfs(dir, &st) != 0)
		return 0;
	if ((unsigned long)st.f_type == FS_TMPFS_MAGIC)
		return 1;
	if ((unsigned long)st.f_type != FS_OVERLAY_MAGIC)
		return 0;
	{
		size_t len = 0;
		char *mounts = kb_read_all("/proc/mounts", &len);
		int persist = mounts && strstr(mounts, " /mnt/persist ") != NULL;

		free(mounts);
		return !persist;
	}
}

int fs_is_overlay(const char *path)
{
	char dir[MAX_LINE];
	struct statfs st;

	if (nearest_dir(path, dir, sizeof(dir)) != 0 || statfs(dir, &st) != 0)
		return 0;
	return (unsigned long)st.f_type == FS_OVERLAY_MAGIC;
}

unsigned long long fs_free_bytes(const char *path)
{
	char dir[MAX_LINE];
	struct statvfs st;

	if (nearest_dir(path, dir, sizeof(dir)) != 0 || statvfs(dir, &st) != 0)
		return 0;
	return (unsigned long long)st.f_bavail * st.f_frsize;
}

/* rootless podman's default graph root: $XDG_DATA_HOME/containers/storage,
 * else ~/.local/share/containers/storage. */
void podman_storage_dir(char *out, size_t n)
{
	const char *xdg = getenv("XDG_DATA_HOME");

	if (xdg && *xdg == '/')
		snprintf(out, n, "%s/containers/storage", xdg);
	else
		snprintf(out, n, "%s/.local/share/containers/storage",
			 kb_home_dir());
}

int run_last_line(const KbArgv *a, char *why, size_t n)
{
	char err[4096];
	int rc = kb_run_feed_env(a, NULL, 0, "", 0, err, sizeof(err));
	char *end, *line;

	if (rc == 0)
		return 0;
	end = err + strlen(err);
	while (end > err && (end[-1] == '\n' || end[-1] == '\r' ||
			     end[-1] == ' '))
		*--end = '\0';
	line = strrchr(err, '\n');
	line = line ? line + 1 : err;
	/* podman's own prefix, and a KDOS program's name before its colon. */
	if (!strncmp(line, "Error: ", 7))
		line += 7;
	else if (!strncmp(line, "kdos-box: ", 10))
		line += 10;
	else if (!strncmp(line, "kdos-appbox: ", 13))
		line += 13;
	if (*line)
		kb_strlcpy(why, line, n);
	else
		snprintf(why, n, "%s exited %d", a->v[0], rc);
	return rc;
}
