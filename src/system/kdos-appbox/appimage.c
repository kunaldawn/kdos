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
 * AppImages: what a file is, and the image its box is made from.
 *
 * NOTHING IN THE FILE IS TRUSTED AND NOTHING FROM IT RUNS ON THE HOST. An
 * AppImage is a program somebody downloaded: a small ELF runtime with a
 * filesystem appended. This program reads the ELF header itself, every field
 * checked against the file's size (appimage_head). What it needs from inside
 * the filesystem — the application's name, version and icon — it takes from
 * an unsquashfs that runs in a bubblewrap sandbox with no network, no home
 * and nothing writable, with its time, memory and output bounded
 * (sandbox_read). The whole file is unpacked only in an image build, by an
 * ordinary user of that container, in a step that has no network.
 *
 * THE BOX IS NAMED AFTER THE APPLICATION, `appimage.<id>`, not after the
 * file: a newer file of the same application finds the box of the older one,
 * replaces its image and keeps its home. The id is the payload's desktop
 * entry's name, or the file's own name less its version where the entry
 * cannot be read here.
 */
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "kdos-appbox.h"

/* ── the file's header ─────────────────────────────────────────────────── */

static unsigned long long le(const unsigned char *p, int n)
{
	unsigned long long v = 0;

	while (n--)
		v = v << 8 | p[n];
	return v;
}

/*
 * THE PAYLOAD STARTS WHERE THE ELF FILE ENDS, which for an AppImage is the
 * end of its section header table: e_shoff + e_shnum * e_shentsize. All three
 * come from the file, so the table has to lie inside it before the sum means
 * anything: an e_shoff past the end, or one whose sum wraps, is a damaged
 * file and is refused. `head` holds the first `n` bytes and `size` is the
 * file's.
 */
int appimage_head(const unsigned char *head, size_t n, unsigned long long size,
		  unsigned long long *offset, char *why, size_t wn)
{
	unsigned long long off, table;

	*offset = 0;
	if (n < 16 || memcmp(head, "\177ELF", 4)) {
		snprintf(why, wn, "it is not an AppImage: it does not start "
			 "with a program");
		return -1;
	}
	if (head[8] == 'A' && head[9] == 'I' && head[10] == 1) {
		snprintf(why, wn, "it is a type 1 AppImage, a format given up "
			 "in 2017 that KDOS does not run; Ark opens it as a "
			 "disk image");
		return -1;
	}
	if (head[8] != 'A' || head[9] != 'I' || head[10] != 2) {
		snprintf(why, wn, "it is an ordinary program and not an "
			 "AppImage");
		return -1;
	}
	if (n < 64 || size < 64) {
		snprintf(why, wn, "the file is cut short");
		return -1;
	}
	/* 64-bit, little-endian, for x86-64: what this computer and the boxes
	 * run. */
	if (head[4] != 2 || head[5] != 1 || le(head + 18, 2) != 62) {
		snprintf(why, wn, "it is made for another kind of processor");
		return -1;
	}
	off = le(head + 40, 8);
	table = le(head + 58, 2) * le(head + 60, 2);
	if (off < 64 || !table || off > size || table > size - off ||
	    off + table == size) {
		snprintf(why, wn, "the file is damaged or was not downloaded "
			 "whole: what it holds starts past its end");
		return -1;
	}
	*offset = off + table;
	return 0;
}

/*
 * WHAT THE PAYLOAD IS, from its first bytes. A SquashFS superblock is checked
 * here as far as it can be refused early: version 4, a block size the format
 * allows and a length that fits in the file. unsquashfs checks the rest, in
 * its sandbox. DwarFS has no reader here or in the runtime's image, so such
 * a file unpacks itself inside the build.
 */
int appimage_payload(const unsigned char *sb, size_t n,
		     unsigned long long room, char *why, size_t wn)
{
	if (n >= 6 && !memcmp(sb, "DWARFS", 6))
		return APPIMAGE_DWARFS;
	if (n >= 4 && !memcmp(sb, "hsqs", 4)) {
		unsigned long long block = n >= 96 ? le(sb + 12, 4) : 0;
		unsigned long long used = n >= 96 ? le(sb + 40, 8) : 0;

		if (block < 4096 || block > 1048576 || (block & (block - 1)) ||
		    le(sb + 28, 2) != 4 || used < 96 || used > room) {
			snprintf(why, wn, "the file is damaged or was not "
				 "downloaded whole: its contents do not fit in "
				 "it");
			return -1;
		}
		return APPIMAGE_SQUASHFS;
	}
	snprintf(why, wn, "its contents are in a format KDOS does not know");
	return -1;
}

/* ── names ─────────────────────────────────────────────────────────────── */

/*
 * AN ID IS a-z, 0-9, `.`, `_` and `-`, starts with a letter or a digit and is
 * at most APPIMAGE_ID_MAX - 1 bytes: it names a box, an image, a directory
 * and a command, and it is written into a Containerfile. Anything else a
 * name holds becomes `-`. TWO SEPARATORS NEVER STAND TOGETHER: podman refuses
 * most such pairs (`_-`, `..`, `.-`) in an image's name. A longer one is cut and given six digits of its
 * own hash, so that two long names do not become one box. An id ending in
 * `.tw<digits>` would be a throwaway box's name, so its last dot goes.
 */
static void make_id(const char *from, size_t len, char *id)
{
	char full[256];
	size_t k = 0;

	for (size_t i = 0; i < len && k + 1 < sizeof(full); i++) {
		unsigned char c = (unsigned char)from[i];
		int ok = (c < 0x80 && isalnum(c)) || c == '.' || c == '_';

		if (!(ok && isalnum(c)) &&
		    (!k || !isalnum((unsigned char)full[k - 1])))
			continue;
		full[k++] = ok ? (char)tolower(c) : '-';
	}
	while (k && !isalnum((unsigned char)full[k - 1]))
		k--;
	full[k] = 0;
	if (k >= APPIMAGE_ID_MAX) {
		KbSha256 s;
		char hex[65];

		kb_sha256_init(&s);
		kb_sha256_update(&s, full, k);
		kb_sha256_final(&s, hex);
		k = APPIMAGE_ID_MAX - 1 - 7;
		while (!isalnum((unsigned char)full[k - 1]))
			k--;
		full[k++] = '-';
		memcpy(full + k, hex, 6);
		full[k + 6] = 0;
	}
	if (store_try_box(full))
		*strrchr(full, '.') = '-';
	kb_strlcpy(id, full, APPIMAGE_ID_MAX);
}

int appimage_id_ok(const char *id)
{
	size_t l = strlen(id);

	for (size_t i = 1; i < l; i++)
		if (!isalnum((unsigned char)id[i]) &&
		    !isalnum((unsigned char)id[i - 1]))
			return 0;
	return l && l < APPIMAGE_ID_MAX &&
	       strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789._-") == l &&
	       isalnum((unsigned char)id[0]) && !store_try_box(id);
}

static int version_word(const char *w, size_t n)
{
	size_t i = n && (*w == 'v' || *w == 'V') ? 1 : 0;

	return i < n && isdigit((unsigned char)w[i]);
}

/* A word worth showing as a version: `64` of x86_64 and the `2` a browser
 * gives a second download are not. */
static int version_shown(const char *w, size_t n)
{
	return version_word(w, n) &&
	       (!isdigit((unsigned char)*w) || n >= 6 || memchr(w, '.', n));
}

