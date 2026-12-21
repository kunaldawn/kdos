/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkbase — whole files and whole trees
 * ---------------------------------
 */

#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "kbase.h"

char *kb_read_all(const char *path, size_t *len)
{
	/* O_NONBLOCK, or a FIFO at `path` blocks the open itself until a
	 * writer comes, before the regular-file check below can refuse it: a
	 * daemon reading a directory where another program keeps FIFOs (elogind's
	 * <id>.ref beside each session file) hangs there for good. The flag
	 * changes nothing for the regular files this reads. */
	int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return NULL;

	struct stat st;
	if (fstat(fd, &st) < 0 || !S_ISREG(st.st_mode)) {
		close(fd);
		return NULL;
	}

	/* st_size is a HINT, not the length. Every file under /proc reports 0 —
	 * reading to st_size returns an empty string for /proc/mounts and
	 * /proc/self/mountinfo, which reads as "nothing is mounted". So the
	 * size only sizes the first allocation; the loop runs to real EOF.
	 *
	 * One byte OVER st_size, so a file of exactly that length leaves the
	 * buffer short of full and the next read returns 0 without a growth.
	 * Sized to st_size exactly, every regular-file read doubles once and
	 * copies the whole file for nothing — three times the file's size in
	 * anonymous memory on a pack that runs to hundreds of megabytes. */
	size_t cap = st.st_size > 0 ? (size_t)st.st_size + 1 : 4096;
	char *buf = kb_calloc(1, cap + 1);
	size_t got = 0;
	for (;;) {
		if (got == cap) {
			cap *= 2;
			buf = kb_realloc(buf, cap + 1);
		}
		ssize_t r = read(fd, buf + got, cap - got);
		if (r < 0) {
			if (errno == EINTR)
				continue;
			close(fd);
			free(buf);
			return NULL;
		}
		if (r == 0)
			break;
		got += (size_t)r;
	}
	close(fd);
	buf[got] = 0;
	if (len)
		*len = got;
	return buf;
}

int kb_write_all(const char *path, const void *data, size_t len)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (fd < 0)
		return -1;
	const char *p = data;
	size_t off = 0;
	while (off < len) {
		ssize_t w = write(fd, p + off, len - off);
		if (w <= 0) {
			if (w < 0 && errno == EINTR)
				continue;
			close(fd);
			return -1;
		}
		off += (size_t)w;
	}
	return close(fd) < 0 ? -1 : 0;
}

/*
 * The temporary name is `.<name>.XXXXXX` in the same directory: the rename
 * must not cross a filesystem, and a dot-name is skipped by every walk of the
 * package database and by a shell glob over a binhost, so a file a crash
 * leaves behind is never read as a package or listed as a release asset.
 *
 * The file is fsync'ed before the rename: a rename to a name that did not
 * exist can reach the disk before the bytes it names, and after a power cut
 * the name would be an empty file. The directory is not fsync'ed, so the
 * rename itself may still be lost; the caller's settle makes it durable.
 */
int kb_replace_all(const char *path, const void *data, size_t len)
{
	char tmp[4096];
	const char *slash = strrchr(path, '/');
	const char *base = slash ? slash + 1 : path;
	int dlen = slash ? (int)(slash - path + 1) : 0;
	if (!*base || snprintf(tmp, sizeof(tmp), "%.*s.%s.XXXXXX", dlen, path,
			       base) >= (int)sizeof(tmp))
		return -1;
	int fd = mkstemp(tmp);
	if (fd < 0)
		return -1;
	const char *p = data;
	size_t off = 0;
	if (fchmod(fd, 0644) != 0)
		goto fail;
	while (off < len) {
		ssize_t w = write(fd, p + off, len - off);
		if (w <= 0) {
			if (w < 0 && errno == EINTR)
				continue;
			goto fail;
		}
		off += (size_t)w;
	}
	if (fsync(fd) != 0)
		goto fail;
	if (close(fd) != 0) {
		fd = -1;
		goto fail;
	}
	fd = -1;
	if (rename(tmp, path) != 0)
		goto fail;
	return 0;
fail:
	if (fd >= 0)
		close(fd);
	unlink(tmp);
	return -1;
}

