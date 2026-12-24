/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   job.c — the programs that do the work, and waiting for them
 *
 * A LONG RUN IS A CHILD WITH A PIPE. `kdos update apply --progress 3` writes
 * one line per event to descriptor 3 (update.c says which), and this file
 * reads those lines as they come and hands each to bus.c, which turns them
 * into a reply, a Progress change or a JobRemoved. The run is finished when
 * the child has exited AND its pipe is at end of file, whichever comes last,
 * so no line written just before the exit is lost.
 *
 * A SHORT RUN IS WAITED FOR. `kdos-bootctl status`, `try` and `mark-good`
 * each read or write one small file on the ESP and exit; run_sync waits for
 * one with the bus unattended for those milliseconds rather than splitting
 * every caller into two halves. The one longer run is a root's first
 * confirmed boot, whose `mark-good` also mounts each other ESP read-only to
 * look for another system's loader.
 *
 * THE WAIT HAS A LIMIT, su.sync_limit seconds (--sync-limit, 20 by default:
 * under the 25 seconds a D-Bus caller waits for a reply by default). A run
 * still going then is killed with its whole process group, reported, and
 * counts as failed with RUN_TIMEOUT; an unbounded wait would leave both names
 * unanswered for as long as an ESP read or mount stays stuck. A child stuck
 * in the kernel outlives SIGKILL; it is not waited for here but reaped by
 * child_reap whenever it ends, and until then another run of the same
 * subcommand is refused at once rather than stalling on the same device.
 *
 * Every child execs an argument vector, never a shell, starts with the
 * signals a process starts with, and has /dev/null for its input. Its output
 * is this daemon's stderr, which the supervisor files in syslog.
 * ---------------------------------
 */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "sysupdated.h"

/* A child starts with an empty mask: this process blocks SIGCHLD and SIGTERM
 * for its signalfd, and a blocked mask survives exec. */
static void child_setup(void)
{
	sigset_t empty;
	sigemptyset(&empty);
	sigprocmask(SIG_SETMASK, &empty, NULL);
	kb_child_reset_signals();
	int null = open("/dev/null", O_RDONLY);
	if (null >= 0) {
		dup2(null, STDIN_FILENO);
		if (null > STDERR_FILENO)
			close(null);
	}
}

Child *child_spawn(const char *const *argv, int progress, int kind)
{
	int p[2] = { -1, -1 };

	if (progress && pipe2(p, O_CLOEXEC) != 0) {
		su_log("pipe: %s", strerror(errno));
		return NULL;
	}
	pid_t pid = fork();
	if (pid < 0) {
		su_log("fork: %s", strerror(errno));
		if (progress) {
			close(p[0]);
			close(p[1]);
		}
		return NULL;
	}
	if (pid == 0) {
		child_setup();
		dup2(STDERR_FILENO, STDOUT_FILENO);
		if (progress) {
			/* Descriptor 3 exactly, open across the exec. */
			if (p[1] == 3)
				fcntl(3, F_SETFD, 0);
			else if (dup2(p[1], 3) < 0)
				_exit(127);
		}
		execvp(argv[0], (char *const *)argv);
		_exit(127);
	}
	Child *c = kb_calloc(1, sizeof(*c));
	c->pid = pid;
	c->kind = kind;
	c->fd = -1;
	if (progress) {
		close(p[1]);
		c->fd = p[0];
		fcntl(c->fd, F_SETFL, O_NONBLOCK);
	}
	c->next = su.children;
	su.children = c;
	return c;
}

void child_poll_fds(struct pollfd *pfd, int *n, int cap)
{
	for (Child *c = su.children; c && *n < cap; c = c->next)
		if (c->fd >= 0) {
			pfd[*n].fd = c->fd;
			pfd[*n].events = POLLIN;
			pfd[*n].revents = 0;
			(*n)++;
		}
}