/*
 * THE NAME AND VERSION IN A FILE'S NAME: the words up to the first that is a
 * version, a processor or a system, and the version when there is one.
 * `FreeCAD_26.3-Linux-x86_64.AppImage` is FreeCAD 26.3.
 */
void appimage_from_filename(const char *path, AppImage *ai)
{
	static const char *const stop[] = {
		"x86", "x64", "amd64", "i386", "i686", "arm64", "aarch64",
		"linux", "linux64", "appimage", "portable", NULL
	};
	const char *b = kb_basename(path);
	size_t len = strlen(b), at = 0, cut = 0;
	char name[sizeof(ai->name)];

	if (len > 9 && !strcasecmp(b + len - 9, ".appimage"))
		len -= 9;
	ai->version[0] = 0;
	for (at = 0; at < len; ) {
		size_t w = at;
		int ends = 0;

		while (w < len && !strchr("-_ ()", b[w]))
			w++;
		if (w > at && at) {
			ends = version_word(b + at, w - at);
			for (int i = 0; stop[i] && !ends; i++)
				ends = strlen(stop[i]) == w - at &&
				       !strncasecmp(stop[i], b + at, w - at);
		}
		if (ends) {
			for (; at < len && !ai->version[0]; at = w + 1) {
				w = at;
				while (w < len && !strchr("-_ ()", b[w]))
					w++;
				if (version_shown(b + at, w - at))
					snprintf(ai->version,
						 sizeof(ai->version), "%.*s",
						 (int)(w - at), b + at);
			}
			break;
		}
		if (w > at)
			cut = w;
		at = w + 1;
	}
	if (!cut)
		cut = len;
	make_id(b, cut, ai->id);
	if (!ai->id[0])
		kb_strlcpy(ai->id, "application", sizeof(ai->id));
	snprintf(name, sizeof(name), "%.*s", (int)cut, b);
	appimage_text(name, ai->name, sizeof(ai->name));
	if (!ai->name[0])
		kb_strlcpy(ai->name, ai->id, sizeof(ai->name));
	if (strspn(ai->version, APPIMAGE_VERSION_CHARS) != strlen(ai->version))
		ai->version[0] = 0;
}

/*
 * TEXT FROM THE FILE, FIT TO SHOW: whole UTF-8 characters, no control
 * character, none of the direction and zero-width marks that let a name read
 * as another, and no `<`: a notice that guesses its format takes a name with
 * a tag in it for HTML and fetches the picture it names. It is cut at a
 * character.
 */
void appimage_text(const char *in, char *out, size_t n)
{
	const unsigned char *s = (const unsigned char *)in;
	size_t o = 0;

	while (*s) {
		unsigned cp = *s;
		int l = 1;

		if (cp >= 0x80) {
			l = cp >= 0xf0 && cp < 0xf5 ? 4 : cp >= 0xe0 && cp < 0xf0
				? 3 : cp >= 0xc2 && cp < 0xe0 ? 2 : 0;
			if (!l) {
				s++;
				continue;
			}
			cp &= 0x7fu >> l;
			for (int i = 1; i < l; i++) {
				if ((s[i] & 0xc0) != 0x80) {
					l = -i;
					break;
				}
				cp = cp << 6 | (s[i] & 0x3f);
			}
			if (l < 0) {
				s += -l;
				continue;
			}
			if ((l == 3 && cp < 0x800) || (l == 4 && cp < 0x10000) ||
			    cp > 0x10ffff || (cp >= 0xd800 && cp < 0xe000)) {
				s += l;
				continue;
			}
		}
		if (cp < 0x20 || cp == '<' || (cp >= 0x7f && cp < 0xa0) ||
		    (cp >= 0x200b && cp <= 0x200f) ||
		    (cp >= 0x2028 && cp <= 0x202e) ||
		    (cp >= 0x2060 && cp <= 0x206f) || cp == 0xfeff ||
		    cp == 0x061c) {
			s += l;
			continue;
		}
		if (o + (size_t)l >= n)
			break;
		memmove(out + o, s, (size_t)l);
		o += (size_t)l;
		s += l;
	}
	while (o && out[o - 1] == ' ')
		o--;
	out[o] = 0;
}

/*
 * WHETHER AN APPIMAGE MAY OWN ITS DESKTOP ID ON THE SESSION BUS. A
 * single-instance program registers that name and exits when it cannot, so
 * most ids are granted; but the id is whatever the file's author wrote, and
 * the proxy grants `<id>` and everything under `<id>.`. A name of the desktop
 * itself, of a service or an application this system has, or one too short to
 * be an application's (`org.kde`, whose grant would be all of KDE) would let
 * the box answer for it.
 */
int appimage_bus_ok(const char *id, const char *share)
{
	static const char *const never[] = {
		"org.freedesktop.", "org.a11y.", "io.kdos.", "org.gtk.vfs",
		"org.kde.plasma", "org.kde.kwin", "org.kde.ksm",
		"org.kde.klipper", "org.kde.krunner", "org.kde.runners",
		"org.kde.kded", "org.kde.kiod", "org.kde.kglobalaccel",
		"org.kde.kwallet", "org.kde.ksecret", "org.kde.secret",
		"org.kde.statusnotifier", "org.kde.polkit", "org.kde.kscreen",
		"org.kde.solid", "org.kde.powerdevil", "org.kde.osd",
		"org.kde.shutdown", "org.kde.logoutprompt",
		"org.kde.activitymanager", "org.kde.kappmenu", NULL
	};
	char path[512], **names;
	size_t l = strlen(id);
	int dots = 0, ok = 1;

	for (const char *c = id; *c; c++)
		dots += *c == '.';
	if (dots < 2)
		return 0;
	for (int i = 0; never[i]; i++)
		if (!strncasecmp(id, never[i], strlen(never[i])))
			return 0;
	snprintf(path, sizeof(path), "%s/applications/%s.desktop", share, id);
	if (kb_path_exists(path))
		return 0;
	snprintf(path, sizeof(path), "%s/dbus-1/services", share);
	names = kb_listdir(path, NULL);
	for (char **f = names; ok && f && *f; f++)
		ok = strncmp(*f, id, l) || (*f)[l] != '.';
	kb_strv_free(names);
	return ok;
}

/*
 * A LABEL'S VALUE, FIT FOR `podman build --label`, which expands `$NAME` and
 * `${…}` in it as a Containerfile does, fails the build over a `${` it cannot
 * read, and has no way to quote either. So `$`, the characters it may rewrite
 * and `%` itself are written `%XX`, and appimage_label_decode() is the way
 * back. The encoded form is at most three times as long.
 */
void appimage_label_encode(const char *in, char *out, size_t n)
{
	size_t o = 0;

	for (; *in; in++) {
		unsigned char c = (unsigned char)*in;
		int enc = c < 0x20 || c == 0x7f || strchr("$%\\\"", c);

		if (o + (enc ? 3 : 1) >= n)
			break;
		if (enc)
			o += (size_t)snprintf(out + o, n - o, "%%%02X", c);
		else
			out[o++] = (char)c;
	}
	out[o] = 0;
}

void appimage_label_decode(char *s)
{
	static const char hex[] = "0123456789ABCDEF";
	char *o = s;

	for (; *s; s++) {
		const char *a = *s == '%' && s[1] ? strchr(hex, s[1]) : NULL;
		const char *b = a && s[2] ? strchr(hex, s[2]) : NULL;

		if (b && (a != hex || b != hex)) {
			*o++ = (char)((a - hex) << 4 | (b - hex));
			s += 2;
		} else {
			*o++ = *s;
		}
	}
	*o = 0;
}

