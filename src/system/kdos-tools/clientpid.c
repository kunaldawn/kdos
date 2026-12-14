/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdt_client_pid — the host pid of a PipeWire client
 *
 * A PipeWire client is named by two pids, and in a box with a PID namespace
 * of its own only one of them is a host pid:
 *
 *   pipewire.sec.pid        the server's, from the socket's peer credentials,
 *                           which the kernel gives in the server's (the
 *                           host's) PID namespace. For a client that came
 *                           through pipewire-pulse it is pipewire-pulse's
 *                           own pid, for every PulseAudio client alike.
 *   application.process.id  the client's own getpid(), in the innermost
 *                           namespace it runs in. In a box that is the
 *                           in-box pid, and the host process of that number
 *                           is some other program.
 *
 * xdg-desktop-portal opens the connection for a screen cast or the camera
 * and hands the fd to the application, so a client the portal opened
 * (pipewire.access "portal") has the portal's sec.pid, and its caller passes
 * no sec at all.
 *
 * So sec counts unless it is absent, is the PipeWire server itself (the same
 * file as /usr/bin/pipewire, which pipewire-pulse is a link to) or cannot be
 * inspected. Otherwise the claimed pid is translated: every process whose
 * NSpid line ends in it is a candidate, the host process of that number
 * among them, and the one running the binary the client names
 * (application.process.binary, against its executable's basename or its
 * comm) is the answer. Two that run it, or none, give -1: a capture named
 * with no box is still listed, and one named with another box's name tells
 * a person the wrong program is listening.
 *
 * Every path is under kpr_proc(), so a fake /proc tests the whole rule.
 * ---------------------------------
 */

#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "kdos-tools.h"
#include "kproc.h"

/* The last field of the NSpid line in one status file: the pid the process
 * has in its innermost namespace. -1 when the line is missing or is not a
 * run of decimal pids. */
static long nspid_last(const char *status)
{
	const char *l = status;
	long last = -1;

	while (l && strncmp(l, "NSpid:", 6)) {
		l = strchr(l, '\n');
		if (l)
			l++;
	}
	if (!l)
		return -1;
	for (l += 6; *l && *l != '\n';) {
		long v = 0;
		int digits = 0;

		while (*l == ' ' || *l == '\t')
			l++;
		if (!*l || *l == '\n')
			break;
		while (isdigit((unsigned char)*l)) {
			if (v > (LONG_MAX - 9) / 10)
				return -1;
			v = v * 10 + (*l++ - '0');
			digits++;
		}
		if (!digits || (*l && *l != ' ' && *l != '\t' && *l != '\n'))
			return -1;
		last = v;
	}
	return last > 0 ? last : -1;
}

static long inner_pid(const char *pid)
{
	char buf[8192], *all;
	int got = kpr_read_into_proc(buf, sizeof(buf), "%s/status", pid);
	long v;

	if (got < 0)
		return -1;
	if ((size_t)got < sizeof(buf) - 1)
		return nspid_last(buf);
	/* A status file past the buffer (a long Groups line): read it whole
	 * rather than parse a cut one. */
	all = kpr_slurp_proc("%s/status", pid);
	v = all ? nspid_last(all) : -1;
	free(all);
	return v;
}

/* Whether a process runs `binary`: its executable's basename, which in a
 * box is the path in the box's own filesystem, or else its comm, which the
 * kernel cuts at 15 bytes. */
static int runs(const char *pid, const char *binary)
{
	char path[PATH_MAX], link[PATH_MAX], comm[32];
	const char *base;
	ssize_t n;
	size_t bl = strlen(binary);

	snprintf(path, sizeof(path), "%s/%s/exe", kpr_proc(), pid);
	n = readlink(path, link, sizeof(link) - 1);
	if (n > 0) {
		static const char gone[] = " (deleted)";
		size_t gl = sizeof(gone) - 1;

		link[n] = '\0';
		if ((size_t)n > gl && !strcmp(link + n - gl, gone))
			link[n - gl] = '\0';
		base = strrchr(link, '/');
		base = base ? base + 1 : link;
		if (!strcmp(base, binary))
			return 1;
	}
	if (kpr_read_into_proc(comm, sizeof(comm), "%s/comm", pid) <= 0)
		return 0;
	comm[strcspn(comm, "\n")] = '\0';
	return bl && !strncmp(comm, binary, 15) &&
	       strlen(comm) == (bl < 15 ? bl : 15);
}

/* Whether pid runs the PipeWire server's executable, by device and inode. */
static int is_server(long pid, const char *server, int *inspected)
{
	char path[PATH_MAX];
	struct stat a, b;

	snprintf(path, sizeof(path), "%s/%ld/exe", kpr_proc(), pid);
	*inspected = stat(path, &a) == 0;
	if (!*inspected || stat(server, &b) != 0)
		return 0;
	return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

long kdt_client_pid(long sec, long claimed, const char *binary,
		    const char *server)
{
	DIR *d;
	struct dirent *e;
	long only = -1, hit = -1;
	int n = 0, hits = 0, inspected = 0;
	int named = binary && *binary;

	if (!server || !*server)
		server = "/usr/bin/pipewire";
	if (sec > 0 && !is_server(sec, server, &inspected) && inspected)
		return sec;
	if (claimed <= 0 || !(d = opendir(kpr_proc())))
		return -1;
	while ((e = readdir(d))) {
		long pid;

		if (!isdigit((unsigned char)e->d_name[0]) ||
		    inner_pid(e->d_name) != claimed)
			continue;
		pid = atol(e->d_name);
		n++;
		only = pid;
		if (named && runs(e->d_name, binary)) {
			hits++;
			hit = pid;
		}
	}
	closedir(d);
	if (named)
		return hits == 1 ? hit : -1;
	return n == 1 ? only : -1;
}