static void child_finish(Child *c)
{
	Child **pp = &su.children;
	while (*pp && *pp != c)
		pp = &(*pp)->next;
	if (*pp)
		*pp = c->next;
	bus_child_done(c);
	if (c->call)
		sd_bus_message_unref(c->call);
	free(c);
}

/* Lines, as they arrive; a line longer than the buffer is delivered in
 * pieces rather than dropped. */
void child_on_readable(int fd)
{
	Child *c = su.children;
	while (c && c->fd != fd)
		c = c->next;
	if (!c)
		return;
	for (;;) {
		ssize_t r = read(fd, c->line + c->len,
				 sizeof(c->line) - 1 - c->len);
		if (r < 0 && errno == EINTR)
			continue;
		if (r < 0 && errno == EAGAIN)
			return;
		if (r <= 0) {
			if (c->len) {
				c->line[c->len] = 0;
				c->len = 0;
				bus_child_line(c, c->line);
			}
			close(c->fd);
			c->fd = -1;
			if (c->exited)
				child_finish(c);
			return;
		}
		c->len += (size_t)r;
		for (;;) {
			char *nl = memchr(c->line, '\n', c->len);
			if (!nl && c->len < sizeof(c->line) - 1)
				break;
			size_t ln = nl ? (size_t)(nl - c->line) : c->len;
			char one[sizeof(c->line)];
			memcpy(one, c->line, ln);
			one[ln] = 0;
			size_t used = nl ? ln + 1 : ln;
			memmove(c->line, c->line + used, c->len - used);
			c->len -= used;
			bus_child_line(c, one);
		}
	}
}

/* Short runs killed at the limit and not reaped yet, by subcommand. */
#define LOST_MAX 8
static struct {
	pid_t pid;
	char what[32];
} lost[LOST_MAX];

static int lost_find(const char *what)
{
	for (int i = 0; i < LOST_MAX; i++)
		if (lost[i].pid > 0 && !strcmp(lost[i].what, what))
			return i;
	return -1;
}

static void lost_add(pid_t pid, const char *what)
{
	for (int i = 0; i < LOST_MAX; i++)
		if (lost[i].pid <= 0) {
			lost[i].pid = pid;
			kb_strlcpy(lost[i].what, what, sizeof(lost[i].what));
			return;
		}
}

static void lost_reaped(pid_t pid)
{
	for (int i = 0; i < LOST_MAX; i++)
		if (lost[i].pid == pid) {
			lost[i].pid = 0;
			su_log("%s, killed at the limit, has ended", lost[i].what);
		}
}

void child_reap(void)
{
	int st;
	pid_t pid;

	while ((pid = waitpid(-1, &st, WNOHANG)) > 0) {
		lost_reaped(pid);
		Child *c = su.children;
		while (c && c->pid != pid)
			c = c->next;
		if (!c)
			continue;
		c->exited = 1;
		c->status = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
		if (c->fd < 0)
			child_finish(c);
	}
}

/* Every child is asked to stop, as the daemon itself stops: `kdos update`
 * finishes the package it is on and installs no other. */
void child_cancel(void)
{
	for (Child *c = su.children; c; c = c->next)
		if (!c->exited)
			kill(c->pid, SIGTERM);
}

/* The killed run's own words, in place of whatever it wrote to stderr. */
static void say_timeout(KbBuf *err, const char *what, int since)
{
	if (!err)
		return;
	err->n = 0;
	kb_buf_printf(err, "%s did not finish within %d seconds%s", what,
		      su.sync_limit, since ? " and has not ended since" : "");
}

/*
 * A short run, waited for at most su.sync_limit seconds: stdout into `out`,
 * stderr into `err` (or this daemon's stderr when `err` is NULL). The exit
 * status, 127 when it could not run, -1 when it could not be started,
 * RUN_TIMEOUT when it was killed at the limit or an earlier run of the same
 * subcommand is still stuck; `err` then says which.
 */