/* ── inside the payload ────────────────────────────────────────────────── */

/*
 * UNSQUASHFS, OVER A FILE SOMEBODY DOWNLOADED. It runs in namespaces of its
 * own with no network, no capability, the system's libraries and the one file
 * read-only and nowhere to write; its address space and processor time are
 * limited, and it is killed when it has printed more than `cap` bytes or has
 * taken longer than APPIMAGE_READ_MS. What it prints is what is read.
 * Returns malloc'd bytes with a NUL after them, or NULL: a reader that could
 * not be confined is never run another way.
 */
#define APPIMAGE_READ_MS 8000

static void sandbox_base(KbArgv *a, const char *file)
{
	static const char *const dirs[] = { "/usr", "/lib", "/lib64", NULL };

	kb_argv_add(a, "bwrap");
	kb_argv_add(a, "--unshare-all");
	kb_argv_add(a, "--die-with-parent");
	kb_argv_add(a, "--new-session");
	kb_argv_add(a, "--cap-drop");
	kb_argv_add(a, "ALL");
	kb_argv_add(a, "--clearenv");
	for (int i = 0; dirs[i]; i++) {
		kb_argv_add(a, "--ro-bind-try");
		kb_argv_add(a, dirs[i]);
		kb_argv_add(a, dirs[i]);
	}
	kb_argv_add(a, "--dev");
	kb_argv_add(a, "/dev");
	kb_argv_add(a, "--ro-bind");
	kb_argv_add(a, file);
	kb_argv_add(a, "/appimage");
	kb_argv_add(a, "--remount-ro");
	kb_argv_add(a, "/");
	kb_argv_add(a, "--chdir");
	kb_argv_add(a, "/");
	kb_argv_add(a, "/usr/bin/unsquashfs");
	kb_argv_add(a, "-processors");
	kb_argv_add(a, "1");
	kb_argv_add(a, "-mem");
	kb_argv_add(a, "64M");
}

static long now_ms(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000L + t.tv_nsec / 1000000L;
}

static char *sandbox_read(const KbArgv *a, size_t cap, size_t *len)
{
	int fd[2], st = 0, bad = 0;
	long end = now_ms() + APPIMAGE_READ_MS;
	char *buf = NULL;
	size_t n = 0, have = 0;
	pid_t pid;

	*len = 0;
	if (pipe2(fd, O_CLOEXEC) != 0)
		return NULL;
	pid = fork();
	if (pid < 0) {
		close(fd[0]);
		close(fd[1]);
		return NULL;
	}
	if (pid == 0) {
		struct rlimit as = { 2UL << 30, 2UL << 30 };
		struct rlimit cpu = { 10, 10 }, core = { 0, 0 };
		int null = open("/dev/null", O_RDWR);

		kb_child_reset_signals();
		dup2(null, 0);
		dup2(fd[1], 1);
		if (!kb_proc_verbose)
			dup2(null, 2);
		setrlimit(RLIMIT_AS, &as);
		setrlimit(RLIMIT_CPU, &cpu);
		setrlimit(RLIMIT_CORE, &core);
		execvp(a->v[0], (char *const *)a->v);
		_exit(127);
	}
	close(fd[1]);
	for (;;) {
		struct pollfd p = { .fd = fd[0], .events = POLLIN };
		long left = end - now_ms();
		ssize_t r;

		if (left <= 0) {
			bad = 1;
			break;
		}
		if (poll(&p, 1, (int)left) < 0) {
			if (errno == EINTR)
				continue;
			bad = 1;
			break;
		}
		if (!p.revents)
			continue;
		if (have - n < 65536) {
			have += 1 << 18;
			buf = kb_realloc(buf, have + 1);
		}
		r = read(fd[0], buf + n, have - n);
		if (r < 0) {
			if (errno == EINTR)
				continue;
			bad = 1;
			break;
		}
		if (!r)
			break;
		n += (size_t)r;
		if (n > cap) {
			bad = 1;
			break;
		}
	}
	close(fd[0]);
	if (bad)
		kill(pid, SIGKILL);
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
	if (bad || !buf || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
		free(buf);
		return NULL;
	}
	buf[n] = 0;
	*len = n;
	return buf;
}

/* One file of the payload, its links followed inside the payload. */
static char *payload_cat(const AppImage *ai, const char *member, size_t cap,
			 size_t *len)
{
	KbArgv a = {0};

	sandbox_base(&a, ai->path);
	kb_argv_add(&a, "-offset");
	kb_argv_addf(&a, "%llu", ai->offset);
	kb_argv_add(&a, "-no-wildcards");
	kb_argv_add(&a, "-follow-symlinks");
	kb_argv_add(&a, "-cat");
	kb_argv_add(&a, "/appimage");
	kb_argv_add(&a, member);
	kb_argv_end(&a);
	return sandbox_read(&a, cap, len);
}

/* The top directory's first desktop entry by name, "" for none. A name is
 * one line of a listing the file's author wrote, so only one made of a
 * desktop id's characters is taken. */
static void payload_entry(const AppImage *ai, char *out, size_t n)
{
	KbArgv a = {0};
	size_t len;
	char *text, *save, *l;

	out[0] = 0;
	sandbox_base(&a, ai->path);
	kb_argv_add(&a, "-offset");
	kb_argv_addf(&a, "%llu", ai->offset);
	kb_argv_add(&a, "-d");
	kb_argv_add(&a, "");
	kb_argv_add(&a, "-max-depth");
	kb_argv_add(&a, "1");
	kb_argv_add(&a, "-ls");
	kb_argv_add(&a, "/appimage");
	kb_argv_end(&a);
	text = sandbox_read(&a, 1 << 20, &len);
	for (l = text ? strtok_r(text, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save)) {
		size_t ll;

		if (*l++ != '/')
			continue;
		ll = strlen(l);
		if (ll <= 8 || ll >= n || strcmp(l + ll - 8, ".desktop") ||
		    !isalnum((unsigned char)*l) ||
		    strspn(l, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrst"
			      "uvwxyz0123456789._+- ") != ll)
			continue;
		if (!out[0] || strcmp(l, out) < 0)
			kb_strlcpy(out, l, n);
	}
	free(text);
}

/* `key` in the [Desktop Entry] group of `text`. */
static void entry_get(const char *text, const char *key, char *out, size_t n)
{
	size_t kl = strlen(key);
	int in = 0;

	out[0] = 0;
	for (const char *l = text; l && *l; ) {
		size_t ll = strcspn(l, "\r\n");

		if (*l == '[')
			in = ll == 15 && !strncmp(l, "[Desktop Entry]", 15);
		else if (in && ll > kl && !strncmp(l, key, kl)) {
			const char *v = l + kl;

			while (*v == ' ' || *v == '\t')
				v++;
			if (*v == '=') {
				v++;
				while (*v == ' ' || *v == '\t')
					v++;
				if (v <= l + ll)
					snprintf(out, n, "%.*s",
						 (int)(l + ll - v), v);
				return;
			}
		}
		l += ll;
		l += strspn(l, "\r\n");
	}
}

/*
 * EVERYTHING KNOWN ABOUT A FILE BEFORE ANYTHING IS DONE WITH IT. -1, with the
 * reason, when it is no AppImage this system can use. A payload that cannot
 * be looked into here (DwarFS, or no sandbox) leaves the name the file's own
 * name gives and `inside` 0. `name_from` is the path the file's name is read
 * from, which is not `path` for the private copy an install works on.
 */
