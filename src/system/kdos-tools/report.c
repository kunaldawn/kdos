/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos report — one redacted text file to attach to a bug report
 *
 *     kdos report [--out FILE] [--root DIR]
 *
 * WHAT IT HOLDS, each under a `==== <title> ====` line: os-release, `kdos
 * version`, `kdos doctor --json`, `kdos hardware --json`, `kinstall --dump
 * probe`, `kdos-bootctl status --json` and /run/kdos/slot.json, the kernel command line, `lspci
 * -nnk` and `lsusb`, the tails of `dmesg`, /var/log/messages, /var/log/
 * sddm.log and the session's wayland-session.log; then what a failed install,
 * update or app install is diagnosed from: the tail of /var/log/kinstall.log,
 * /var/lib/kdos/update.state, `kdos update check --json`, the tails of /var/
 * log/kdos-update-check.log and of every source build's log in /var/log/
 * kdos-build, the tail of the newest store build log under ~/.cache/
 * kdos-appbox, `podman ps --all` and `podman logs --latest`; then the tails
 * of every /run/kdos-svc.*.log and the user services' logs, and `kdos
 * firmware sync --dry-run`. A part that cannot be read says why in its place
 * instead of vanishing, so a report run without root shows which parts `sudo
 * kdos report` would add.
 *
 * THE FILE STAYS UNDER REPORT_MAX, below the 25 MB an issue's attachment may
 * be. Each part keeps at most its last REPORT_CAP bytes, but the service
 * logs are as many as the machine has, so a part that would take the file
 * past the limit is left out with a line saying so; the failure records come
 * before those logs, so they are the parts that are kept.
 *
 * WHAT IT REDACTS, from every part before a byte is written: the user names,
 * full names and home directories of /etc/passwd's people (uid 1000 to
 * 59999), the caller's and sudo's user, the host name, MAC addresses, IPv4 and IPv6
 * addresses (a run of more than six MAC pairs, and an IPv6 address ending
 * in an IPv4 one, whole), and Wi-Fi network names, both the ones NetworkManager knows
 * (its connection files, readable by root, and `nmcli`'s connection names
 * and each Wi-Fi connection's network, readable by the user) and any value
 * a line labels `ssid`. The shipped user and host name,
 * `kdos`, are left alone: they say nothing about anybody, and redacting the
 * word would garble every line that names the system. A loopback or
 * unspecified address is left alone for the same reason.
 *
 * Nothing here runs a shell: every command is an argument vector, and the
 * file is written 0600, owned by sudo's caller when run under sudo. The
 * name, the default or --out's, is created new (O_EXCL), never opened
 * through what is there.
 *
 * STDOUT CARRIES ONE LINE, the path written, so the Health page can read
 * it back; everything said to a person goes to stderr. 0 written, 1 the file
 * could not be written, 2 usage.
 *
 * --root DIR reads the system's files under DIR instead of / (a fixture);
 * the commands still run from PATH, and the user's own logs are read under
 * $HOME and $XDG_RUNTIME_DIR.
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "kdos-tools.h"

/* A command that has not answered in this long is killed and its part says
 * so: a report that never finishes helps nobody, and the Health page waits
 * on it. */
#define REPORT_CMD_SECS 60
/* The most of one part's output kept, from its end, where the failure is. */
#define REPORT_CAP (256 * 1024)
/* The most of the whole file, its redacted parts' heads and notes aside. */
#define REPORT_MAX (20 * 1024 * 1024)

/* Names smaller than this are redacted only where they are a path
 * (/home/<name>): as a free-standing word, a two-letter name would take
 * every "of" and "in" with it. */
#define WORD_MIN 3

typedef struct {
	char **path;	/* replaced wherever they occur: home directories */
	int np;
	char **word;	/* replaced as whole words: users, host, networks  */
	const char **as;
	int nw;
} Secrets;

static void sec_path(Secrets *s, const char *p)
{
	if (!p || strlen(p) < 2 || !strcmp(p, "/") || !strcmp(p, "/root"))
		return;
	for (int i = 0; i < s->np; i++)
		if (!strcmp(s->path[i], p))
			return;
	s->path = kb_realloc(s->path, (size_t)(s->np + 1) * sizeof(*s->path));
	s->path[s->np++] = kb_strdup(p);
}

static void sec_word(Secrets *s, const char *w, const char *as)
{
	if (!w || strlen(w) < WORD_MIN || !strcmp(w, "kdos") ||
	    !strcmp(w, "root") || !strcmp(w, "localhost"))
		return;
	for (int i = 0; i < s->nw; i++)
		if (!strcmp(s->word[i], w))
			return;
	s->word = kb_realloc(s->word, (size_t)(s->nw + 1) * sizeof(*s->word));
	s->as = kb_realloc(s->as, (size_t)(s->nw + 1) * sizeof(*s->as));
	s->word[s->nw] = kb_strdup(w);
	s->as[s->nw++] = as;
}

static void sec_user(Secrets *s, const char *name, const char *home)
{
	if (!name || !*name || !strcmp(name, "kdos") || !strcmp(name, "root"))
		return;
	sec_word(s, name, "<user>");
	if (home && strcmp(home, "/home/kdos"))
		sec_path(s, home);
	char h[512];
	snprintf(h, sizeof(h), "/home/%s", name);
	sec_path(s, h);
}

/* Longest first, in both lists: the first secret that matches is the one
 * replaced, and a short name matched inside a longer one would leave the
 * rest of it in the file. */
static void sec_sort(Secrets *s)
{
	for (int i = 1; i < s->np; i++)
		for (int j = i; j > 0 && strlen(s->path[j]) >
					  strlen(s->path[j - 1]); j--) {
			char *t = s->path[j];
			s->path[j] = s->path[j - 1];
			s->path[j - 1] = t;
		}
	for (int i = 1; i < s->nw; i++)
		for (int j = i; j > 0 && strlen(s->word[j]) >
					  strlen(s->word[j - 1]); j--) {
			char *t = s->word[j];
			const char *a = s->as[j];
			s->word[j] = s->word[j - 1];
			s->as[j] = s->as[j - 1];
			s->word[j - 1] = t;
			s->as[j - 1] = a;
		}
}

static void sec_free(Secrets *s)
{
	for (int i = 0; i < s->np; i++)
		free(s->path[i]);
	for (int i = 0; i < s->nw; i++)
		free(s->word[i]);
	free(s->path);
	free(s->word);
	free(s->as);
}

static char *under(const char *root, const char *path)
{
	return kb_path_join(root, path);
}

/* /etc/passwd's people: uid 1000 up to the 60000 where system ranges
 * start again (nobody is 65534). */
static void secrets_passwd(Secrets *s, const char *root)
{
	char *p = under(root, "/etc/passwd");
	char *text = kb_read_whole(p, NULL);
	free(p);
	if (!text)
		return;
	for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
		char *f[7] = { 0 };
		int n = 0;
		for (char *c = line; n < 7; n++) {
			f[n] = c;
			c = strchr(c, ':');
			if (!c)
				break;
			*c++ = 0;
		}
		if (n < 5 || !f[2])
			continue;
		long uid = strtol(f[2], NULL, 10);
		if (uid < 1000 || uid >= 60000)
			continue;
		sec_user(s, f[0], f[5]);
		/* The full name, up to GECOS's first comma; the shipped
		 * user's is the product's name, not a person's. */
		char *comma = strchr(f[4], ',');
		if (comma)
			*comma = 0;
		if (strcmp(f[4], "KDOS User"))
			sec_word(s, f[4], "<user>");
	}
	free(text);
}

static void secrets_host(Secrets *s, const char *root)
{
	char line[256];
	char *p = under(root, "/etc/hostname");
	if (kb_read_line_file(p, line, sizeof(line)) > 0)
		sec_word(s, line, "<host>");
	free(p);
	if (!strcmp(root, "/")) {
		struct utsname u;
		if (uname(&u) == 0)
			sec_word(s, u.nodename, "<host>");
	}
}

/* nmcli -t escapes `:` and `\` with a backslash. */
static void nm_unescape(char *s)
{
	char *o = s;
	for (; *s; s++) {
		if (*s == '\\' && s[1])
			s++;
		*o++ = *s;
	}
	*o = 0;
}

static int run_capture(const char *path, char *const *argv, uid_t drop,
		       KbBuf *out, int *timed_out);

/* One name a line from nmcli: the connections' names, or the networks in
 * range from its last scan (no scan is started). */
static void secrets_nmcli(Secrets *s, char *const *argv)
{
	KbBuf b = { 0 };
	int to = 0;
	if (run_capture("nmcli", argv, (uid_t)-1, &b, &to) == 0 && b.p) {
		for (char *l = strtok(b.p, "\n"); l; l = strtok(NULL, "\n")) {
			nm_unescape(l);
			sec_word(s, l, "<ssid>");
		}
	}
	kb_buf_free(&b);
}

/* The network name of every Wi-Fi connection NetworkManager knows, asked of
 * nmcli one connection at a time. A connection's name need not be its
 * network's (a renamed one, or the second of two for one network), the files
 * holding both are root's, and NetworkManager logs the network bare
 * ("Connected to wireless network '<ssid>'"), with no label to find it by:
 * without this, a report made by the user, which is the Health page's,
 * keeps every such name. */
static void secrets_nm_ssids(Secrets *s)
{
	char *list[] = { "nmcli", "-t", "-f", "NAME,TYPE", "connection",
			 "show", NULL };
	KbBuf b = { 0 };
	int to = 0;
	char *save = NULL;

	if (run_capture("nmcli", list, (uid_t)-1, &b, &to) != 0 || !b.p) {
		kb_buf_free(&b);
		return;
	}
	for (char *l = strtok_r(b.p, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		/* A type holds no colon, so the last one ends the name. */
		char *sep = strrchr(l, ':');
		if (!sep || strcmp(sep + 1, "802-11-wireless"))
			continue;
		*sep = 0;
		nm_unescape(l);
		char *one[] = { "nmcli", "-g", "802-11-wireless.ssid",
				"connection", "show", "id", l, NULL };
		KbBuf v = { 0 };
		/* Two connections sharing a name each print a line: every
		 * line is a network to hide, and an nmcli warning taken
		 * for one only hides more. */
		if (run_capture("nmcli", one, (uid_t)-1, &v, &to) == 0 && v.p) {
			char *vs = NULL;
			for (char *w = strtok_r(v.p, "\n", &vs); w;
			     w = strtok_r(NULL, "\n", &vs)) {
				nm_unescape(w);
				sec_word(s, w, "<ssid>");
			}
		}
		kb_buf_free(&v);
	}
	kb_buf_free(&b);
}

/* NetworkManager's own records: the connection's id, its ssid, and the
 * file's name, which is the id when NetworkManager wrote it. Root reads
 * these; a user gets the same names from nmcli, and the networks of its
 * Wi-Fi connections from secrets_nm_ssids(). */
static void secrets_nm(Secrets *s, const char *root)
{
	char *pat = under(root,
		"/etc/NetworkManager/system-connections/*.nmconnection");
	glob_t g;
	if (glob(pat, 0, NULL, &g) == 0) {
		for (size_t i = 0; i < g.gl_pathc; i++) {
			char name[256];
			kb_strlcpy(name, kb_basename(g.gl_pathv[i]),
				   sizeof(name));
			char *dot = strrchr(name, '.');
			if (dot)
				*dot = 0;
			sec_word(s, name, "<ssid>");
			char *text = kb_read_whole(g.gl_pathv[i], NULL);
			if (!text)
				continue;
			for (char *l = strtok(text, "\n"); l;
			     l = strtok(NULL, "\n")) {
				if (!strncmp(l, "ssid=", 5))
					sec_word(s, l + 5, "<ssid>");
				else if (!strncmp(l, "id=", 3))
					sec_word(s, l + 3, "<ssid>");
			}
			free(text);
		}
		globfree(&g);
	}
	free(pat);
	char *names[] = { "nmcli", "-t", "-f", "NAME", "connection", "show",
			  NULL };
	char *ssids[] = { "nmcli", "-t", "-f", "SSID", "device", "wifi",
			  "list", "--rescan", "no", NULL };
	secrets_nmcli(s, names);
	secrets_nmcli(s, ssids);
	secrets_nm_ssids(s);
}

/* ── redaction ─────────────────────────────────────────────────────────── */

static int wordch(int c)
{
	return isalnum(c) || c == '_' || (c & 0x80);
}

static int hexn(const char *p, int n)
{
	for (int i = 0; i < n; i++)
		if (!isxdigit((unsigned char)p[i]))
			return 0;
	return 1;
}

/* aa:bb:cc:dd:ee:ff, or with dashes, and any longer run of such pairs: the
 * firewall's `MAC=` field is both ends' addresses and the frame type in one
 * run of fourteen, which a match of exactly six would pass over whole. The
 * length matched, or 0. */
static size_t is_mac(const char *s, const char *start)
{
	if (s > start && (isxdigit((unsigned char)s[-1]) || s[-1] == ':' ||
			  s[-1] == '-'))
		return 0;
	/* Each test stops at the first byte that fails it, and a NUL fails
	 * every one, so nothing is read past the end of the string. */
	if (!hexn(s, 2))
		return 0;
	char sep = s[2];
	if (sep != ':' && sep != '-')
		return 0;
	int groups = 1;
	const char *p = s + 2;
	while (p[0] == sep && hexn(p + 1, 2) && !isxdigit((unsigned char)p[3])) {
		groups++;
		p += 3;
	}
	if (groups < 6 || isxdigit((unsigned char)*p))
		return 0;
	return (size_t)(p - s);
}

/* A dotted quad, each part 0..255; 127.x and 0.0.0.0 are not anybody's. */
static size_t is_ipv4(const char *s, const char *start, int *keep)
{
	if (s > start && (isdigit((unsigned char)s[-1]) || s[-1] == '.'))
		return 0;
	const char *p = s;
	int part[4];
	for (int i = 0; i < 4; i++) {
		if (!isdigit((unsigned char)*p))
			return 0;
		int v = 0, d = 0;
		while (isdigit((unsigned char)*p) && d < 4) {
			v = v * 10 + (*p++ - '0');
			d++;
		}
		if (d > 3 || v > 255)
			return 0;
		part[i] = v;
		if (i < 3 && *p++ != '.')
			return 0;
	}
	if (isdigit((unsigned char)*p) ||
	    (*p == '.' && isdigit((unsigned char)p[1])))
		return 0;
	*keep = part[0] == 127 ||
		(!part[0] && !part[1] && !part[2] && !part[3]);
	return (size_t)(p - s);
}

/* Hex groups and colons, with a `::` or all eight groups; a time of day
 * (12:34:56) has neither. `::1` and `::` are kept. */
static size_t is_ipv6(const char *s, const char *start, int *keep)
{
	if (s > start && (wordch((unsigned char)s[-1]) || s[-1] == ':'))
		return 0;
	const char *p = s;
	int colons = 0, dbl = 0, run = 0, hex = 0;
	while (isxdigit((unsigned char)*p) || *p == ':') {
		if (*p == ':') {
			colons++;
			if (p[1] == ':') {
				if (dbl)
					return 0;
				dbl = 1;
			}
			run = 0;
		} else {
			if (++run > 4)
				return 0;
			hex++;
		}
		p++;
	}
	/* An IPv4 address as the last 32 bits (::ffff:192.0.2.1): the last
	 * group is the quad's first part, and the quad ends the address. */
	if (*p == '.' && colons >= 2 && run && run <= 3) {
		const char *q = p - run;
		int k = 0;
		size_t ql = q > s && q[-1] == ':' ? is_ipv4(q, s, &k) : 0;
		if (ql > (size_t)run) {
			if (!dbl && colons != 6)
				return 0;
			*keep = 0;
			return (size_t)(q + ql - s);
		}
	}
	if (wordch((unsigned char)*p) || colons < 2 || !hex)
		return 0;
	if (!dbl && colons != 7)
		return 0;
	if (p[-1] == ':' && !(p - s >= 2 && p[-2] == ':'))
		return 0;
	*keep = (p - s == 3 && !strncmp(s, "::1", 3));
	return (size_t)(p - s);
}

/* `ssid`, any case, as a label: the value after it, quoted or up to the
 * next space or punctuation. Sets *vs and *vl to the value. */
static size_t is_ssid(const char *s, const char *start, size_t *vs, size_t *vl)
{
	if (s > start && wordch((unsigned char)s[-1]))
		return 0;
	if (strncasecmp(s, "ssid", 4))
		return 0;
	const char *p = s + 4;
	if (*p != ' ' && *p != '=' && *p != ':' && *p != '"' && *p != '\'')
		return 0;
	while (*p == ' ' || *p == '\t' || *p == '=' || *p == ':')
		p++;
	const char *v = p, *e;
	if (*p == '"' || *p == '\'') {
		e = strchr(p + 1, *p);
		const char *nl = strchr(p + 1, '\n');
		if (!e || (nl && nl < e))
			return 0;
		v = p + 1;
	} else {
		e = p;
		while (*e && !isspace((unsigned char)*e) && *e != ',' &&
		       *e != ';' && *e != ')' && *e != ']')
			e++;
	}
	if (e == v)
		return 0;
	*vs = (size_t)(v - s);
	*vl = (size_t)(e - v);
	return (size_t)(e - s) + (*e == '"' || *e == '\'');
}

static void redact(const Secrets *sec, const char *in, KbBuf *out)
{
	const char *p = in;
	while (*p) {
		size_t n;
		int keep = 0, hit = 0;

		for (int i = 0; i < sec->np && !hit; i++) {
			size_t l = strlen(sec->path[i]);
			if (!strncmp(p, sec->path[i], l) &&
			    !wordch((unsigned char)p[l]) && p[l] != '-' &&
			    p[l] != '.') {
				kb_buf_str(out, "<home>");
				p += l;
				hit = 1;
			}
		}
		if (hit)
			continue;
		if (p == in || !wordch((unsigned char)p[-1])) {
			for (int i = 0; i < sec->nw && !hit; i++) {
				size_t l = strlen(sec->word[i]);
				if (!strncmp(p, sec->word[i], l) &&
				    !wordch((unsigned char)p[l])) {
					kb_buf_str(out, sec->as[i]);
					p += l;
					hit = 1;
				}
			}
		}
		if (hit)
			continue;
		if ((n = is_mac(p, in))) {
			kb_buf_str(out, "<mac>");
			p += n;
			continue;
		}
		if ((n = is_ipv6(p, in, &keep))) {
			if (keep)
				kb_buf_add(out, p, n);
			else
				kb_buf_str(out, "<ip6>");
			p += n;
			continue;
		}
		if ((n = is_ipv4(p, in, &keep))) {
			if (keep)
				kb_buf_add(out, p, n);
			else
				kb_buf_str(out, "<ip>");
			p += n;
			continue;
		}
		size_t vs, vl;
		if ((n = is_ssid(p, in, &vs, &vl))) {
			kb_buf_add(out, p, vs);
			kb_buf_str(out, "<ssid>");
			kb_buf_add(out, p + vs + vl, n - vs - vl);
			p += n;
			continue;
		}
		kb_buf_add(out, p, 1);
		p++;
	}
}

/* ── collecting ────────────────────────────────────────────────────────── */

/*
 * Run `argv` with stdout and stderr into `out`, stdin from /dev/null, for at
 * most REPORT_CMD_SECS. `path` is what is executed, found on PATH unless it
 * holds a slash. `drop` other than -1 runs the child as that user, with the
 * session's environment, which is how a report made under sudo still asks
 * doctor about the person's session rather than root's. The exit status,
 * 127 for a program that is not there, or -1 when it was killed.
 */
static int run_capture(const char *path, char *const *argv, uid_t drop,
		       KbBuf *out, int *timed_out)
{
	int fd[2];
	*timed_out = 0;
	if (pipe(fd) < 0)
		return -1;
	fflush(stdout);
	fflush(stderr);
	pid_t pid = fork();
	if (pid < 0) {
		close(fd[0]);
		close(fd[1]);
		return -1;
	}
	if (pid == 0) {
		int null = open("/dev/null", O_RDONLY);
		if (null >= 0) {
			dup2(null, STDIN_FILENO);
			close(null);
		}
		dup2(fd[1], STDOUT_FILENO);
		dup2(fd[1], STDERR_FILENO);
		close(fd[0]);
		close(fd[1]);
		kb_child_reset_signals();
		if (drop != (uid_t)-1) {
			struct passwd *pw = getpwuid(drop);
			char rt[64];
			/* The person's own groups, as their session has
			 * them: doctor reads devices and files by them. */
			if (!pw || initgroups(pw->pw_name, pw->pw_gid) ||
			    setgid(pw->pw_gid) || setuid(drop))
				_exit(126);
			snprintf(rt, sizeof(rt), "/run/user/%u", (unsigned)drop);
			setenv("HOME", pw->pw_dir, 1);
			setenv("USER", pw->pw_name, 1);
			setenv("LOGNAME", pw->pw_name, 1);
			setenv("XDG_RUNTIME_DIR", rt, 1);
			char bus[96];
			snprintf(bus, sizeof(bus), "unix:path=%s/bus", rt);
			setenv("DBUS_SESSION_BUS_ADDRESS", bus, 1);
		}
		if (strchr(path, '/'))
			execv(path, argv);
		else
			execvp(path, argv);
		_exit(127);
	}
	close(fd[1]);
	time_t end = time(NULL) + REPORT_CMD_SECS;
	char chunk[16384];
	for (;;) {
		struct pollfd pf = { .fd = fd[0], .events = POLLIN };
		long left = (long)(end - time(NULL));
		if (left <= 0) {
			kill(pid, SIGKILL);
			*timed_out = 1;
			break;
		}
		int r = poll(&pf, 1, (int)(left * 1000));
		if (r < 0 && errno == EINTR)
			continue;
		if (r <= 0)
			continue;
		ssize_t got = read(fd[0], chunk, sizeof(chunk));
		if (got < 0 && errno == EINTR)
			continue;
		if (got <= 0)
			break;
		kb_buf_add(out, chunk, (size_t)got);
		/* Keep the end: halve the buffer from the front each time it
		 * passes twice the cap, so a flood costs no more than that. */
		if (out->n > 2 * REPORT_CAP) {
			memmove(out->p, out->p + out->n - REPORT_CAP,
				REPORT_CAP);
			out->n = REPORT_CAP;
		}
	}
	close(fd[0]);
	int st;
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
	if (out->p)
		out->p[out->n] = 0;
	if (*timed_out)
		return -1;
	return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* The last `lines` lines of `text`, and at most REPORT_CAP bytes. */
static const char *tail_of(const char *text, size_t len, int lines)
{
	const char *p = text + len;
	if (len && p[-1] == '\n')
		p--;
	while (p > text && lines > 0) {
		p--;
		if (*p == '\n')
			lines--;
	}
	if (*p == '\n')
		p++;
	if ((size_t)(text + len - p) > REPORT_CAP)
		p = text + len - REPORT_CAP;
	return p;
}

typedef struct {
	const Secrets *sec;
	KbBuf body;
	int missing_root;	/* a part that root could read was refused */
} Report;

/* The title is redacted like the text: a log's path can be under a home. */
static void part_head(Report *r, const char *title)
{
	kb_buf_str(&r->body, "\n==== ");
	redact(r->sec, title, &r->body);
	kb_buf_str(&r->body, " ====\n");
}

/* Redacted first and measured after: redaction can lengthen a text. */
static void part_text(Report *r, const char *text)
{
	KbBuf t = { 0 };
	redact(r->sec, text, &t);
	if (t.n && t.p[t.n - 1] != '\n')
		kb_buf_str(&t, "\n");
	if (r->body.n + t.n > REPORT_MAX)
		kb_buf_printf(&r->body, "(left out: %zu bytes would take the "
			      "report past %d MiB)\n", t.n, REPORT_MAX >> 20);
	else if (t.n)
		kb_buf_add(&r->body, t.p, t.n);
	kb_buf_free(&t);
}

/* `absent`, when not NULL, is said in place of a file that is not there. */
static void part_file(Report *r, const char *title, const char *path,
		      int lines, const char *absent)
{
	size_t len = 0;
	part_head(r, title);
	char *text = kb_read_all(path, &len);
	if (!text) {
		int e = errno;
		if (e == EACCES || e == EPERM) {
			kb_buf_printf(&r->body,
				      "(%s is readable by root only: run "
				      "sudo kdos report)\n", path);
			r->missing_root = 1;
		} else if (e == ENOENT && absent) {
			kb_buf_printf(&r->body, "(%s)\n", absent);
		} else {
			kb_buf_printf(&r->body, "(%s: %s)\n", path,
				      strerror(e));
		}
		return;
	}
	part_text(r, lines > 0 ? tail_of(text, len, lines) : text);
	free(text);
}

static void part_glob(Report *r, const char *pattern, int lines)
{
	glob_t g;
	if (glob(pattern, 0, NULL, &g) != 0) {
		part_head(r, pattern);
		kb_buf_str(&r->body, "(none)\n");
		return;
	}
	for (size_t i = 0; i < g.gl_pathc; i++) {
		char title[600];
		snprintf(title, sizeof(title), "%s (last %d lines)",
			 g.gl_pathv[i], lines);
		part_file(r, title, g.gl_pathv[i], lines, NULL);
	}
	globfree(&g);
}

/* The one file `pattern` matches that was written last: a store build log
 * is rewritten by every build of its app, so the newest is the failure the
 * person has just seen, and the rest are older outcomes. */
static void part_newest(Report *r, const char *pattern, int lines)
{
	glob_t g;
	if (glob(pattern, 0, NULL, &g) != 0) {
		part_head(r, pattern);
		kb_buf_str(&r->body, "(none)\n");
		return;
	}
	size_t best = 0;
	struct timespec bt = { 0 };
	for (size_t i = 0; i < g.gl_pathc; i++) {
		struct stat st;
		if (stat(g.gl_pathv[i], &st) != 0)
			continue;
		if (st.st_mtim.tv_sec > bt.tv_sec ||
		    (st.st_mtim.tv_sec == bt.tv_sec &&
		     st.st_mtim.tv_nsec > bt.tv_nsec)) {
			bt = st.st_mtim;
			best = i;
		}
	}
	char title[700];
	snprintf(title, sizeof(title), "%s (the newest of %zu, last %d lines)",
		 g.gl_pathv[best], g.gl_pathc, lines);
	part_file(r, title, g.gl_pathv[best], lines, NULL);
	globfree(&g);
}

static void part_cmd(Report *r, const char *title, const char *path,
		     char *const *argv, uid_t drop, int lines)
{
	KbBuf b = { 0 };
	int to = 0;
	part_head(r, title);
	int rc = run_capture(path, argv, drop, &b, &to);
	if (b.p && b.n)
		part_text(r, lines > 0 ? tail_of(b.p, b.n, lines) : b.p);
	if (to)
		kb_buf_printf(&r->body, "(killed after %d seconds)\n",
			      REPORT_CMD_SECS);
	else if (rc == 127)
		kb_buf_printf(&r->body, "(%s is not installed)\n", argv[0]);
	else if (rc != 0)
		kb_buf_printf(&r->body, "(exit status %d)\n", rc);
	kb_buf_free(&b);
}

static int usage(FILE *o, int rc)
{
	fputs("usage: kdos report [--out FILE] [--root DIR]\n"
	      "  one redacted text file for a bug report: the release, doctor,\n"
	      "  the boot slots, the hardware, the install, update and app\n"
	      "  records and the logs' tails, with user names, the host name,\n"
	      "  MAC and IP addresses and Wi-Fi names taken out. Under sudo it\n"
	      "  adds the parts only root can read. Prints the path written.\n", o);
	return rc;
}

int report_main(int argc, char **argv)
{
	const char *out = NULL, *root = "/";

	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help"))
			return usage(stdout, 0);
		else if (!strcmp(argv[i], "--out") && i + 1 < argc)
			out = argv[++i];
		else if (!strcmp(argv[i], "--root") && i + 1 < argc)
			root = argv[++i];
		else
			return usage(stderr, 2);
	}

	/* Under sudo the person is SUDO_UID: their home receives the file,
	 * their session answers doctor, and their logs are read. */
	uid_t person = getuid(), drop = (uid_t)-1;
	gid_t pgid = getgid();
	const char *su = getenv("SUDO_UID"), *sg = getenv("SUDO_GID");
	if (geteuid() == 0 && su && *su) {
		person = (uid_t)strtoul(su, NULL, 10);
		pgid = sg && *sg ? (gid_t)strtoul(sg, NULL, 10) : pgid;
		if (person != 0)
			drop = person;
	}
	char home[512], runtime[512];
	struct passwd *pw = getpwuid(person);
	if (drop != (uid_t)-1 && pw) {
		kb_strlcpy(home, pw->pw_dir, sizeof(home));
		snprintf(runtime, sizeof(runtime), "/run/user/%u",
			 (unsigned)person);
	} else {
		kb_strlcpy(home, kb_home_dir(), sizeof(home));
		kb_strlcpy(runtime, kb_runtime_dir(), sizeof(runtime));
	}

	Secrets sec = { 0 };
	secrets_passwd(&sec, root);
	if (pw)
		sec_user(&sec, pw->pw_name, pw->pw_dir);
	sec_user(&sec, getenv("SUDO_USER"), NULL);
	sec_user(&sec, getenv("USER"), NULL);
	sec_path(&sec, strcmp(home, "/home/kdos") ? home : NULL);
	secrets_host(&sec, root);
	secrets_nm(&sec, root);

	sec_sort(&sec);
	Report r = { .sec = &sec };
	char stamp[32];
	time_t now = time(NULL);
	struct tm tm;
	gmtime_r(&now, &tm);
	strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S UTC", &tm);
	kb_buf_printf(&r.body,
		      "KDOS report, %s, run as %s\n"
		      "Redacted: user names and home directories, the host "
		      "name, MAC and IP addresses,\nWi-Fi network names. "
		      "Read it before you attach it.\n",
		      stamp, geteuid() == 0 ? "root" : "the user");

	char *p;
	p = under(root, "/etc/os-release");
	part_file(&r, "os-release", p, 0, NULL);
	free(p);

	char *v_version[] = { "kdos", "version", NULL };
	part_cmd(&r, "kdos version", "/proc/self/exe", v_version, drop, 0);
	char *v_doctor[] = { "kdos", "doctor", "--json", NULL };
	part_cmd(&r, "kdos doctor --json", "/proc/self/exe", v_doctor, drop,
		 0);
	char *v_hw[] = { "kdos", "hardware", "--json", NULL };
	part_cmd(&r, "kdos hardware --json", "/proc/self/exe", v_hw,
		 (uid_t)-1, 0);
	char *v_probe[] = { "kinstall", "--dump", "probe", NULL };
	part_cmd(&r, "kinstall --dump probe", "kinstall", v_probe,
		 (uid_t)-1, 0);
	char *v_boot[] = { "kdos-bootctl", "status", "--json", NULL };
	part_cmd(&r, "kdos-bootctl status --json", "/proc/self/exe", v_boot,
		 (uid_t)-1, 0);
	p = under(root, "/run/kdos/slot.json");
	part_file(&r, "/run/kdos/slot.json", p, 0, NULL);
	free(p);
	p = under(root, "/proc/cmdline");
	part_file(&r, "kernel command line", p, 0, NULL);
	free(p);
	char *v_lspci[] = { "lspci", "-nnk", NULL };
	part_cmd(&r, "lspci -nnk", "lspci", v_lspci, (uid_t)-1, 0);
	char *v_lsusb[] = { "lsusb", NULL };
	part_cmd(&r, "lsusb", "lsusb", v_lsusb, (uid_t)-1, 0);
	char *v_dmesg[] = { "dmesg", NULL };
	part_cmd(&r, "dmesg (last 400 lines)", "dmesg", v_dmesg, (uid_t)-1,
		 400);
	p = under(root, "/var/log/messages");
	part_file(&r, "/var/log/messages (last 400 lines)", p, 400, NULL);
	free(p);
	p = under(root, "/var/log/sddm.log");
	part_file(&r, "/var/log/sddm.log (last 200 lines)", p, 200, NULL);
	free(p);
	p = kb_path_join(home, ".local/share/sddm/wayland-session.log");
	part_file(&r, "wayland-session.log (last 300 lines)", p, 300, NULL);
	free(p);

	/* A failed install: kinstall's log, which only the live session the
	 * install ran from has (the copy leaves /var/log behind). */
	p = under(root, "/var/log/kinstall.log");
	part_file(&r, "/var/log/kinstall.log (last 400 lines)", p, 400,
		  "none here: an install's log is kept only in the live session "
		  "it ran from");
	free(p);
	/* A failed update: each step's last outcome, what an update would do
	 * now, the slot check's lines and the source builds that failed. */
	p = under(root, "/var/lib/kdos/update.state");
	part_file(&r, "/var/lib/kdos/update.state", p, 0,
		  "none: no kdos update fetch or apply has run here");
	free(p);
	char *v_check[] = { "kdos", "update", "check", "--json", NULL };
	part_cmd(&r, "kdos update check --json", "/proc/self/exe", v_check,
		 (uid_t)-1, 0);
	p = under(root, "/var/log/kdos-update-check.log");
	part_file(&r, "/var/log/kdos-update-check.log (last 200 lines)", p,
		  200, "none: no kdos update apply has checked a slot here");
	free(p);
	p = under(root, "/var/log/kdos-build/*.log");
	part_glob(&r, p, 200);
	free(p);
	/* A failed app install or launch: the newest store build log, under
	 * the person's cache, and the person's boxes as podman knows them. */
	const char *xc = getenv("XDG_CACHE_HOME");
	if (drop == (uid_t)-1 && xc && *xc)
		p = kb_path_join(xc, "kdos-appbox/build-*.log");
	else
		p = kb_path_join(home, ".cache/kdos-appbox/build-*.log");
	part_newest(&r, p, 200);
	free(p);
	char *v_ps[] = { "podman", "ps", "--all", "--format",
			 "{{.Names}}\t{{.Status}}", NULL };
	part_cmd(&r, "podman ps --all", "podman", v_ps, drop, 0);
	char *v_logs[] = { "podman", "logs", "--latest", "--tail", "200",
			   NULL };
	part_cmd(&r, "podman logs --latest --tail 200", "podman", v_logs,
		 drop, 0);

	p = under(root, "/run/kdos-svc.*.log");
	part_glob(&r, p, 50);
	free(p);
	p = kb_path_join(runtime, "ksvc/*.log");
	part_glob(&r, p, 50);
	free(p);
	char *v_fw[] = { "kdos", "firmware", "sync", "--dry-run", NULL };
	part_cmd(&r, "kdos firmware sync --dry-run", "/proc/self/exe", v_fw,
		 (uid_t)-1, 0);

	char path[1024];
	if (out) {
		kb_strlcpy(path, out, sizeof(path));
	} else {
		char name[64];
		strftime(name, sizeof(name), "kdos-report-%Y%m%d-%H%M%S.txt",
			 &tm);
		snprintf(path, sizeof(path), "%s/%s", home, name);
	}
	/* Either name is made new: under sudo the home is the person's, and a
	 * name they made beforehand (a link to a file of root's) must not be
	 * the one written and then handed to them; and `sudo kdos report
	 * --out` naming a file that exists would truncate it as root. */
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW |
			    O_CLOEXEC, 0600);
	int rc = 0;
	if (fd < 0 || fchmod(fd, 0600) != 0 ||
	    write(fd, r.body.p, r.body.n) != (ssize_t)r.body.n) {
		fprintf(stderr, "kdos report: cannot write %s: %s\n", path,
			strerror(errno));
		rc = 1;
	} else if (drop != (uid_t)-1 && fchown(fd, person, pgid) != 0) {
		fprintf(stderr, "kdos report: %s stays root's: %s\n", path,
			strerror(errno));
	}
	if (fd >= 0 && close(fd) != 0 && !rc) {
		fprintf(stderr, "kdos report: cannot write %s: %s\n", path,
			strerror(errno));
		rc = 1;
	}
	if (!rc) {
		printf("%s\n", path);
		if (r.missing_root)
			fprintf(stderr, "kdos report: some logs are root's; "
					"sudo kdos report adds them\n");
		fprintf(stderr, "kdos report: read it before you attach it "
				"to an issue\n");
	}
	kb_buf_free(&r.body);
	sec_free(&sec);
	return rc;
}