int kb_is_dir(const char *p)
{
	struct stat st;
	return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
}

int kb_is_link(const char *p)
{
	struct stat st;
	return lstat(p, &st) == 0 && S_ISLNK(st.st_mode);
}

/*
 * STREAMED, NOT SLURPED, and the size of what this copies is why. The pack
 * lane moves this function's output around: `base.kpack` is 207 MB, an
 * application pack reaches 465 MB and `rt-wine` 713 MB, and kdos-packd —
 * which runs as ROOT — copies one into the store on every install. Reading a
 * file whole to write it whole asks for its size in anonymous memory, so on a
 * 4 GB machine the copy becomes a thrash and on a smaller one an OOM, in a
 * process that had no reason to hold a byte of it.
 *
 * A fixed buffer costs nothing here: the destination is written sequentially
 * and nothing between the two ends needs the middle.
 */
int kb_copy_file(const char *src, const char *dst)
{
	char buf[65536];
	int in = open(src, O_RDONLY | O_CLOEXEC);
	if (in < 0)
		return -1;
	int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (out < 0) {
		close(in);
		return -1;
	}
	for (;;) {
		ssize_t n = read(in, buf, sizeof(buf));
		if (n == 0)
			break;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			close(in);
			close(out);
			return -1;
		}
		ssize_t off = 0;
		while (off < n) {
			ssize_t w = write(out, buf + off, (size_t)(n - off));
			if (w <= 0) {
				if (w < 0 && errno == EINTR)
					continue;
				close(in);
				close(out);
				return -1;
			}
			off += w;
		}
	}
	close(in);
	return close(out) == 0 ? 0 : -1;
}

/* ──────────────────────────────────────────────────────────────────────── */

static int cmp_name(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

char **kb_listdir(const char *path, int *count)
{
	DIR *d = opendir(path);
	if (!d) {
		if (count)
			*count = 0;
		return NULL;
	}

	int cap = 64, n = 0;
	char **v = kb_calloc((size_t)cap, sizeof(*v));
	struct dirent *e;
	while ((e = readdir(d))) {
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		if (n + 1 >= cap) {
			cap *= 2;
			char **nv = kb_calloc((size_t)cap, sizeof(*nv));
			memcpy(nv, v, (size_t)n * sizeof(*v));
			free(v);
			v = nv;
		}
		v[n++] = kb_strdup(e->d_name);
	}
	closedir(d);

	qsort(v, (size_t)n, sizeof(*v), cmp_name);
	v[n] = NULL;
	if (count)
		*count = n;
	return v;
}

void kb_strv_free(char **v)
{
	if (!v)
		return;
	for (char **p = v; *p; p++)
		free(*p);
	free(v);
}

/* Depth-first, and it never follows a symlink out of the tree: unlink()
 * removes the link itself, and only a real directory is recursed into. */
int kb_rmtree(const char *path)
{
	struct stat st;
	if (lstat(path, &st) < 0)
		return errno == ENOENT ? 0 : -1;

	if (!S_ISDIR(st.st_mode))
		return unlink(path);

	char **names = kb_listdir(path, NULL);
	if (names) {
		for (char **p = names; *p; p++) {
			char *child = kb_path_join(path, *p);
			kb_rmtree(child);
			free(child);
		}
		kb_strv_free(names);
	}
	return rmdir(path);
}

/* ──────────────────────────────────────────────────────────────────────── */

void kb_buf_add(KbBuf *b, const void *s, size_t n)
{
	if (b->n + n + 1 > b->cap) {
		size_t cap = b->cap ? b->cap : 4096;
		while (cap < b->n + n + 1)
			cap *= 2;
		/* Extended, not copied: realloc usually grows in place, and
		 * nothing here depends on the tail being zero — the terminator
		 * below is written explicitly on every append. Accumulating a
		 * megabyte through calloc-and-copy zeroes and copies several
		 * megabytes that are then overwritten. */
		b->p = kb_realloc(b->p, cap);
		b->cap = cap;
	}
	memcpy(b->p + b->n, s, n);
	b->n += n;
	b->p[b->n] = 0;
}

void kb_buf_str(KbBuf *b, const char *s)
{
	kb_buf_add(b, s, strlen(s));
}

/* Measure, then format — never truncate. A fixed stack buffer here silently
 * cut a generated btop theme in half at 1024 bytes, and the file it produced
 * was still valid enough to look fine at a glance. */
void kb_buf_printf(KbBuf *b, const char *fmt, ...)
{
	char tmp[1024];
	va_list ap, ap2;

	va_start(ap, fmt);
	va_copy(ap2, ap);
	int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);

	if (n < 0) {
		va_end(ap2);
		return;
	}
	if ((size_t)n < sizeof(tmp)) {
		va_end(ap2);
		kb_buf_add(b, tmp, (size_t)n);
		return;
	}

	char *big = kb_calloc(1, (size_t)n + 1);
	vsnprintf(big, (size_t)n + 1, fmt, ap2);
	va_end(ap2);
	kb_buf_add(b, big, (size_t)n);
	free(big);
}