int appimage_probe(const char *path, const char *name_from, AppImage *ai,
		   char *why, size_t wn)
{
	unsigned char head[96] = {0};
	struct stat st;
	char leaf[256], *text, val[512];
	size_t len;
	ssize_t r;
	int fd;

	memset(ai, 0, sizeof(*ai));
	if (strlen(path) >= sizeof(ai->path)) {
		snprintf(why, wn, "its path is too long");
		return -1;
	}
	kb_strlcpy(ai->path, path, sizeof(ai->path));
	fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
	if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
		snprintf(why, wn, "%s", fd < 0 ? strerror(errno)
						: "it is not a file");
		if (fd >= 0)
			close(fd);
		return -1;
	}
	ai->size = (unsigned long long)st.st_size;
	r = pread(fd, head, 64, 0);
	if (appimage_head(head, r > 0 ? (size_t)r : 0, ai->size, &ai->offset,
			  why, wn) != 0) {
		close(fd);
		return -1;
	}
	memset(head, 0, sizeof(head));
	r = pread(fd, head, sizeof(head), (off_t)ai->offset);
	close(fd);
	ai->payload = appimage_payload(head, r > 0 ? (size_t)r : 0,
				       ai->size - ai->offset, why, wn);
	if (ai->payload < 0)
		return -1;

	appimage_from_filename(name_from, ai);
	if (ai->payload != APPIMAGE_SQUASHFS)
		return 0;
	payload_entry(ai, leaf, sizeof(leaf));
	if (!leaf[0] || !(text = payload_cat(ai, leaf, 1 << 18, &len)))
		return 0;
	ai->inside = 1;
	{
		char id[APPIMAGE_ID_MAX];

		make_id(leaf, strlen(leaf) - 8, id);
		if (id[0])
			kb_strlcpy(ai->id, id, sizeof(ai->id));
	}
	entry_get(text, "Name", val, sizeof(val));
	appimage_text(val, val, sizeof(val));
	if (val[0])
		appimage_text(val, ai->name, sizeof(ai->name));
	entry_get(text, "Comment", val, sizeof(val));
	appimage_text(val, ai->comment, sizeof(ai->comment));
	entry_get(text, "X-AppImage-Version", val, sizeof(val));
	if (val[0] && strlen(val) < sizeof(ai->version) &&
	    strspn(val, APPIMAGE_VERSION_CHARS) == strlen(val))
		kb_strlcpy(ai->version, val, sizeof(ai->version));
	entry_get(text, "Icon", val, sizeof(val));
	if (strlen(val) < sizeof(ai->icon) && isalnum((unsigned char)val[0]) &&
	    strspn(val, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
			"0123456789._+-") == strlen(val))
		kb_strlcpy(ai->icon, val, sizeof(ai->icon));
	free(text);
	return 0;
}

/* The application's picture, as the file holds it: a PNG or an SVG of at most
 * APPIMAGE_ICON_MAX bytes, malloc'd, or NULL. */
char *appimage_icon(const AppImage *ai, size_t *len)
{
	char try[3][96] = { ".DirIcon", "", "" };

	*len = 0;
	if (ai->payload != APPIMAGE_SQUASHFS)
		return NULL;
	if (ai->icon[0]) {
		snprintf(try[1], sizeof(try[1]), "%s.png", ai->icon);
		snprintf(try[2], sizeof(try[2]), "%s.svg", ai->icon);
	}
	for (int i = 0; i < 3; i++) {
		char *b;

		if (!try[i][0] ||
		    !(b = payload_cat(ai, try[i], APPIMAGE_ICON_MAX, len)))
			continue;
		if ((*len > 24 && !memcmp(b, "\211PNG\r\n\032\n", 8)) ||
		    (*len > 24 && *b == '<' && strstr(b, "<svg")))
			return b;
		free(b);
	}
	*len = 0;
	return NULL;
}

/* ── the image ─────────────────────────────────────────────────────────── */

/*
 * THE STEPS AFTER THE PAYLOAD IS IN PLACE, in the image build and over names
 * the file's author chose: every such name stays in a quoted variable, none
 * of them is written into this text, and the one name in it is the id, whose
 * characters appimage_id_ok() fixes.
 *
 * The box gets one command, `appimage.<id>`, which runs the payload's AppRun,
 * and one desktop entry: the payload's own with its program replaced by that
 * command, its keys that would hide it or start it another way dropped. The
 * command carries the prefix so that no shim on the host's PATH can be named
 * after a command the host has. The entry keeps the name the application gave
 * it, which is the name a single-instance program registers on the bus
 * (appimage_bus_ok()). APPIMAGE is not set, so an application that updates
 * itself by rewriting its own file finds none.
 *
 * `--no-sandbox` is taken out of a browser engine's command line: packagers
 * add it for distributions that forbid user namespaces, which a box allows.
 *
 * The icons go into hicolor under the same name: each size the payload has
 * there, else its top-level picture. The engine record is this lane's own,
 * because the program a launcher runs is the command above and not the
 * browser engine's binary.
 */
