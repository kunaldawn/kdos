/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkxdg — splitting an Exec line
 *
 * See kxdg.h for why this is not a strtok. In short: the shipped appbox has
 * entries this gets right and a whitespace split gets wrong, and the failure
 * mode of every one of them is an application that appears not to start.
 * ---------------------------------
 */

#include <stdlib.h>
#include <string.h>

#include "kxdg.h"

struct sink {
	char *store;
	size_t cap, used;
	const char **argv;
	int max, n;
	int arg_open;		/* a word is being built */
	int overflow;
};

static void sink_open(struct sink *s)
{
	if (s->arg_open || s->overflow)
		return;
	if (s->n >= s->max || s->used + 1 >= s->cap) {
		s->overflow = 1;
		return;
	}
	s->argv[s->n++] = s->store + s->used;
	s->arg_open = 1;
}

static void sink_putc(struct sink *s, char c)
{
	if (s->overflow)
		return;
	sink_open(s);
	if (s->overflow)
		return;
	if (s->used + 2 >= s->cap) {
		s->overflow = 1;
		return;
	}
	s->store[s->used++] = c;
}

static void sink_puts(struct sink *s, const char *p)
{
	for (; *p; p++)
		sink_putc(s, *p);
}

/* End the current word. An EMPTY word is kept when it was quoted — `""` is a
 * real, empty argument — and dropped when it was only whitespace. */
static void sink_close(struct sink *s)
{
	if (!s->arg_open || s->overflow)
		return;
	s->store[s->used++] = '\0';
	s->arg_open = 0;
}

/*
 * A field code, expanded. Returns how many bytes of `p` it consumed (0 when
 * `p` is not one).
 *
 * `%%` is a literal percent and is the only escape here. Everything else is a
 * placeholder: the four file codes expand to what was passed and the rest
 * expand to nothing, because there is no icon, no translated name and no
 * device for this program to substitute.
 */
static int field_code(struct sink *s, const char *p, const char *const *files,
		      int nfiles)
{
	if (p[0] != '%' || !p[1])
		return 0;
	/* Rewriting rather than running: every code survives untouched. */
	if (nfiles < 0) {
		sink_putc(s, p[0]);
		sink_putc(s, p[1]);
		return 2;
	}
	switch (p[1]) {
	case '%':
		sink_putc(s, '%');
		return 2;
	case 'f':
	case 'u':
		/* One file. A code that expands to nothing must not leave an
		 * empty argument behind — `mpv --` with a stray "" is `mpv`
		 * being told to open a file with no name. */
		if (nfiles > 0 && files[0] && files[0][0]) {
			sink_open(s);
			sink_puts(s, files[0]);
		}
		return 2;
	case 'F':
	case 'U':
		for (int i = 0; i < nfiles; i++) {
			if (!files[i] || !files[i][0])
				continue;
			if (i)
				sink_close(s);
			sink_open(s);
			sink_puts(s, files[i]);
		}
		return 2;
	case 'i':
	case 'c':
	case 'k':
	case 'd':
	case 'D':
	case 'n':
	case 'N':
	case 'v':
	case 'm':
		return 2;
	default:
		/* Not a code we know: leave the byte alone rather than eating
		 * an argument. A `%` in a path is legal. */
		return 0;
	}
}

/*
 * The desktop-entry string escapes, taken off the whole line before the
 * quoting is read: `\s` `\t` `\n` `\r` and `\\` are what KConfig decodes
 * first in Plasma, so a backslash or a `$` inside a quoted argument is
 * written `\\\\` or `\\$` and a reader that skipped this layer would
 * keep one backslash too many. Any other backslash is left for the quoting
 * to read. The result is never longer than the line.
 */
static void unescape_string(const char *in, char *out)
{
	while (*in) {
		if (*in != '\\' || !in[1]) {
			*out++ = *in++;
			continue;
		}
		switch (in[1]) {
		case 's': *out++ = ' '; break;
		case 't': *out++ = '\t'; break;
		case 'n': *out++ = '\n'; break;
		case 'r': *out++ = '\r'; break;
		case '\\': *out++ = '\\'; break;
		default:
			*out++ = in[0];
			*out++ = in[1];
			break;
		}
		in += 2;
	}
	*out = '\0';
}

