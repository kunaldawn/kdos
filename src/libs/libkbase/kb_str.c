/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   libkbase — strings
 * ---------------------------------
 */

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "kbase.h"

void kb_strlcpy(char *d, const char *s, size_t n)
{
	if (!n)
		return;
	size_t i = 0;
	for (; i + 1 < n && s[i]; i++)
		d[i] = s[i];
	d[i] = 0;
}

int kb_str_ieq(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return 0;
	return *a == *b;
}

const char *kb_basename(const char *p)
{
	const char *s = strrchr(p, '/');
	return s ? s + 1 : p;
}

int kb_name_ok(const char *s)
{
	size_t n = 0;

	if (!s || !isalnum((unsigned char)*s))
		return 0;
	for (const char *c = s; *c; c++, n++)
		if (n >= KB_NAME_MAX ||
		    (!isalnum((unsigned char)*c) && *c != '.' && *c != '_' &&
		     *c != '-'))
			return 0;
	return 1;
}

const char *kb_human_size(unsigned long long bytes)
{
	static char buf[8][32];
	static int slot;
	char *b = buf[slot = (slot + 1) & 7];
	const char *u[] = { "B", "K", "M", "G", "T", "P" };
	double v = (double)bytes;
	int i = 0;
	while (v >= 1024.0 && i < 5) {
		v /= 1024.0;
		i++;
	}
	if (i == 0)
		snprintf(b, 32, "%llu%s", bytes, u[0]);
	else if (v < 10.0)
		snprintf(b, 32, "%.1f%s", v, u[i]);
	else
		snprintf(b, 32, "%.0f%s", v, u[i]);
	return b;
}

/*
 * A path as a `file://` URI, escaped the way every other program on the
 * machine escapes it.
 *
 * THE ESCAPE SET IS NOT A CHOICE. The thumbnail cache is named by the MD5 of
 * this string, and the cache is SHARED — a file manager, an image viewer and
 * this desktop all write into it. Escape one character differently and every
 * thumbnail misses: the entry is there, under a name nothing else computes.
 * The set is glib's `G_URI_RESERVED_CHARS_ALLOWED_IN_PATH` plus the unreserved
 * characters, which is what `g_filename_to_uri()` produces.
 *
 * Uppercase hex, for the same reason: `%2F` and `%2f` are the same URI and
 * different strings, and the hash is over the string.
 */
void kb_uri_file(const char *path, char *out, size_t n)
{
	static const char hex[] = "0123456789ABCDEF";
	static const char keep[] = "-_.~!$&'()*+,;=:@/";
	size_t o = 0;

	if (!out || n < 8)
		return;
	o += (size_t)snprintf(out, n, "file://");
	for (const unsigned char *p = (const unsigned char *)path;
	     *p && o + 4 < n; p++) {
		if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
		    (*p >= '0' && *p <= '9') || strchr(keep, *p)) {
			out[o++] = (char)*p;
			continue;
		}
		out[o++] = '%';
		out[o++] = hex[*p >> 4];
		out[o++] = hex[*p & 0x0f];
	}
	out[o] = '\0';
}

static int hexval(unsigned char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

/* See kbase.h. */
int kb_uri_path(const char *uri, char *out, size_t n)
{
	const char *p;
	size_t o = 0;

	if (!uri || !out || n < 2)
		return 0;
	if (strncmp(uri, "file://", 7) != 0) {
		if (strlen(uri) >= n)
			return 0;
		snprintf(out, n, "%s", uri);
		return 1;
	}

	p = uri + 7;
	if (!strncmp(p, "localhost/", 10))
		p += 9;
	/* Whatever is left must be the path itself. Anything else between the
	 * slashes is a host, and this machine is not it. */
	if (*p != '/')
		return 0;

	for (; *p; p++) {
		int hi, lo;

		if (o + 1 >= n)
			return 0;
		if (*p != '%') {
			out[o++] = *p;
			continue;
		}
		hi = hexval((unsigned char)p[1]);
		lo = hi < 0 ? -1 : hexval((unsigned char)p[2]);
		/* A stray `%` is a literal one. A URI this program wrote never
		 * has one, and a file whose name does is not a reason to
		 * refuse to open it. */
		if (lo < 0) {
			out[o++] = *p;
			continue;
		}
		/* A NUL would end the path early and hand the caller a
		 * different file from the one named. */
		if (!(hi * 16 + lo))
			return 0;
		out[o++] = (char)(hi * 16 + lo);
		p += 2;
	}
	out[o] = '\0';
	return 1;
}