static const char setup_script[] =
	"[ -f \"$d/AppRun\" ] && [ -x \"$d/AppRun\" ] || { echo 'this AppImage "
	"has no AppRun program to start' >&2; exit 1; }; \\\n"
	"mkdir -p /usr/share/applications /usr/local/bin " STORE_ENGINES_DIR
	"; \\\n"
	"printf '%s\\n' '#!/bin/sh' \"export APPDIR=$d\" 'exec \"$APPDIR/AppRun\""
	" \"$@\"' > \"/usr/local/bin/$n\"; chmod 755 \"/usr/local/bin/$n\"; \\\n"
	"k=; if [ -n \"$(find \"$d\" -maxdepth 7 \\( -name chrome-sandbox -o "
	"-name chrome_crashpad_handler \\) -type f | head -n 1)\" ]; then "
	"k=chromium; fi; "
	"if [ -n \"$(find \"$d\" -maxdepth 7 \\( -name app.asar -o -path "
	"'*/resources/app' \\) | head -n 1)\" ]; then k=electron; fi; \\\n"
	"if [ -n \"$k\" ]; then echo \"$k $n\"; fi > " STORE_ENGINES "; \\\n"
	"e=; for f in \"$d\"/*.desktop; do if [ -f \"$f\" ]; then e=$f; break; fi; "
	"done; l=${e##*/}; l=${l%.desktop}; "
	"case $l in ''|[!A-Za-z0-9]*|*[!A-Za-z0-9._-]*) l=$n ;; esac; "
	"[ ${#l} -le 100 ] || l=$n; \\\n"
	"{ if [ -n \"$e\" ]; then head -c 262144 \"$e\" | tr -d '\\r'; echo; "
	"else echo '[Desktop Entry]'; fi; } | LC_ALL=C awk -v n=\"$n\" -v k=\"$k\" '"
	"function word(v) { if (v ~ /^\"/) { if (!sub(/^\"([^\"\\\\]|\\\\.)*\"[ \\t]*/, \"\", v)) v = \"\" } "
	"else sub(/^[^ \\t]+[ \\t]*/, \"\", v); return v } "
	"function finish() { if (m) { if (!name) print \"Name=\" n; "
	"if (!ex) print \"Exec=\" n \" %U\" } } "
	"/^\\[/ { finish(); m = ($0 == \"[Desktop Entry]\" && !seen); "
	"a = ($0 ~ /^\\[Desktop Action [A-Za-z0-9_-]+\\]$/); "
	"if (m || a) print; if (m) { seen = 1; print \"Type=Application\"; "
	"print \"Icon=\" n } next } "
	"!(m || a) || !/=/ { next } "
	"{ key = $0; sub(/[ \\t]*=.*/, \"\", key); v = $0; "
	"sub(/^[^=]*=[ \\t]*/, \"\", v) } "
	"key == \"Exec\" { if (v ~ /^env[ \\t]/) { v = word(v); "
	"while (v ~ /^[A-Za-z_][A-Za-z0-9_]*=/) v = word(v) } v = word(v); "
	"if (k != \"\") { v = \" \" v \" \"; gsub(/ --no-sandbox /, \" \", v); "
	"gsub(/^ +| +$/, \"\", v) } "
	"print \"Exec=\" n (v == \"\" ? \"\" : \" \" v); if (m) ex = 1; next } "
	"key ~ /^(Type|Icon|TryExec|Path|NoDisplay|Hidden|OnlyShowIn|NotShowIn|"
	"DBusActivatable|X-KDOS.*)$/ { next } "
	"key == \"Categories\" { v = \";\" v \";\"; gsub(/;Settings;/, \";\", v); "
	"gsub(/;;+/, \";\", v); v = substr(v, 2) } "
	"m && key == \"Name\" { if (v == \"\" || name) next; name = 1 } "
	"{ print key \"=\" v } END { finish() }' "
	"> \"/usr/share/applications/$l.desktop\"; \\\n"
	"h=/usr/share/icons/hicolor; c=0; \\\n"
	"put() { [ \"$(stat -Lc %s \"$1\")\" -le 4194304 ] || return 0; "
	"mkdir -p \"$h/$2/apps\"; cp -L --no-preserve=all \"$1\" "
	"\"$h/$2/apps/$n.$3\"; c=1; }; \\\n"
	"i=; if [ -n \"$e\" ]; then i=$(head -c 262144 \"$e\" | tr -d '\\r' | "
	"sed -n 's/^Icon=//p' | head -n 1); fi; i=${i##*/}; "
	"case $i in *.png|*.svg|*.xpm) i=${i%.*} ;; esac; "
	"case $i in ''|.*|*[!A-Za-z0-9._+-]*) i=.none ;; esac; \\\n"
	"for f in \"$d/usr/share/icons/hicolor\"/*/apps/\"$i\".png "
	"\"$d/usr/share/icons/hicolor\"/*/apps/\"$i\".svg; do [ -f \"$f\" ] || "
	"continue; s=${f%/apps/*}; s=${s##*/}; case $s in *[!0-9a-z@]*) "
	"continue ;; esac; put \"$f\" \"$s\" \"${f##*.}\"; done; \\\n"
	"for f in \"$d/$i.svg\" \"$d/$i.png\" \"$d/.DirIcon\"; do "
	"[ $c = 0 ] && [ -f \"$f\" ] || continue; "
	"if [ \"$(head -c 8 \"$f\" | od -An -tx1 | tr -d ' \\n')\" = "
	"89504e470d0a1a0a ]; then w=$(od -An -j 18 -N 2 -tu1 \"$f\" | "
	"awk '{ print $1 * 256 + $2 }'); s=48x48; "
	"for z in 64 128 256 512; do [ \"${w:-0}\" -lt $z ] || s=${z}x$z; done; "
	"put \"$f\" $s png; "
	"elif head -c 4096 \"$f\" | grep -q '<svg'; then put \"$f\" scalable "
	"svg; fi; done\n";

/*
 * THE CONTAINERFILE OF AN APPIMAGE'S IMAGE, in two forms over one set-up.
 *
 * With `ai`, the file's own unpack: the build context holds it under a fixed
 * name, mounted for the one RUN and never copied into a layer. A SquashFS is
 * unpacked by unsquashfs, a DwarFS by the file's own runtime. Both run as
 * uid 1000 with no capability, and the RUN has no network, so the most a
 * hostile runtime can write is its own directory.
 *
 * Without `ai`, the image built again over a newer runtime: the unpacked
 * application is taken out of the image it stands on now, because the file
 * may be long gone.
 *
 * THE SECOND FORM IS THE ONE THE DIGEST IS TAKEN OVER, whichever was built:
 * it holds the file's SHA-256, the id, the parent and the set-up, which is
 * everything that changes the result.
 *
 * noinline: gcc would otherwise see the self-test's short buffer here and warn
 * of the truncation that is under test.
 */
__attribute__((noinline))
int appimage_containerfile(const char *box, const char *parent,
			   const char *sha256, const AppImage *ai, char *out,
			   size_t n)
{
	char step[1024];
	int w;

	if (!ai)
		snprintf(step, sizeof(step),
			 "--mount=type=bind,from=" STORE_IMG_PREFIX "%s,"
			 "source=/opt/%s,target=/mnt set -eu; n=%s; d=/opt/$n; "
			 "cp -a /mnt \"$d\"; \\\n", box, box, box);
	else {
		char how[256];

		if (ai->payload == APPIMAGE_SQUASHFS)
			snprintf(how, sizeof(how), "unsquashfs -n -q -no-xattrs "
				 "-o %llu -d /opt/x/squashfs-root "
				 "/run/kdos-appimage", ai->offset);
		else
			snprintf(how, sizeof(how), "/run/kdos-appimage "
				 "--appimage-extract");
		snprintf(step, sizeof(step),
			 "--mount=type=bind,source=" APPIMAGE_CTX_NAME ","
			 "target=/run/kdos-appimage set -eu; n=%s; d=/opt/$n; \\\n"
			 "u='setpriv --reuid=1000 --regid=1000 --clear-groups "
			 "--inh-caps=-all --bounding-set=-all --no-new-privs "
			 "env -i PATH=/usr/bin:/bin HOME=/opt/x LC_ALL=C'; \\\n"
			 "mkdir -p /opt/x; chown 1000:1000 /opt/x; cd /opt/x; "
			 "$u %s >/dev/null; cd /; \\\n"
			 "r=; for f in squashfs-root AppDir; do if [ -d "
			 "\"/opt/x/$f\" ] && [ ! -L \"/opt/x/$f\" ]; then "
			 "r=/opt/x/$f; break; fi; done; \\\n"
			 "[ -n \"$r\" ] || { echo 'this AppImage did not unpack' "
			 ">&2; exit 1; }; \\\n"
			 "$u chmod -R u+rwX \"$r\"; mv \"$r\" \"$d\"; "
			 "rm -rf /opt/x; \\\n", box, how);
	}
	w = snprintf(out, n,
		     "FROM " STORE_IMG_PREFIX "%s\n"
		     "LABEL " STORE_PARENT_LABEL "=%s\n"
		     "LABEL " APPIMAGE_LABEL "sha256=%s\n"
		     "RUN --network=none %s%s",
		     parent, parent, sha256, step, setup_script);
	return w > 0 && (size_t)w < n ? 0 : -1;
}

/* ── the private copy ──────────────────────────────────────────────────── */

static void ctx_root(char *out, size_t n)
{
	const char *cache = getenv("XDG_CACHE_HOME");

	if (cache && *cache)
		snprintf(out, n, "%s/kdos-appbox", cache);
	else
		snprintf(out, n, "%s/.cache/kdos-appbox", kb_home_dir());
}

