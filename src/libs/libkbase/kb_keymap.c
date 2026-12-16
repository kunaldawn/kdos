/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kb_keymap — a layout's console map, and what a passphrase meets there
 * ---------------------------------
 */

#include <string.h>

#include "kbase.h"

extern const KbKeymap kb_keymap_rows[];
extern const size_t kb_keymap_nrows;

const KbKeymap *kb_keymap_for(const char *layout, const char *variant)
{
	if (!layout)
		return NULL;
	if (!variant)
		variant = "";
	for (size_t i = 0; i < kb_keymap_nrows; i++)
		if (!strcmp(kb_keymap_rows[i].layout, layout) &&
		    !strcmp(kb_keymap_rows[i].variant, variant))
			return &kb_keymap_rows[i];
	return NULL;
}

/* The length of the UTF-8 character at `s`, or 0 for a byte that does not
 * start one, a cut sequence, an overlong form, a surrogate or a code point
 * past U+10FFFF. */
static size_t utf8_len(const unsigned char *s)
{
	size_t n;
	unsigned cp;

	if (*s < 0x80)
		return 1;
	if (*s >= 0xc2 && *s <= 0xdf)
		n = 2, cp = *s & 0x1f;
	else if (*s >= 0xe0 && *s <= 0xef)
		n = 3, cp = *s & 0x0f;
	else if (*s >= 0xf0 && *s <= 0xf4)
		n = 4, cp = *s & 0x07;
	else
		return 0;
	for (size_t i = 1; i < n; i++) {
		if ((s[i] & 0xc0) != 0x80)
			return 0;
		cp = cp << 6 | (s[i] & 0x3f);
	}
	if ((n == 3 && cp < 0x800) || (n == 4 && cp < 0x10000) ||
	    (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
		return 0;
	return n;
}

/* `c`, `len` bytes, as a whole character of the UTF-8 string `set`: UTF-8
 * never starts a character inside another, so a match of all its bytes is
 * a match of the character. */
static int has_char(const char *set, const char *c, size_t len)
{
	for (const char *p = set; *p; p++)
		if (!strncmp(p, c, len))
			return 1;
	return 0;
}

int kb_keymap_misses(const KbKeymap *m, const char *s, char *out, size_t n)
{
	size_t used = 0;
	int count = 0;

	if (n)
		out[0] = 0;
	while (*s) {
		size_t len = utf8_len((const unsigned char *)s);
		int ok;

		if (!len) {
			count++;
			s++;
			continue;
		}
		if (len == 1)
			ok = m && m->latin && *s >= 0x20 && *s < 0x7f &&
			     !strchr(m->differ, *s);
		else
			ok = m && m->latin && has_char(m->same, s, len);
		if (!ok) {
			count++;
			if (used + len < n && !has_char(out, s, len) &&
			    (len > 1 || (*s >= 0x20 && *s < 0x7f))) {
				memcpy(out + used, s, len);
				out[used += len] = 0;
			}
		}
		s += len;
	}
	return count;
}