void kb_buf_free(KbBuf *b)
{
	free(b->p);
	b->p = NULL;
	b->n = b->cap = 0;
}

void kb_json_str(KbBuf *b, const char *s)
{
	kb_buf_add(b, "\"", 1);
	if (!s) {
		kb_buf_add(b, "\"", 1);
		return;
	}
	for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
		switch (*p) {
		case '"':  kb_buf_str(b, "\\\""); break;
		case '\\': kb_buf_str(b, "\\\\"); break;
		case '\b': kb_buf_str(b, "\\b"); break;
		case '\f': kb_buf_str(b, "\\f"); break;
		case '\n': kb_buf_str(b, "\\n"); break;
		case '\r': kb_buf_str(b, "\\r"); break;
		case '\t': kb_buf_str(b, "\\t"); break;
		default:
			if (*p < 0x20)
				kb_buf_printf(b, "\\u%04x", *p);
			else
				kb_buf_add(b, p, 1);
			break;
		}
	}
	kb_buf_add(b, "\"", 1);
}

/*
 * See kbase.h. The path is rebuilt on each call rather than kept: a cached
 * path would be the one place this could still go stale after $HOME changed
 * under a program that re-execs.
 */
int kb_state_path(const char *rel, char *out, size_t n)
{
	const char *state = getenv("XDG_STATE_HOME");
	const char *home = getenv("HOME");

	if (!rel || !*rel || !out || !n)
		return 0;
	if (state && *state)
		return snprintf(out, n, "%s/%s", state, rel) < (int)n;
	if (home && *home)
		return snprintf(out, n, "%s/.local/state/%s", home, rel)
		       < (int)n;
	return 0;
}

/* See kbase.h. The FIRST entry only: the variable is a preference order and
 * the desktop actually running is the one at its head — honouring the rest
 * would let a session inherit choices made for a desktop it merely resembles. */
int kb_desktop_prefix(char *out, size_t n)
{
	const char *d = getenv("XDG_CURRENT_DESKTOP");
	size_t i = 0;

	if (!out || n == 0)
		return 0;
	out[0] = '\0';
	if (!d || !*d)
		return 0;
	for (; d[i] && d[i] != ':' && i + 1 < n; i++)
		out[i] = (char)((d[i] >= 'A' && d[i] <= 'Z') ? d[i] + 32 : d[i]);
	out[i] = '\0';
	return i > 0;
}

/* See kbase.h. */
const char *kb_terminal(void)
{
	const char *wl = getenv("WAYLAND_DISPLAY");

	if (wl && *wl)
		return "konsole";
	/*
	 * NO EMULATOR EXISTS WITHOUT A SESSION TO OPEN IT IN. `konsole` is a
	 * window in the Plasma session, so a bare virtual terminal —
	 * `Ctrl+Alt+F2`, a serial console, an ssh login — has none. NULL is the
	 * honest answer and every caller already has to have one: a name
	 * returned here would resolve the right program and then fail to open a
	 * window for it, which reads as the handler being wrong.
	 */
	return NULL;
}