/* The contexts of installs that were killed: `appimage-<pid>` with no such
 * process. */
static void ctx_sweep(const char *root)
{
	char **names = kb_listdir(root, NULL);

	for (char **f = names; f && *f; f++) {
		char path[MAX_LINE + 300], *end;
		long pid;

		if (strncmp(*f, "appimage-", 9))
			continue;
		pid = strtol(*f + 9, &end, 10);
		if (*end || pid < 2 || kill((pid_t)pid, 0) == 0 ||
		    errno != ESRCH)
			continue;
		snprintf(path, sizeof(path), "%s/%s", root, *f);
		kb_rmtree(path);
	}
	kb_strv_free(names);
}

/* `from` read once from start to end, hashed, and written to `to` when there
 * is one. */
static int copy_hashed(const char *from, const char *to, char sha[65],
		       char *why, size_t wn)
{
	static char buf[1 << 18];
	int in = open(from, O_RDONLY | O_CLOEXEC | O_NONBLOCK), out = -1;
	struct stat st;
	KbSha256 s;
	ssize_t r = -1;

	if (in < 0 || fstat(in, &st) != 0 || !S_ISREG(st.st_mode) ||
	    (to && (out = open(to, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC,
			       0755)) < 0))
		goto fail;
	kb_sha256_init(&s);
	for (;;) {
		r = read(in, buf, sizeof(buf));
		if (r < 0 && errno == EINTR)
			continue;
		if (r <= 0)
			break;
		kb_sha256_update(&s, buf, (size_t)r);
		for (ssize_t o = 0; to && o < r; ) {
			ssize_t w = write(out, buf + o, (size_t)(r - o));

			if (w < 0 && errno == EINTR)
				continue;
			if (w <= 0)
				goto fail;
			o += w;
		}
	}
	if (r < 0)
		goto fail;
	close(in);
	if (out >= 0 && close(out) != 0) {
		snprintf(why, wn, "it could not be copied: %s", strerror(errno));
		return -1;
	}
	kb_sha256_final(&s, sha);
	return 0;
fail:
	snprintf(why, wn, "it could not be read and copied: %s",
		 strerror(errno));
	if (in >= 0)
		close(in);
	if (out >= 0)
		close(out);
	return -1;
}

/*
 * THE FILE IS COPIED BEFORE IT IS LOOKED AT, and hashed as it is copied: the
 * header that was checked, the digest a person was shown and the bytes that
 * are built are then the same ones, whatever happens to the file in a
 * download directory meanwhile. `want` is the digest the caller was told, ""
 * for none. The copy is the build context, a directory of its own holding
 * nothing else, and appimage_unstage() removes it.
 */
int appimage_stage(const char *path, const char *want, AppImage *ai,
		   char *ctx, size_t cn, char *why, size_t wn)
{
	char root[MAX_LINE], file[MAX_LINE + 64], sha[65];
	struct stat st;
	unsigned long long have;

	ctx[0] = 0;
	ctx_root(root, sizeof(root));
	kb_mkdir_p(root);
	ctx_sweep(root);
	have = fs_free_bytes(root);
	if (stat(path, &st) != 0) {
		snprintf(why, wn, "%s", strerror(errno));
		return -1;
	}
	if (have && (unsigned long long)st.st_size > have) {
		snprintf(why, wn, "there is no room to copy it: %s is free "
			 "where your files are", kb_human_size(have));
		return -1;
	}
	snprintf(ctx, cn, "%s/appimage-%ld", root, (long)getpid());
	kb_rmtree(ctx);
	if (mkdir(ctx, 0700) != 0) {
		snprintf(why, wn, "%s could not be made: %s", ctx,
			 strerror(errno));
		ctx[0] = 0;
		return -1;
	}
	snprintf(file, sizeof(file), "%s/" APPIMAGE_CTX_NAME, ctx);
	if (copy_hashed(path, file, sha, why, wn) != 0 ||
	    appimage_probe(file, path, ai, why, wn) != 0) {
		appimage_unstage(ctx);
		return -1;
	}
	kb_strlcpy(ai->sha256, sha, sizeof(ai->sha256));
	if (want[0] && strcasecmp(want, sha)) {
		snprintf(why, wn, "it has changed since it was looked at: its "
			 "SHA-256 is %s now", sha);
		appimage_unstage(ctx);
		return -1;
	}
	return 0;
}

void appimage_unstage(const char *ctx)
{
	if (ctx[0])
		kb_rmtree(ctx);
}

/* ── offline ───────────────────────────────────────────────────────────── */

/* Whether the kernel's tables hold a way out: a default route of IPv4's
 * (/proc/net/route) or one of IPv6's that is not the loopback's reject
 * (/proc/net/ipv6_route). */
int appimage_route(const char *v4, const char *v6)
{
	for (const char *l = v4; l && *l; l = strchr(l, '\n'), l = l ? l + 1 : l) {
		const char *t = strchr(l, '\t');

		if (t && !strncmp(t + 1, "00000000\t", 9))
			return 1;
	}
	for (const char *l = v6; l && *l; l = strchr(l, '\n'), l = l ? l + 1 : l) {
		const char *e = strchr(l, '\n');
		size_t ll = e ? (size_t)(e - l) : strlen(l);

		if (ll > 36 && !strncmp(l, "00000000000000000000000000000000 00 ",
					36) &&
		    !(l[ll - 1] == 'o' && l[ll - 2] == 'l' && l[ll - 3] == ' '))
			return 1;
	}
	return 0;
}

int appimage_online(void)
{
	char *v4 = kb_read_all("/proc/net/route", NULL);
	char *v6 = kb_read_all("/proc/net/ipv6_route", NULL);
	int on = appimage_route(v4, v6);

	free(v4);
	free(v6);
	return on;
}

/* ── kdos-appbox appimage ──────────────────────────────────────────────── */

/*
 * `appimage info <file>` answers what the dialog shows, as JSON: everything
 * appimage_probe() found, the digest, and the box an install would make or
 * replace. Exit 1 with `{"error":…}` for a file that is none.
 */