static int split_line(const char *p, const char *const *files, int nfiles,
		      char *store, size_t cap, const char **argv, int max)
{
	struct sink s = { store, cap, 0, argv, max, 0, 0, 0 };

	while (*p && !s.overflow) {
		if (*p == ' ' || *p == '\t') {
			sink_close(&s);
			p++;
			continue;
		}
		if (*p == '"' || *p == '\'') {
			/*
			 * The spec quotes with `"` and escapes `"`, `` ` ``,
			 * `$` and `\` inside it with a backslash; before any
			 * other character the backslash is kept, as KShell
			 * keeps it, so a launcher runs the argument Plasma
			 * would. `'` is not in the spec but appears in real
			 * entries and is treated as a dumb quote — the
			 * alternative is splitting a path that contains an
			 * apostrophe.
			 */
			char q = *p++;
			sink_open(&s);	/* "" is an argument */
			while (*p && *p != q) {
				if (q == '"' && *p == '\\' && p[1] &&
				    strchr("\"`$\\", p[1])) {
					p++;
					sink_putc(&s, *p++);
					continue;
				}
				sink_putc(&s, *p++);
			}
			if (*p == q)
				p++;
			continue;
		}
		if (*p == '\\' && p[1]) {
			p++;
			sink_putc(&s, *p++);
			continue;
		}
		int used = field_code(&s, p, files, nfiles);
		if (used) {
			p += used;
			continue;
		}
		sink_putc(&s, *p++);
	}
	sink_close(&s);
	if (s.overflow)
		return 0;
	return s.n;
}

int kxdg_exec_split(const char *exec, const char *const *files, int nfiles,
		    char *store, size_t cap, const char **argv, int max)
{
	char *line;
	int n;

	if (!exec || !store || !argv || max < 1 || cap < 2)
		return 0;
	if (!files && nfiles > 0)
		nfiles = 0;
	line = malloc(strlen(exec) + 1);
	if (!line)
		return 0;
	unescape_string(exec, line);
	n = split_line(line, files, nfiles, store, cap, argv, max);
	free(line);
	return n;
}

/*
 * What forces a word into double quotes: KShell's metacharacters
 * (kcoreaddons' isMeta, `\'"$`<>|;&(){}*?#[]`), the desktop-entry spec's
 * reserved characters (adding space, tab, newline and `~`) and carriage
 * return. Plasma reads a launcher's Exec with KShell::splitArgs(AbortOnMeta),
 * and one metacharacter left outside quotes makes KIO run the whole line as
 * `/bin/sh -c` on the host — the entry's words become shell code.
 */
static int reserved(unsigned char c)
{
	return c && strchr(" \t\n\r\"'\\$`<>|;&(){}*?#[]~", c);
}

/* `NAME=` at the head of a word: KShell takes a first word of that shape for
 * a shell assignment and aborts on it, so it is quoted wherever it falls. */
static int assignment(const char *w)
{
	if (!(*w == '_' || (*w >= 'A' && *w <= 'Z') || (*w >= 'a' && *w <= 'z')))
		return 0;
	while (*w == '_' || (*w >= 'A' && *w <= 'Z') ||
	       (*w >= 'a' && *w <= 'z') || (*w >= '0' && *w <= '9'))
		w++;
	return *w == '=';
}

/*
 * Inside the quotes the two layers are written outside in. The quoting rule
 * escapes `"` `` ` `` `$` and `\` with a backslash; the string rule then
 * doubles every backslash, so `$` is `\\$` and `\` is `\\\\` in the file, and
 * a newline, tab or return is `\n`, `\t`, `\r`. Every backslash written is
 * one KConfig decodes: an escape it does not know makes it stop decoding and
 * keep the rest of the line mangled, which can leave a `$` bare inside the
 * quotes and hand the line to a shell again.
 */
int kxdg_exec_quote(const char *arg, char *out, size_t n)
{
	size_t used = 0;
	int need = 0;

	if (!arg || !out || n < 2)
		return -1;
	need = !*arg || assignment(arg);
	for (const char *p = arg; *p && !need; p++)
		need = reserved((unsigned char)*p);
	if (!need) {
		size_t l = strlen(arg);
		if (l + 1 > n)
			return -1;
		memcpy(out, arg, l + 1);
		return 0;
	}
	out[used++] = '"';
	for (const char *p = arg; *p; p++) {
		const char *put;
		char one[2] = { *p, 0 };

		switch (*p) {
		case '"': put = "\\\\\""; break;
		case '`': put = "\\\\`"; break;
		case '$': put = "\\\\$"; break;
		case '\\': put = "\\\\\\\\"; break;
		case '\n': put = "\\n"; break;
		case '\t': put = "\\t"; break;
		case '\r': put = "\\r"; break;
		default: put = one; break;
		}
		size_t l = strlen(put);
		if (used + l + 2 > n)
			return -1;
		memcpy(out + used, put, l);
		used += l;
	}
	if (used + 2 > n)
		return -1;
	out[used++] = '"';
	out[used] = '\0';
	return 0;
}