int run_sync(const char *const *argv, KbBuf *out, KbBuf *err)
{
	int po[2], pe[2] = { -1, -1 };
	KbBuf sink = {0};
	int rc;
	char what[32];

	snprintf(what, sizeof(what), "%s%s%s", argv[0], argv[1] ? " " : "",
		 argv[1] ? argv[1] : "");
	if (lost_find(what) >= 0) {
		su_log("%s not run: the one killed at the limit has not ended",
		       what);
		say_timeout(err, what, 1);
		if (out)
			kb_buf_str(out, "");
		return RUN_TIMEOUT;
	}
	if (!out)
		out = &sink;
	if (pipe2(po, O_CLOEXEC) != 0)
		return -1;
	if (err && pipe2(pe, O_CLOEXEC) != 0) {
		close(po[0]);
		close(po[1]);
		return -1;
	}
	pid_t pid = fork();
	if (pid < 0) {
		close(po[0]);
		close(po[1]);
		if (err) {
			close(pe[0]);
			close(pe[1]);
		}
		return -1;
	}
	if (pid == 0) {
		setpgid(0, 0);
		child_setup();
		dup2(po[1], STDOUT_FILENO);
		if (err)
			dup2(pe[1], STDERR_FILENO);
		execvp(argv[0], (char *const *)argv);
		_exit(127);
	}
	setpgid(pid, pid);
	close(po[1]);
	if (err)
		close(pe[1]);
	struct pollfd pfd[2] = {
		{ .fd = po[0], .events = POLLIN },
		{ .fd = err ? pe[0] : -1, .events = POLLIN },
	};
	int open_fds = err ? 2 : 1;
	char buf[8192];
	struct timespec t0, t;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	long long limit_ms = (long long)su.sync_limit * 1000;
	int timed_out = 0;
	while (open_fds > 0) {
		clock_gettime(CLOCK_MONOTONIC, &t);
		long long left = limit_ms - ((t.tv_sec - t0.tv_sec) * 1000LL +
					     (t.tv_nsec - t0.tv_nsec) / 1000000);
		if (left <= 0) {
			timed_out = 1;
			break;
		}
		int pr = poll(pfd, 2, left > 60000 ? 60000 : (int)left);
		if (pr < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (pr == 0)
			continue;
		for (int i = 0; i < 2; i++) {
			if (pfd[i].fd < 0 || !(pfd[i].revents &
					       (POLLIN | POLLHUP | POLLERR)))
				continue;
			ssize_t r = read(pfd[i].fd, buf, sizeof(buf));
			if (r < 0 && errno == EINTR)
				continue;
			if (r <= 0) {
				close(pfd[i].fd);
				pfd[i].fd = -1;
				open_fds--;
				continue;
			}
			kb_buf_add(i ? err : out, buf, (size_t)r);
		}
	}
	for (int i = 0; i < 2; i++)
		if (pfd[i].fd >= 0)
			close(pfd[i].fd);
	int st;
	rc = -1;
	if (timed_out) {
		kill(-pid, SIGKILL);
		kill(pid, SIGKILL);
		/* A child that dies at once is reaped here; one stuck in the
		 * kernel is left to child_reap. */
		for (int i = 0; i < 10; i++) {
			if (waitpid(pid, &st, WNOHANG) == pid) {
				pid = 0;
				break;
			}
			struct timespec ms10 = { 0, 10000000 };
			nanosleep(&ms10, NULL);
		}
		if (pid)
			lost_add(pid, what);
		su_log("%s did not finish within %d seconds: killed%s", what,
		       su.sync_limit, pid ? ", and it has not ended yet" : "");
		say_timeout(err, what, 0);
		rc = RUN_TIMEOUT;
		goto out;
	}
	while (waitpid(pid, &st, 0) < 0)
		if (errno != EINTR)
			goto out;
	rc = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
out:
	kb_buf_str(out, "");
	if (err)
		kb_buf_str(err, "");
	kb_buf_free(&sink);
	return rc;
}