static int cmd_info(const char *path)
{
	char why[256], real[PATH_MAX], img[sizeof(STORE_IMG_PREFIX) + CAT_ID_MAX];
	AppImage ai;
	KbBuf j = {0};
	int rc = 0;

	if (!realpath(path, real))
		snprintf(why, sizeof(why), "%s", strerror(errno)), rc = 1;
	else if (appimage_probe(real, real, &ai, why, sizeof(why)) != 0 ||
		 copy_hashed(real, NULL, ai.sha256, why, sizeof(why)) != 0)
		rc = 1;
	if (rc) {
		kb_buf_str(&j, "{\"error\":");
		json_text(&j, why);
		kb_buf_str(&j, "}\n");
		fputs(j.p, stdout);
		kb_buf_free(&j);
		return 1;
	}
	kb_buf_str(&j, "{\"path\":");
	json_text(&j, real);
	kb_buf_printf(&j, ",\"id\":\"%s\",\"spec\":\"appimage:%s\","
		      "\"box\":\"" STORE_APPIMAGE_PREFIX "%s\",\"name\":",
		      ai.id, ai.id, ai.id);
	json_text(&j, ai.name);
	kb_buf_str(&j, ",\"comment\":");
	json_text(&j, ai.comment);
	kb_buf_printf(&j, ",\"version\":\"%s\",\"sha256\":\"%s\",\"bytes\":%llu,"
		      "\"payload\":\"%s\",\"inside\":%s", ai.version, ai.sha256,
		      ai.size, ai.payload == APPIMAGE_SQUASHFS ? "squashfs"
							       : "dwarfs",
		      ai.inside ? "true" : "false");
	snprintf(img, sizeof(img), STORE_IMG_PREFIX STORE_APPIMAGE_PREFIX "%s",
		 ai.id);
	{
		char old[65] = "", oldv[APPIMAGE_VERSION_MAX] = "";
		int have = box_exists(img + sizeof(STORE_IMG_PREFIX) - 1);

		if (have) {
			store_image_label(img + sizeof(STORE_IMG_PREFIX) - 1,
					  APPIMAGE_LABEL "sha256", old,
					  sizeof(old));
			store_image_label(img + sizeof(STORE_IMG_PREFIX) - 1,
					  APPIMAGE_LABEL "version", oldv,
					  sizeof(oldv));
		}
		kb_buf_printf(&j, ",\"installed\":%s,\"same\":%s,"
			      "\"installedVersion\":", have ? "true" : "false",
			      have && !strcmp(old, ai.sha256) ? "true" : "false");
		json_text(&j, oldv);
	}
	{
		char *h = profile_home(img + sizeof(STORE_IMG_PREFIX) - 1);
		char *home = kb_path_join(h, "home");

		kb_buf_printf(&j, ",\"files\":%s",
			      kb_is_dir(home) ? "true" : "false");
		free(home);
		free(h);
	}
	kb_buf_printf(&j, ",\"runtime\":%s,\"online\":%s}\n",
		      image_exists(STORE_IMG_PREFIX STORE_APPIMAGE_ROW)
			      ? "true" : "false",
		      appimage_online() ? "true" : "false");
	fputs(j.p, stdout);
	kb_buf_free(&j);
	return 0;
}

static int cmd_icon(const char *path)
{
	char why[256], real[PATH_MAX], *b;
	AppImage ai;
	size_t len;
	int rc;

	if (!realpath(path, real)) {
		fprintf(stderr, "kdos-appbox: %s: %s\n", path, strerror(errno));
		return 1;
	}
	if (appimage_probe(real, real, &ai, why, sizeof(why)) != 0) {
		fprintf(stderr, "kdos-appbox: %s: %s\n", path, why);
		return 1;
	}
	b = appimage_icon(&ai, &len);
	if (!b) {
		fprintf(stderr, "kdos-appbox: %s: no picture could be read from "
			"it\n", path);
		return 1;
	}
	rc = fwrite(b, 1, len, stdout) == len && fflush(stdout) == 0 ? 0 : 1;
	free(b);
	return rc;
}

int cmd_appimage(int argc, char **argv)
{
	if (argc == 1 && !strcmp(argv[0], "--selftest"))
		return appimage_selftest();
	if (argc == 1 && !strcmp(argv[0], "list"))
		return store_appimage_list();
	if (argc == 2 && !strcmp(argv[0], "info"))
		return cmd_info(argv[1]);
	if (argc == 2 && !strcmp(argv[0], "icon"))
		return cmd_icon(argv[1]);
	usage_die("usage: kdos-appbox appimage info <file> | icon <file> | list");
	return 2;
}

/* ── --selftest ────────────────────────────────────────────────────────── */

static int ai_bad;

static void ai_chk(int ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "  FAIL  appimage: %s\n", what);
		ai_bad++;
	}
}

static void put_le(unsigned char *p, int n, unsigned long long v)
{
	while (n--) {
		*p++ = (unsigned char)v;
		v >>= 8;
	}
}

/* A whole type 2 header whose section table is the last thing before
 * `shoff + 64`. */
static void good_head(unsigned char h[64], unsigned long long shoff)
{
	memset(h, 0, 64);
	memcpy(h, "\177ELF\2\1\1\0AI\2", 11);
	put_le(h + 18, 2, 62);
	put_le(h + 40, 8, shoff);
	put_le(h + 58, 2, 64);
	put_le(h + 60, 2, 1);
}

static void name_case(const char *file, const char *id, const char *name,
		      const char *version)
{
	AppImage ai;

	memset(&ai, 0, sizeof(ai));
	appimage_from_filename(file, &ai);
	if (strcmp(ai.id, id) || strcmp(ai.name, name) ||
	    strcmp(ai.version, version)) {
		fprintf(stderr, "  FAIL  appimage: %s is '%s' '%s' '%s'\n",
			file, ai.id, ai.name, ai.version);
		ai_bad++;
	}
}

int appimage_selftest(void)
{
	static const char evil[] = "a\n'; touch /tmp/x; echo \"$(id)\" `id` \\";
	unsigned char *h = kb_calloc(1, 64), *sb = kb_calloc(1, 96);
	unsigned long long off;
	char why[256], t[64], cf[16384];
	AppImage ai;

	good_head(h, 1000);
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) == 0 &&
	       off == 1064, "the payload starts at the section table's end");
	/* Exactly sized allocations: a read past any of these is ASan's. */
	for (size_t n = 0; n < 64; n++) {
		unsigned char *cut = kb_calloc(1, n ? n : 1);

		memcpy(cut, h, n);
		ai_chk(appimage_head(cut, n, n, &off, why, sizeof(why)) != 0,
		       "a cut header is refused");
		free(cut);
	}
	ai_chk(appimage_head(h, 64, 1063, &off, why, sizeof(why)) != 0,
	       "a section table past the end is refused");
	ai_chk(appimage_head(h, 64, 1064, &off, why, sizeof(why)) != 0,
	       "a file with no payload is refused");
	put_le(h + 40, 8, ~0ULL - 10);
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0,
	       "an offset that wraps is refused");
	put_le(h + 40, 8, 1ULL << 63);
	put_le(h + 58, 2, 65535);
	put_le(h + 60, 2, 65535);
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0,
	       "the largest table is refused");
	good_head(h, 1000);
	put_le(h + 60, 2, 0);
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0,
	       "no sections is refused");
	good_head(h, 1000);
	h[10] = 1;
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0 &&
	       strstr(why, "type 1"), "a type 1 file is refused by name");
	good_head(h, 1000);
	h[18] = 183;
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0 &&
	       strstr(why, "processor"), "an arm64 file is refused");
	good_head(h, 1000);
	h[8] = 0;
	ai_chk(appimage_head(h, 64, 5000, &off, why, sizeof(why)) != 0,
	       "an ordinary program is no AppImage");

	memcpy(sb, "hsqs", 4);
	put_le(sb + 12, 4, 131072);
	put_le(sb + 28, 2, 4);
	put_le(sb + 40, 8, 4096);
	ai_chk(appimage_payload(sb, 96, 4096, why, sizeof(why)) ==
	       APPIMAGE_SQUASHFS, "a SquashFS superblock");
	ai_chk(appimage_payload(sb, 96, 4095, why, sizeof(why)) < 0,
	       "a SquashFS longer than the file is refused");
	ai_chk(appimage_payload(sb, 40, 4096, why, sizeof(why)) < 0,
	       "a cut superblock is refused");
	put_le(sb + 12, 4, 131073);
	ai_chk(appimage_payload(sb, 96, 4096, why, sizeof(why)) < 0,
	       "an impossible block size is refused");
	ai_chk(appimage_payload((const unsigned char *)"DWARFS\2\5", 8, 8, why,
				sizeof(why)) == APPIMAGE_DWARFS, "DwarFS");
	ai_chk(appimage_payload((const unsigned char *)"CD001", 5, 5, why,
				sizeof(why)) < 0, "another payload is refused");

	name_case("/d/Obsidian-1.16.2.AppImage", "obsidian", "Obsidian",
		  "1.16.2");
	name_case("/d/FreeCAD_26.3-conda-Linux-x86_64-py311.AppImage",
		  "freecad", "FreeCAD", "26.3");
	name_case("/d/Ghostty-1.4.0-x86_64.AppImage", "ghostty", "Ghostty",
		  "1.4.0");
	name_case("/d/nvim-linux-x86_64.appimage", "nvim", "nvim", "");
	name_case("/d/OrcaSlicer_Linux_V2.3.1.AppImage", "orcaslicer",
		  "OrcaSlicer", "V2.3.1");
	name_case("/d/My Cool App (2).AppImage", "my-cool-app", "My Cool App",
		  "");
	name_case("/d/....AppImage", "application", "...", "");
	name_case("/d/x.tw12.AppImage", "x-tw12", "x.tw12", "");

	name_case("/d/Foo_-_Bar..x.AppImage", "foo_bar.x", "Foo_-_Bar..x", "");

	memset(&ai, 0, sizeof(ai));
	appimage_from_filename(evil, &ai);
	ai_chk(appimage_id_ok(ai.id), "a hostile file name makes a plain id");
	ai_chk(!strchr(ai.name, '\n'), "no line break in a shown name");
	{
		char a[300], ida[APPIMAGE_ID_MAX], idb[APPIMAGE_ID_MAX];

		memset(a, 'a', 200);
		a[200] = 0;
		make_id(a, 200, ida);
		a[199] = 'b';
		make_id(a, 200, idb);
		ai_chk(appimage_id_ok(ida) && appimage_id_ok(idb) &&
		       strcmp(ida, idb), "two long names stay two ids");
		make_id("com.github.somebodyxxy.longname.Main", 36, ida);
		ai_chk(appimage_id_ok(ida) && strlen(ida) < APPIMAGE_ID_MAX &&
		       !strstr(ida, ".-"), "a name cut at a dot is an id");
	}
	appimage_text("A\xe2\x80\xae" "B\x1b[1m\xff\xc3", t, sizeof(t));
	ai_chk(!strcmp(t, "AB[1m"), "a shown name has no marks and no bytes of "
	       "a broken character");
	appimage_text("<img src=x>Tidy", t, sizeof(t));
	ai_chk(!strchr(t, '<'), "a shown name holds no tag");
	{
		static const char raw[] = "/h/a ${b $HOME %24 \\x\n\"q\".App";
		char enc[sizeof(raw) * 3];

		appimage_label_encode(raw, enc, sizeof(enc));
		ai_chk(!strpbrk(enc, "$\\\n\""), "a label has nothing podman "
		       "would expand");
		appimage_label_decode(enc);
		ai_chk(!strcmp(enc, raw), "and reads back as it was");
		kb_strlcpy(enc, "50%", sizeof(enc));
		appimage_label_decode(enc);
		ai_chk(!strcmp(enc, "50%"), "a cut escape is left as it is");
	}
	appimage_text("\xc3\xa9\xc3\xa9", t, 4);
	ai_chk(!strcmp(t, "\xc3\xa9"), "a name is cut at a character");

	ai_chk(!appimage_id_ok("../x") && !appimage_id_ok("a b") &&
	       !appimage_id_ok("") && !appimage_id_ok("A") &&
	       !appimage_id_ok("x.tw1") && !appimage_id_ok("a.-b") && appimage_id_ok("md.obsidian.obsidian"),
	       "an id is a box name");

	entry_get("[X]\nName=no\n[Desktop Entry]\nNames=no\nName = Yes\r\n", "Name",
		  t, sizeof(t));
	ai_chk(!strcmp(t, "Yes"), "the main group's key");
	entry_get("[Desktop Entry]\nName", "Name", t, sizeof(t));
	ai_chk(!t[0], "a key with no value");

	ai_chk(appimage_bus_ok("md.obsidian.Obsidian", "/nonexistent") &&
	       appimage_bus_ok("org.kde.krita", "/nonexistent"),
	       "an application owns its own bus name");
	ai_chk(!appimage_bus_ok("org.kde", "/nonexistent") &&
	       !appimage_bus_ok("firefox", "/nonexistent") &&
	       !appimage_bus_ok("org.kde.KWin", "/nonexistent") &&
	       !appimage_bus_ok("org.freedesktop.Notifications", "/nonexistent"),
	       "and none of the desktop's");
	{
		char dir[] = "/tmp/kdos-appimage.XXXXXX", f[256];

		if (mkdtemp(dir)) {
			snprintf(f, sizeof(f), "%s/dbus-1/services", dir);
			kb_mkdir_p(f);
			snprintf(f, sizeof(f), "%s/dbus-1/services/"
				 "im.dino.Dino.service", dir);
			kb_write_file(f, "");
			ai_chk(!appimage_bus_ok("im.dino.Dino", dir) &&
			       appimage_bus_ok("im.dino.Din", dir),
			       "nor one of this system's services");
			kb_rmtree(dir);
		}
	}

	/* The file's name is in none of the Containerfile: the id is. */
	memset(&ai, 0, sizeof(ai));
	appimage_from_filename(evil, &ai);
	ai.payload = APPIMAGE_SQUASHFS;
	ai.offset = 188392;
	{
		char box[CAT_ID_MAX];

		snprintf(box, sizeof(box), STORE_APPIMAGE_PREFIX "%s", ai.id);
		ai_chk(appimage_containerfile(box, STORE_APPIMAGE_ROW, "00", &ai,
					      cf, sizeof(cf)) == 0 &&
		       strstr(cf, "RUN --network=none ") &&
		       strstr(cf, "unsquashfs -n -q -no-xattrs -o 188392 ") &&
		       !strstr(cf, "touch") && !strstr(cf, "COPY"),
		       "the unpack has no network and no name from the file");
		ai.payload = APPIMAGE_DWARFS;
		ai_chk(appimage_containerfile(box, STORE_APPIMAGE_ROW, "00", &ai,
					      cf, sizeof(cf)) == 0 &&
		       strstr(cf, "$u /run/kdos-appimage --appimage-extract"),
		       "a DwarFS file unpacks itself, as an ordinary user");
		ai_chk(appimage_containerfile(box, STORE_APPIMAGE_ROW, "00",
					      NULL, cf, sizeof(cf)) == 0 &&
		       strstr(cf, "from=" STORE_IMG_PREFIX STORE_APPIMAGE_PREFIX),
		       "a rebuild takes the application from its own image");
		ai_chk(appimage_containerfile(box, STORE_APPIMAGE_ROW, "00",
					      NULL, cf, 512) != 0,
		       "half a Containerfile is none");
	}

	ai_chk(appimage_route("Iface\tDestination\neth0\t00000000\t0102A8C0\n",
			      NULL), "an IPv4 default route is a way out");
	ai_chk(!appimage_route("Iface\tDestination\neth0\t0002A8C0\t00000000\n",
			       "00000000000000000000000000000000 00 "
			       "00000000000000000000000000000000 00 0 ffffffff "
			       "1 0 00200200       lo\n"),
	       "a local network and the loopback's reject are none");
	free(h);
	free(sb);
	if (ai_bad)
		return 1;
	printf("  appimage selftest: ok\n");
	return 0;
}
