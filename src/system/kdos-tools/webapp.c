/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos webapp — a web site as an application of its own
 *
 *   kdos webapp                        the web apps, one per line
 *   kdos webapp list [--json]
 *   kdos webapp known [--json]         the sites KDOS suggests
 *   kdos webapp add [--name NAME] [--icon FILE] [--category CAT]
 *                   [--no-fetch] URL|KNOWN-NAME
 *   kdos webapp remove ID
 *
 * THE WINDOW IS FIREFOX'S OWN. Firefox ESR carries a site-application window
 * (its taskbar tabs: no tab strip, a reduced toolbar), which upstream leaves
 * switched off on Linux. It is switched on here in each web app's own profile
 * and nowhere else, so the browser a person uses is not changed by it. The
 * profile is given a registry (taskbartabs/taskbartabs.json) already holding
 * this one site, whose shortcutRelativePath names our desktop entry: Firefox
 * takes the window's application id from that name, and an application id
 * equal to the entry's is what makes the task manager show the site's icon
 * and not Firefox's.
 *
 * ONE PROFILE EACH. Cookies, logins, permissions and downloads of one web app
 * are not another's and not the browser's, and removing the web app removes
 * them all.
 *
 * EVERYTHING A SITE SAYS IS HOSTILE TEXT. Its name goes into a desktop entry,
 * where a newline would start a key of the site's choosing, so control
 * characters and direction overrides are dropped; the address is held to the
 * characters a URL is written in; the picture is kept only when its first
 * bytes are those of an image. No shell is involved at either end: curl is
 * started with an argument vector, and the entry's Exec= is quoted by
 * kxdg_exec_quote.
 *
 *   $XDG_DATA_HOME/kdos/webapps/<id>/app.json      name, url, id, icon
 *   $XDG_DATA_HOME/kdos/webapps/<id>/icon.<ext>
 *   $XDG_DATA_HOME/kdos/webapps/<id>/profile/      Firefox's profile
 *   $XDG_DATA_HOME/applications/io.kdos.webapp.<id>.desktop
 * ---------------------------------
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/random.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#include "kbase.h"
#include "kbuild.h"
#include "kdos-tools.h"
#include "kxdg.h"

#define WA_BROWSER "firefox-esr"
#define WA_PREFIX "io.kdos.webapp."
#define WA_URL_MAX 2048
#define WA_NAME_MAX 80
#define WA_ID_MAX 48
/* What curl may receive, and what that may unpack to: a few kilobytes of
 * gzip are gigabytes of page, and the page is read whole. */
#define WA_FETCH_MAX "4194304"
#define WA_FILE_MAX (32L << 20)

static int usage(void)
{
	fprintf(stderr,
		"usage: kdos webapp [list] [--json]    the web apps you have\n"
		"       kdos webapp known [--json]     the sites KDOS suggests\n"
		"       kdos webapp add [--name NAME] [--icon FILE] "
		"[--category CAT]\n"
		"                       [--no-fetch] URL|KNOWN-NAME\n"
		"       kdos webapp remove ID\n"
		"\nA web app is a site with a window, an icon, a menu entry "
		"and logins of its own.\n");
	return 2;
}

/* ── text a site or a person supplied ─────────────────────────────────── */

/* The length of the UTF-8 sequence at s and its code point, or 0 when the
 * bytes there are not one. */
static int utf8_at(const unsigned char *s, unsigned *cp)
{
	int n;

	if (s[0] < 0x80) {
		*cp = s[0];
		return 1;
	}
	if (s[0] >= 0xc2 && s[0] < 0xe0) {
		n = 2;
		*cp = s[0] & 0x1f;
	} else if (s[0] >= 0xe0 && s[0] < 0xf0) {
		n = 3;
		*cp = s[0] & 0x0f;
	} else if (s[0] >= 0xf0 && s[0] < 0xf5) {
		n = 4;
		*cp = s[0] & 0x07;
	} else {
		return 0;
	}
	for (int i = 1; i < n; i++) {
		if ((s[i] & 0xc0) != 0x80)
			return 0;
		*cp = *cp << 6 | (s[i] & 0x3f);
	}
	if ((n == 3 && *cp < 0x800) || (n == 4 && *cp < 0x10000) ||
	    *cp > 0x10ffff || (*cp >= 0xd800 && *cp < 0xe000))
		return 0;
	return n;
}

/* `s` as one line fit for a menu: runs of white space are one space, and
 * control characters, direction overrides, zero-width characters and bytes
 * that are not UTF-8 are gone. Returns 0 when nothing is left. */
static int clean_name(const char *s, char *out, size_t cap)
{
	size_t used = 0;
	int gap = 0;

	for (const unsigned char *p = (const unsigned char *)s; *p;) {
		unsigned cp;
		int n = utf8_at(p, &cp);

		if (!n) {
			p++;
			continue;
		}
		if (cp == ' ' || (cp >= 9 && cp <= 13) || cp == 0xa0 ||
		    cp == 0x2028 || cp == 0x2029) {
			gap = used > 0;
			p += n;
			continue;
		}
		if (cp < 0x20 || (cp >= 0x7f && cp < 0xa0) ||
		    (cp >= 0x200b && cp <= 0x200f) ||
		    (cp >= 0x202a && cp <= 0x202e) ||
		    (cp >= 0x2060 && cp <= 0x206f) || cp == 0xfeff) {
			p += n;
			continue;
		}
		if (used + (size_t)n + (size_t)gap + 1 > cap)
			break;
		if (gap)
			out[used++] = ' ';
		gap = 0;
		memcpy(out + used, p, (size_t)n);
		used += (size_t)n;
		p += n;
	}
	out[used] = 0;
	return used > 0;
}

/* The characters RFC 3986 writes a URL in. Anything else has to arrive
 * percent-encoded, which every browser's address bar copies it as. */
static int url_char(unsigned char c)
{
	return isalnum(c) || (c && strchr("-._~:/?#[]@!$&'()*+,;=%", c));
}

/* The host of `url` in lower case, without the port. 0 when it has none. */
static int url_host(const char *url, char *out, size_t cap)
{
	const char *a = strstr(url, "://"), *e;
	size_t n;

	if (!a)
		return 0;
	a += 3;
	e = a + strcspn(a, "/?#");
	if (*a == '[') {
		const char *b = memchr(a, ']', (size_t)(e - a));

		if (!b)
			return 0;
		e = b + 1;
	} else {
		const char *c = memchr(a, ':', (size_t)(e - a));

		if (c)
			e = c;
	}
	n = (size_t)(e - a);
	if (!n || n >= cap)
		return 0;
	for (size_t i = 0; i < n; i++)
		out[i] = (char)tolower((unsigned char)a[i]);
	out[n] = 0;
	return 1;
}

/* What was typed as a full address: https:// where no scheme was given, the
 * host in lower case, a path of at least "/". 0 and the reason in `why`
 * unless it is an http or https address with a host and no user name. */
static int url_normal(const char *in, char *out, size_t cap, const char **why)
{
	char host[256];
	const char *p, *rest;
	int n;

	while (isspace((unsigned char)*in))
		in++;
	if (!strncasecmp(in, "https://", 8)) {
		p = in + 8;
		n = snprintf(out, cap, "https://%s", p);
	} else if (!strncasecmp(in, "http://", 7)) {
		p = in + 7;
		n = snprintf(out, cap, "http://%s", p);
	} else if (strstr(in, "://")) {
		*why = "only http and https addresses can be web apps";
		return 0;
	} else {
		n = snprintf(out, cap, "https://%s", in);
	}
	if (n < 0 || (size_t)n + 2 > cap) {
		*why = "the address is too long";
		return 0;
	}
	while (n && isspace((unsigned char)out[n - 1]))
		out[--n] = 0;
	for (const char *c = out; *c; c++)
		if (!url_char((unsigned char)*c)) {
			*why = "the address holds a character an address "
			       "cannot; copy it from a browser's address bar";
			return 0;
		}
	p = strstr(out, "://") + 3;
	rest = p + strcspn(p, "/?#");
	if (memchr(p, '@', (size_t)(rest - p))) {
		*why = "the address holds a user name; leave it out and sign "
		       "in inside the web app";
		return 0;
	}
	if (!url_host(out, host, sizeof(host))) {
		*why = "the address names no site";
		return 0;
	}
	if (host[0] != '[')
		for (const char *c = host; *c; c++)
			if (!isalnum((unsigned char)*c) && *c != '-' &&
			    *c != '.') {
				*why = "the site's name is not a host name";
				return 0;
			}
	if (host[0] == '.' || host[0] == '-' ||
	    (!strchr(host, '.') && host[0] != '[' &&
	     strcmp(host, "localhost"))) {
		*why = "the site's name is not a host name";
		return 0;
	}
	/* Past the authority the URL is case-sensitive; the host is not, and
	 * one spelling is what finds a site already added. */
	for (char *c = out; c < out + (rest - out); c++)
		*c = (char)tolower((unsigned char)*c);
	if (!*rest)
		strcat(out, "/");
	else if (*rest != '/') {
		size_t at = (size_t)(rest - out);

		memmove(out + at + 1, out + at, strlen(out + at) + 1);
		out[at] = '/';
	}
	return 1;
}

/* `ref`, as written in a page or a manifest at `base`, as a full address
 * held to url_normal's rules. */
static int url_resolve(const char *base, const char *ref, char *out,
		       size_t cap)
{
	char raw[WA_URL_MAX * 2], stem[WA_URL_MAX];
	const char *why, *auth, *path;
	KbBuf t = { 0 };
	int n;

	while (isspace((unsigned char)*ref))
		ref++;
	/* A page may write a space in an address; a request may not. */
	for (const char *p = ref; *p; p++) {
		if (*p == ' ')
			kb_buf_str(&t, "%20");
		else if (*p != '\n' && *p != '\r' && *p != '\t')
			kb_buf_add(&t, p, 1);
	}
	kb_buf_add(&t, "", 1);
	auth = strstr(base, "://");
	if (!auth) {
		kb_buf_free(&t);
		return 0;
	}
	path = auth + 3 + strcspn(auth + 3, "/?#");
	if (strstr(t.p, "://") &&
	    (size_t)(strstr(t.p, "://") - t.p) < strcspn(t.p, "/?#")) {
		n = snprintf(raw, sizeof(raw), "%s", t.p);
	} else if (!strncmp(t.p, "//", 2)) {
		n = snprintf(raw, sizeof(raw), "%.*s:%s", (int)(auth - base),
			     base, t.p);
	} else if (t.p[strcspn(t.p, ":/?#")] == ':') {
		n = -1;		/* data:, blob:, javascript: */
	} else if (*t.p == '/') {
		n = snprintf(raw, sizeof(raw), "%.*s%s", (int)(path - base),
			     base, t.p);
	} else {
		size_t dir;

		snprintf(stem, sizeof(stem), "%s", base);
		stem[(size_t)(path - base) + strcspn(path, "?#")] = 0;
		dir = strlen(stem);
		while (dir > (size_t)(path - base) && stem[dir - 1] != '/')
			dir--;
		stem[dir] = 0;
		n = snprintf(raw, sizeof(raw), "%s%s%s", stem,
			     dir == (size_t)(path - base) ? "/" : "", t.p);
	}
	kb_buf_free(&t);
	return n > 0 && (size_t)n < sizeof(raw) &&
	       url_normal(raw, out, cap, &why);
}

/* ── the page ─────────────────────────────────────────────────────────── */

/* `s` of `n` bytes with the entities a title is written with replaced. */
static char *html_text(const char *s, size_t n)
{
	static const struct { const char *e, *c; } ENT[] = {
		{ "amp;", "&" }, { "lt;", "<" }, { "gt;", ">" },
		{ "quot;", "\"" }, { "apos;", "'" }, { "nbsp;", " " },
		{ "ndash;", "\xe2\x80\x93" }, { "mdash;", "\xe2\x80\x94" },
		{ "middot;", "\xc2\xb7" }, { "bull;", "\xe2\x80\xa2" },
		{ "reg;", "\xc2\xae" }, { "trade;", "\xe2\x84\xa2" },
	};
	KbBuf b = { 0 };

	for (size_t i = 0; i < n; i++) {
		if (s[i] != '&') {
			kb_buf_add(&b, s + i, 1);
			continue;
		}
		size_t left = n - i - 1;
		int hit = 0;

		for (size_t k = 0; k < sizeof(ENT) / sizeof(ENT[0]); k++) {
			size_t l = strlen(ENT[k].e);

			if (left >= l && !strncmp(s + i + 1, ENT[k].e, l)) {
				kb_buf_str(&b, ENT[k].c);
				i += l;
				hit = 1;
				break;
			}
		}
		if (hit)
			continue;
		if (left > 2 && s[i + 1] == '#') {
			int hex = s[i + 2] == 'x' || s[i + 2] == 'X';
			size_t k = i + 2 + (size_t)hex, first = k;
			unsigned cp = 0;

			while (k < n && k - first < 7 &&
			       (hex ? isxdigit((unsigned char)s[k])
				    : isdigit((unsigned char)s[k]))) {
				int c = tolower((unsigned char)s[k++]);

				cp = cp * (hex ? 16 : 10) +
				     (unsigned)(c > '9' ? c - 'a' + 10
							: c - '0');
			}
			if (k > first && k < n && s[k] == ';' && cp &&
			    cp <= 0x10ffff && (cp < 0xd800 || cp > 0xdfff)) {
				char u[4];
				int l;

				if (cp < 0x80) {
					u[0] = (char)cp;
					l = 1;
				} else if (cp < 0x800) {
					u[0] = (char)(0xc0 | cp >> 6);
					u[1] = (char)(0x80 | (cp & 63));
					l = 2;
				} else if (cp < 0x10000) {
					u[0] = (char)(0xe0 | cp >> 12);
					u[1] = (char)(0x80 | (cp >> 6 & 63));
					u[2] = (char)(0x80 | (cp & 63));
					l = 3;
				} else {
					u[0] = (char)(0xf0 | cp >> 18);
					u[1] = (char)(0x80 | (cp >> 12 & 63));
					u[2] = (char)(0x80 | (cp >> 6 & 63));
					u[3] = (char)(0x80 | (cp & 63));
					l = 4;
				}
				kb_buf_add(&b, u, (size_t)l);
				i = k;
				continue;
			}
		}
		kb_buf_add(&b, "&", 1);
	}
	kb_buf_add(&b, "", 1);
	return b.p;
}

/* The value of attribute `key` in the tag text [a, e), or NULL. */
static char *attr(const char *a, const char *e, const char *key)
{
	size_t klen = strlen(key);

	while (a < e) {
		const char *ks, *ke, *vs = NULL, *ve = NULL;

		while (a < e && (isspace((unsigned char)*a) || *a == '/'))
			a++;
		ks = a;
		while (a < e && !isspace((unsigned char)*a) && *a != '=' &&
		       *a != '/')
			a++;
		ke = a;
		while (a < e && isspace((unsigned char)*a))
			a++;
		if (a < e && *a == '=') {
			a++;
			while (a < e && isspace((unsigned char)*a))
				a++;
			if (a < e && (*a == '"' || *a == '\'')) {
				char q = *a++;

				vs = a;
				while (a < e && *a != q)
					a++;
				ve = a;
				if (a < e)
					a++;
			} else {
				vs = a;
				while (a < e && !isspace((unsigned char)*a))
					a++;
				ve = a;
			}
		}
		if (vs && (size_t)(ke - ks) == klen &&
		    !strncasecmp(ks, key, klen))
			return html_text(vs, (size_t)(ve - vs));
		if (ke == ks && !vs && a < e)
			a++;
	}
	return NULL;
}

/* 1 when the space-separated list `list` holds `word`. */
static int has_word(const char *list, const char *word)
{
	size_t l = strlen(word);

	while (list && *list) {
		size_t n;

		list += strspn(list, " \t\n");
		n = strcspn(list, " \t\n");
		if (n == l && !strncasecmp(list, word, l))
			return 1;
		list += n;
	}
	return 0;
}

#define WA_ICONS 32
typedef struct {
	char *url;
	int score;
} WaIcon;

typedef struct {
	char *title, *site, *app;	/* <title>, og:site_name, application-name */
	char *manifest;
	char *mname;			/* the manifest's name */
	char base[WA_URL_MAX];
	WaIcon icon[WA_ICONS];
	int nicon;
} WaPage;

static void page_free(WaPage *p)
{
	free(p->title);
	free(p->site);
	free(p->app);
	free(p->manifest);
	free(p->mname);
	for (int i = 0; i < p->nicon; i++)
		free(p->icon[i].url);
}

/* The largest edge a `sizes` list names; "any" is a drawing, which is best at
 * every size, and an unstated size is `def`. */
static int size_score(const char *sizes, int def)
{
	int best = 0;

	if (has_word(sizes, "any"))
		return 600;
	while (sizes && *sizes) {
		int w = atoi(sizes);

		if (w > best)
			best = w;
		sizes += strcspn(sizes, " \t\n");
		sizes += strspn(sizes, " \t\n");
	}
	if (!best)
		best = def;
	/* Past what any menu draws, larger is only a longer download. */
	return best > 512 ? 400 : best;
}

static void page_icon(WaPage *p, const char *base, const char *ref, int score)
{
	char url[WA_URL_MAX];

	if (p->nicon == WA_ICONS || !ref ||
	    !url_resolve(base, ref, url, sizeof(url)))
		return;
	p->icon[p->nicon].url = kb_strdup(url);
	p->icon[p->nicon++].score = score;
}

static void page_read(WaPage *p, const char *html, const char *url)
{
	const char *s = html;

	snprintf(p->base, sizeof(p->base), "%s", url);
	while ((s = strchr(s, '<'))) {
		const char *name = ++s, *e;
		size_t nl;

		if (!strncmp(s, "!--", 3)) {
			s = strstr(s, "-->");
			if (!s)
				return;
			continue;
		}
		nl = strcspn(name, " \t\r\n/>");
		/* A '>' inside a quoted attribute does not end the tag. */
		e = name + nl;
		for (char q = 0; *e && (q || *e != '>'); e++) {
			if (q) {
				if (*e == q)
					q = 0;
			} else if (*e == '"' || *e == '\'') {
				q = *e;
			}
		}
		if (!*e)
			return;
#define IS(t) (nl == sizeof(t) - 1 && !strncasecmp(name, t, nl))
		if (IS("title") && !p->title) {
			const char *end = strcasestr(e, "</title");

			/* Looked for once: a page of nothing but open titles
			 * would be searched to its end for each. */
			if (!end)
				return;
			p->title = html_text(e + 1, (size_t)(end - e - 1));
		} else if (IS("script") || IS("style") || IS("svg")) {
			char close[16];
			const char *end;

			snprintf(close, sizeof(close), "</%.*s", (int)nl, name);
			end = strcasestr(e, close);
			if (!end)
				return;
			s = end + 1;
			continue;
		} else if (IS("base")) {
			char *href = attr(name + nl, e, "href");
			char abs[WA_URL_MAX];

			if (href && url_resolve(url, href, abs, sizeof(abs)))
				snprintf(p->base, sizeof(p->base), "%s", abs);
			free(href);
		} else if (IS("meta")) {
			char *n = attr(name + nl, e, "name");
			char *o = attr(name + nl, e, "property");
			char *c = attr(name + nl, e, "content");

			if (c && n && !p->app &&
			    !strcasecmp(n, "application-name")) {
				p->app = c;
				c = NULL;
			} else if (c && o && !p->site &&
				   !strcasecmp(o, "og:site_name")) {
				p->site = c;
				c = NULL;
			}
			free(n);
			free(o);
			free(c);
		} else if (IS("link")) {
			char *rel = attr(name + nl, e, "rel");
			char *href = attr(name + nl, e, "href");
			char *sizes = attr(name + nl, e, "sizes");
			char *type = attr(name + nl, e, "type");

			if (rel && href && has_word(rel, "manifest") &&
			    !p->manifest)
				p->manifest = kb_strdup(href);
			else if (rel && href &&
				 (has_word(rel, "apple-touch-icon") ||
				  has_word(rel, "apple-touch-icon-precomposed")))
				page_icon(p, p->base, href,
					  size_score(sizes, 180));
			else if (rel && href && has_word(rel, "icon"))
				page_icon(p, p->base, href,
					  type && strstr(type, "svg")
						  ? 600
						  : size_score(sizes, 32));
			free(rel);
			free(href);
			free(sizes);
			free(type);
		}
#undef IS
		s = e;
	}
}

static void page_manifest(WaPage *p, const char *text, const char *url)
{
	KjNode *root = kj_parse(text);
	const KjNode *icons;
	const char *n;

	if (!root)
		return;
	n = kj_str(root, "short_name", NULL);
	if (!n || !*n)
		n = kj_str(root, "name", NULL);
	if (n && *n)
		p->mname = kb_strdup(n);
	icons = kj_get(root, "icons");
	for (const KjNode *i = icons && icons->type == KJ_ARR ? icons->child
							      : NULL;
	     i; i = i->next) {
		const char *src = kj_str(i, "src", NULL);
		const char *type = kj_str(i, "type", "");
		const char *purpose = kj_str(i, "purpose", "any");
		int score = strstr(type, "svg")
				    ? 600
				    : size_score(kj_str(i, "sizes", ""), 48);

		/* A maskable picture is drawn to be cropped to a phone's
		 * shape and a monochrome one to be tinted; whole, both look
		 * wrong, and are the last resort. */
		if (!has_word(purpose, "any"))
			score /= 16;
		page_icon(p, url, src, score + (score >= 128));
	}
	kj_free(root);
}

/* One request, into `out`. The address the last redirect led to goes in
 * `landed`. 0 when the bytes arrived. */
static int fetch(const char *url, const char *out, char *landed, size_t cap)
{
	KbArgv a = { 0 };
	char eff[WA_URL_MAX * 2] = "";
	const char *why;
	struct rlimit was, cap_to;
	int rc;

	kb_argv_add(&a, "curl");
	kb_argv_add(&a, "--silent");
	kb_argv_add(&a, "--location");
	kb_argv_add(&a, "--fail");
	kb_argv_add(&a, "--globoff");
	kb_argv_add(&a, "--compressed");
	kb_argv_add(&a, "--proto");
	kb_argv_add(&a, "=http,https");
	kb_argv_add(&a, "--proto-redir");
	kb_argv_add(&a, "=http,https");
	kb_argv_add(&a, "--max-redirs");
	kb_argv_add(&a, "8");
	kb_argv_add(&a, "--connect-timeout");
	kb_argv_add(&a, "10");
	kb_argv_add(&a, "--max-time");
	kb_argv_add(&a, "20");
	kb_argv_add(&a, "--max-filesize");
	kb_argv_add(&a, WA_FETCH_MAX);
	/* Some sites give a client they do not know a page with no icon. */
	kb_argv_add(&a, "--user-agent");
	kb_argv_add(&a, "Mozilla/5.0 (X11; Linux x86_64; rv:153.0) "
			"Gecko/20100101 Firefox/153.0");
	/* And some refuse a browser that does not send what a browser sends
	 * when an address is typed into it: WhatsApp answers 400 and Canva
	 * 403, and the web app would be added with a plain icon. */
	kb_argv_add(&a, "--header");
	kb_argv_add(&a, "Accept: text/html,application/xhtml+xml,"
			"application/xml;q=0.9,*/*;q=0.8");
	kb_argv_add(&a, "--header");
	kb_argv_add(&a, "Sec-Fetch-Dest: document");
	kb_argv_add(&a, "--header");
	kb_argv_add(&a, "Sec-Fetch-Mode: navigate");
	kb_argv_add(&a, "--header");
	kb_argv_add(&a, "Sec-Fetch-Site: none");
	kb_argv_add(&a, "--output");
	kb_argv_add(&a, out);
	kb_argv_add(&a, "--write-out");
	kb_argv_add(&a, "%{url_effective}");
	kb_argv_add(&a, url);
	kb_argv_end(&a);
	/* curl's own limit counts what arrives, before it is unpacked; the
	 * kernel's counts what is written, and curl inherits it. */
	getrlimit(RLIMIT_FSIZE, &was);
	cap_to = was;
	if (was.rlim_cur == RLIM_INFINITY || was.rlim_cur > WA_FILE_MAX)
		cap_to.rlim_cur = WA_FILE_MAX;
	setrlimit(RLIMIT_FSIZE, &cap_to);
	rc = kb_run_capture(&a, eff, sizeof(eff));
	setrlimit(RLIMIT_FSIZE, &was);
	if (rc != 0) {
		unlink(out);
		return rc;
	}
	if (landed && !url_normal(eff, landed, cap, &why))
		snprintf(landed, cap, "%s", url);
	return 0;
}

/* The extension of the picture at `path` by its first bytes, or NULL: what a
 * server calls a file is not what decides whether Plasma can draw it. */
static const char *image_ext(const char *path)
{
	unsigned char b[1024];
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	ssize_t n;

	if (fd < 0)
		return NULL;
	n = read(fd, b, sizeof(b) - 1);
	close(fd);
	if (n < 16)
		return NULL;
	b[n] = 0;
	if (!memcmp(b, "\x89PNG\r\n\x1a\n", 8))
		return "png";
	if (!memcmp(b, "\xff\xd8\xff", 3))
		return "jpg";
	if (!memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WEBP", 4))
		return "webp";
	if (!memcmp(b, "\0\0\1\0", 4) && (b[4] || b[5]))
		return "ico";
	if (memchr(b, 0, (size_t)n))
		return NULL;
	if (strstr((char *)b, "<svg") &&
	    b[strspn((char *)b, " \t\r\n\xef\xbb\xbf")] == '<' &&
	    !strcasestr((char *)b, "<html"))
		return "svg";
	return NULL;
}

/* ── the web apps on disk ─────────────────────────────────────────────── */

static char *apps_dir(void)
{
	return kdt_data_home("kdos/webapps");
}

static char *app_file(const char *id, const char *rest)
{
	char *dir = apps_dir(), *one = kb_path_join(dir, id);
	char *p = kb_path_join(one, rest);

	free(dir);
	free(one);
	return p;
}

static char *entry_path(const char *id)
{
	char rel[128];

	snprintf(rel, sizeof(rel), "applications/" WA_PREFIX "%s.desktop", id);
	return kdt_data_home(rel);
}

/* An id is a directory name, half of a file name and half of an application
 * id, so it is held to what all three take. */
static int id_ok(const char *id)
{
	size_t n = strlen(id);

	if (!n || n > WA_ID_MAX + 8 || id[0] == '-')
		return 0;
	for (; *id; id++)
		if (!islower((unsigned char)*id) &&
		    !isdigit((unsigned char)*id) && *id != '-')
			return 0;
	return 1;
}

static KjNode *app_read(const char *id)
{
	char *path = app_file(id, "app.json"), *text = kb_read_all(path, NULL);
	KjNode *n = text ? kj_parse(text) : NULL;

	free(path);
	free(text);
	if (n && !*kj_str(n, "url", "")) {
		kj_free(n);
		n = NULL;
	}
	return n;
}

/* The id of the web app that opens `url`, or 0. */
static int find_url(const char *url, char *out, size_t cap)
{
	char *dir = apps_dir(), **v = kb_listdir(dir, NULL);
	int hit = 0;

	for (char **p = v; p && *p && !hit; p++) {
		KjNode *n = id_ok(*p) ? app_read(*p) : NULL;

		if (n && !strcmp(kj_str(n, "url", ""), url)) {
			snprintf(out, cap, "%s", *p);
			hit = 1;
		}
		kj_free(n);
	}
	kb_strv_free(v);
	free(dir);
	return hit;
}

/* An id for `url` nothing else has: the host with `www.` off and every other
 * character a hyphen, then -2, -3 and on. */
static void new_id(const char *url, char *out, size_t cap)
{
	char host[256] = "", stem[WA_ID_MAX + 1];
	const char *h = host;
	size_t n = 0;

	if (url_host(url, host, sizeof(host)) && !strncmp(h, "www.", 4) &&
	    strchr(h + 4, '.'))
		h += 4;
	for (; *h && n < WA_ID_MAX; h++) {
		if (isalnum((unsigned char)*h))
			stem[n++] = *h;
		else if (n && stem[n - 1] != '-')
			stem[n++] = '-';
	}
	while (n && stem[n - 1] == '-')
		n--;
	stem[n] = 0;
	if (!n)
		strcpy(stem, "site");
	for (int i = 1;; i++) {
		char *dir, *ent;
		int taken;

		if (i == 1)
			snprintf(out, cap, "%s", stem);
		else
			snprintf(out, cap, "%s-%d", stem, i);
		dir = app_file(out, "");
		ent = entry_path(out);
		taken = kb_path_exists(dir) || kb_path_exists(ent);
		free(dir);
		free(ent);
		if (!taken)
			return;
	}
}

/* ── the sites KDOS suggests ──────────────────────────────────────────── */

typedef struct {
	char *f[4];	/* name, address, category, summary */
} WaKnown;

/* kdos/webapps.tsv along $XDG_DATA_DIRS; how many rows. */
static int known_read(WaKnown **out, char **text)
{
	char *path = kdt_data_find("kdos/webapps.tsv");
	int n = 0, cap = 0;

	*out = NULL;
	*text = path ? kb_read_all(path, NULL) : NULL;
	free(path);
	for (char *line = *text; line && *line;) {
		char *nl = strchr(line, '\n'), *p = line;
		WaKnown k = { { 0 } };
		int i;

		if (nl)
			*nl = 0;
		if (*line && *line != '#') {
			for (i = 0; i < 4 && p; i++) {
				char *tab = strchr(p, '\t');

				k.f[i] = p;
				if (tab)
					*tab++ = 0;
				p = tab;
			}
			if (i == 4) {
				if (n == cap)
					*out = kb_realloc(*out,
						(size_t)(cap = cap * 2 + 16) *
							sizeof(WaKnown));
				(*out)[n++] = k;
			}
		}
		line = nl ? nl + 1 : NULL;
	}
	return n;
}

static int cmd_known(int json)
{
	WaKnown *k;
	char *text;
	int n = known_read(&k, &text), shown = 0;
	KbBuf b = { 0 };

	if (json)
		kb_buf_str(&b, "{\"version\":1,\"sites\":[");
	for (int i = 0; i < n; i++) {
		char id[WA_ID_MAX + 16] = "", url[WA_URL_MAX];
		const char *why;

		if (!url_normal(k[i].f[1], url, sizeof(url), &why))
			continue;
		find_url(url, id, sizeof(id));
		if (!json) {
			printf("%-22s %-40s %s%s\n", k[i].f[0], url, k[i].f[3],
			       *id ? " [added]" : "");
			continue;
		}
		kb_buf_str(&b, shown++ ? "," : "");
		kb_buf_str(&b, "{\"name\":");
		kb_json_str(&b, k[i].f[0]);
		kb_buf_str(&b, ",\"url\":");
		kb_json_str(&b, url);
		kb_buf_str(&b, ",\"category\":");
		kb_json_str(&b, k[i].f[2]);
		kb_buf_str(&b, ",\"summary\":");
		kb_json_str(&b, k[i].f[3]);
		kb_buf_str(&b, ",\"id\":");
		kb_json_str(&b, id);
		kb_buf_str(&b, "}");
	}
	if (json) {
		kb_buf_str(&b, "]}\n");
		fputs(b.p, stdout);
	}
	kb_buf_free(&b);
	free(k);
	free(text);
	return 0;
}

static int cmd_list(int json)
{
	char *dir = apps_dir(), **v = kb_listdir(dir, NULL);
	KbBuf b = { 0 };
	int n = 0;

	if (json)
		kb_buf_str(&b, "{\"version\":1,\"apps\":[");
	for (char **p = v; p && *p; p++) {
		KjNode *a = id_ok(*p) ? app_read(*p) : NULL;

		if (!a)
			continue;
		if (json) {
			char *ent = entry_path(*p);
			const char *icon = kj_str(a, "icon", "");
			char *ip = *icon ? app_file(*p, icon) : kb_strdup("");

			kb_buf_str(&b, n ? "," : "");
			kb_buf_str(&b, "{\"id\":");
			kb_json_str(&b, *p);
			kb_buf_str(&b, ",\"name\":");
			kb_json_str(&b, kj_str(a, "name", *p));
			kb_buf_str(&b, ",\"url\":");
			kb_json_str(&b, kj_str(a, "url", ""));
			kb_buf_str(&b, ",\"icon\":");
			kb_json_str(&b, ip);
			kb_buf_str(&b, ",\"desktop\":");
			kb_json_str(&b, ent);
			kb_buf_str(&b, "}");
			free(ent);
			free(ip);
		} else {
			printf("%-24s %-28s %s\n", *p, kj_str(a, "name", *p),
			       kj_str(a, "url", ""));
		}
		n++;
		kj_free(a);
	}
	if (json) {
		kb_buf_str(&b, "]}\n");
		fputs(b.p, stdout);
	} else if (!n) {
		/* Not on standard output, where each line is a web app. */
		fprintf(stderr, "no web apps — add one with: kdos webapp add "
				"ADDRESS\n");
	}
	kb_buf_free(&b);
	kb_strv_free(v);
	free(dir);
	return 0;
}

/* ── adding ───────────────────────────────────────────────────────────── */

static int uuid4(char out[37])
{
	unsigned char r[16];

	if (getrandom(r, sizeof(r), 0) != (ssize_t)sizeof(r))
		return -1;
	r[6] = (unsigned char)((r[6] & 0x0f) | 0x40);
	r[8] = (unsigned char)((r[8] & 0x3f) | 0x80);
	snprintf(out, 37,
		 "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-"
		 "%02x%02x%02x%02x%02x%02x",
		 r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9],
		 r[10], r[11], r[12], r[13], r[14], r[15]);
	return 0;
}

/* The profile Firefox opens the site in. */
static int write_profile(const char *dir, const char *id, const char *uuid,
			 const char *name, const char *url, const char *landed)
{
	/* The first line is the feature; the rest keep a browser's own first
	 * run and session restore out of an application's window. */
	static const char USER_JS[] =
		"user_pref(\"browser.taskbarTabs.enabled\", true);\n"
		"user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
		"user_pref(\"browser.aboutwelcome.enabled\", false);\n"
		"user_pref(\"browser.startup.page\", 0);\n"
		"user_pref(\"browser.sessionstore.resume_from_crash\", false);\n"
		"user_pref(\"browser.sessionstore.max_resumed_crashes\", 0);\n";
	char *prof = kb_path_join(dir, "profile");
	char *tt = kb_path_join(prof, "taskbartabs");
	char *js = kb_path_join(prof, "user.js");
	char *reg = kb_path_join(tt, "taskbartabs.json");
	char host[256] = "", other[256] = "";
	KbBuf b = { 0 };
	int rc = -1;

	url_host(url, host, sizeof(host));
	url_host(landed, other, sizeof(other));
	kb_buf_str(&b, "{\"version\":1,\"taskbarTabs\":[{\"id\":");
	kb_json_str(&b, uuid);
	kb_buf_str(&b, ",\"scopes\":[{\"hostname\":");
	kb_json_str(&b, host);
	kb_buf_str(&b, "}");
	/* An address that forwards to another site opens there, and that site
	 * is then the application's own ground too. */
	if (*other && strcmp(host, other)) {
		kb_buf_str(&b, ",{\"hostname\":");
		kb_json_str(&b, other);
		kb_buf_str(&b, "}");
	}
	kb_buf_str(&b, "],\"userContextId\":0,\"startUrl\":");
	kb_json_str(&b, url);
	kb_buf_str(&b, ",\"name\":");
	kb_json_str(&b, name);
	kb_buf_str(&b, ",\"shortcutRelativePath\":\"" WA_PREFIX);
	kb_buf_str(&b, id);
	kb_buf_str(&b, ".desktop\"}]}\n");
	if (mkdir(prof, 0700) == 0 && mkdir(tt, 0700) == 0 &&
	    kb_write_file_atomic(js, USER_JS) == 0 &&
	    kb_write_file_atomic(reg, b.p) == 0)
		rc = 0;
	kb_buf_free(&b);
	free(prof);
	free(tt);
	free(js);
	free(reg);
	return rc;
}

/* The string rule of the desktop entry specification: a backslash is
 * written twice. clean_name has taken every control character out. */
static void entry_str(KbBuf *b, const char *s)
{
	for (; *s; s++) {
		if (*s == '\\')
			kb_buf_str(b, "\\\\");
		else
			kb_buf_add(b, s, 1);
	}
}

static int exec_arg(KbBuf *b, const char *s)
{
	char q[WA_URL_MAX * 4 + 8];
	KbBuf pct = { 0 };
	int rc;

	/* `%` begins a field code in Exec=, and an address is full of them. */
	for (; *s; s++)
		kb_buf_str(&pct, *s == '%' ? "%%" : (char[2]){ *s, 0 });
	kb_buf_add(&pct, "", 1);
	rc = kxdg_exec_quote(pct.p, q, sizeof(q));
	kb_buf_free(&pct);
	if (rc == 0)
		kb_buf_str(b, q);
	return rc;
}

static int write_entry(const char *id, const char *uuid, const char *name,
		       const char *url, const char *icon, const char *category)
{
	char *path = entry_path(id), *prof = app_file(id, "profile");
	char *pic = *icon ? app_file(id, icon) : kb_strdup("applications-internet");
	KbBuf b = { 0 };
	int rc = -1;

	kb_buf_str(&b, "[Desktop Entry]\nType=Application\nName=");
	entry_str(&b, name);
	kb_buf_str(&b, "\nGenericName=Web App\nComment=");
	entry_str(&b, url);
	kb_buf_str(&b, "\nTryExec=" WA_BROWSER "\nExec=" WA_BROWSER
		       " --profile ");
	if (exec_arg(&b, prof) != 0)
		goto out;
	kb_buf_str(&b, " -taskbar-tab ");
	kb_buf_str(&b, uuid);
	kb_buf_str(&b, " -new-window ");
	if (exec_arg(&b, url) != 0)
		goto out;
	kb_buf_str(&b, " -container 0\nIcon=");
	entry_str(&b, pic);
	kb_buf_str(&b, "\nTerminal=false\nStartupNotify=true\n"
		       "StartupWMClass=" WA_PREFIX);
	kb_buf_str(&b, id);
	kb_buf_printf(&b, "\nCategories=%s;\nX-KDOS-WebApp=%s\n", category, id);
	kdt_mkparent(path);
	rc = kb_write_file_atomic(path, b.p);
out:
	kb_buf_free(&b);
	free(path);
	free(prof);
	free(pic);
	return rc;
}

/* The categories a web app may be filed under: main categories of the menu
 * specification, so the entry never lands in Lost & Found. */
static const char *category_ok(const char *c)
{
	static const char *CATS[] = {
		"Network", "Office", "AudioVideo", "Graphics", "Education",
		"Development", "Game", "Utility", "Science", NULL
	};

	for (int i = 0; CATS[i]; i++)
		if (!strcasecmp(c, CATS[i]))
			return CATS[i];
	return NULL;
}

/* 1 when `at` is another site than `url`: neither host is the other's, or
 * part of the other's, `www.` aside. */
static int elsewhere(const char *url, const char *at)
{
	char a[256] = "", b[256] = "";
	const char *x = a, *y = b;
	size_t lx, ly;

	if (!url_host(url, a, sizeof(a)) || !url_host(at, b, sizeof(b)))
		return 0;
	if (!strncmp(x, "www.", 4))
		x += 4;
	if (!strncmp(y, "www.", 4))
		y += 4;
	lx = strlen(x);
	ly = strlen(y);
	if (lx < ly) {
		const char *t = x;
		size_t l = lx;

		x = y;
		lx = ly;
		y = t;
		ly = l;
	}
	return strcmp(x + lx - ly, y) != 0 ||
	       (lx > ly && x[lx - ly - 1] != '.');
}

/* 1 when `at` is where `url` lives now and not a page it was sent to: the
 * same path on the other host, and no address in the query to come back to,
 * which is what a sign-in page is given. */
static int moved(const char *url, const char *at)
{
	const char *p = strstr(url, "://"), *q = strstr(at, "://"), *more;
	size_t n;

	if (!p || !q)
		return 0;
	p += 3 + strcspn(p + 3, "/?#");
	q += 3 + strcspn(q + 3, "/?#");
	n = strcspn(p, "?#");
	if (n != strcspn(q, "?#") || strncmp(p, q, n))
		return 0;
	more = q + n;
	return !strstr(more, "://") && !strcasestr(more, "%3a%2f%2f");
}

/* The page, its manifest and its best picture into `dir`: `page` is filled
 * with what they say, `landed` with where the address led and `icon` with
 * the picture's file name, empty when there was none. */
static int look(const char *dir, const char *url, int want_icon, WaPage *page,
		char *landed, size_t cap, char *icon, size_t icap)
{
	char *tmp = kb_path_join(dir, "fetch"), *text;
	char at[WA_URL_MAX], ref[WA_URL_MAX];
	int rc = fetch(url, tmp, landed, cap);

	if (rc != 0)
		goto out;
	/* A site that wants a login first sends on to the page of whoever
	 * keeps the accounts, whose picture is the same for Gmail, Docs and
	 * Drive. The site's own comes before anything that page names. Where
	 * the site itself moved, the new page's pictures are its own, and the
	 * old address often keeps only a small old one. */
	if (elsewhere(url, landed) && !moved(url, landed))
		page_icon(page, url, "/favicon.ico", 1000);
	text = kb_read_all(tmp, NULL);
	if (text)
		page_read(page, text, landed);
	free(text);
	unlink(tmp);
	if (page->manifest &&
	    url_resolve(page->base, page->manifest, ref, sizeof(ref)) &&
	    fetch(ref, tmp, at, sizeof(at)) == 0) {
		text = kb_read_all(tmp, NULL);
		if (text)
			page_manifest(page, text, at);
		free(text);
		unlink(tmp);
	}
	if (!want_icon)
		goto out;
	page_icon(page, landed, "/favicon.ico", 1);
	/* Best first, and at most six requests: a page that lists a picture
	 * for every phone ever made is not asked for all of them. */
	for (int tries = 0; tries < 6; tries++) {
		const char *ext;
		int best = -1;

		for (int i = 0; i < page->nicon; i++)
			if (page->icon[i].score > 0 &&
			    (best < 0 ||
			     page->icon[i].score > page->icon[best].score))
				best = i;
		if (best < 0)
			break;
		page->icon[best].score = 0;
		if (fetch(page->icon[best].url, tmp, NULL, 0) != 0)
			continue;
		ext = image_ext(tmp);
		if (ext) {
			char *to;

			snprintf(icon, icap, "icon.%s", ext);
			to = kb_path_join(dir, icon);
			if (rename(tmp, to) != 0)
				icon[0] = 0;
			free(to);
			break;
		}
		unlink(tmp);
	}
out:
	unlink(tmp);
	free(tmp);
	return rc;
}

/* KService's cache, rebuilt so that the Start menu has the entry before this
 * returns and the Task Manager finds it by the window's application id: a
 * window it cannot place goes under Firefox's own button. Outside a KDE
 * session there is no cache to keep. */
static void rebuild_sycoca(void)
{
	KbArgv a = {0};

	if (!kb_have_prog("kbuildsycoca6"))
		return;
	kb_argv_add(&a, "kbuildsycoca6");
	kb_argv_end(&a);
	kb_run(&a);
}

static int cmd_add(int argc, char **argv)
{
	const char *name = NULL, *pic = NULL, *cat = NULL, *what = NULL;
	const char *why = "";
	char url[WA_URL_MAX], landed[WA_URL_MAX], id[WA_ID_MAX + 16];
	char label[WA_NAME_MAX + 1] = "", icon[16] = "", uuid[37];
	char *dir = NULL, *work = NULL, *final = NULL, *json = NULL;
	WaPage page = { 0 };
	KbBuf b = { 0 };
	int online = 1, rc = 1, made = 0;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--no-fetch"))
			online = 0;
		else if (i + 1 < argc && !strcmp(argv[i], "--name"))
			name = argv[++i];
		else if (i + 1 < argc && !strcmp(argv[i], "--icon"))
			pic = argv[++i];
		else if (i + 1 < argc && !strcmp(argv[i], "--category"))
			cat = argv[++i];
		else if (argv[i][0] == '-' || what)
			return usage();
		else
			what = argv[i];
	}
	if (!what)
		return usage();

	WaKnown *known;
	char *ktext;
	int nk = known_read(&known, &ktext);

	/* A suggested site by its name, or one of them by its address: either
	 * way its name and its place in the menu are already chosen. */
	snprintf(url, sizeof(url), "%s", what);
	for (int i = 0; i < nk; i++) {
		char one[WA_URL_MAX], mine[WA_URL_MAX];
		int same = !strcasecmp(what, known[i].f[0]);

		if (!same && url_normal(known[i].f[1], one, sizeof(one), &why) &&
		    url_normal(what, mine, sizeof(mine), &why))
			same = !strcmp(one, mine);
		if (!same)
			continue;
		snprintf(url, sizeof(url), "%s", known[i].f[1]);
		clean_name(known[i].f[0], label, sizeof(label));
		if (!cat)
			cat = known[i].f[2];
		break;
	}
	{
		char full[WA_URL_MAX];

		if (!url_normal(url, full, sizeof(full), &why)) {
			fprintf(stderr, "kdos webapp: %s: %s\n", what, why);
			rc = 2;
			goto out;
		}
		snprintf(url, sizeof(url), "%s", full);
	}
	cat = category_ok(cat ? cat : "Network");
	if (!cat) {
		fprintf(stderr, "kdos webapp: the category is one of Network, "
				"Office, AudioVideo, Graphics, Education, "
				"Development, Game, Utility, Science\n");
		rc = 2;
		goto out;
	}
	if (name && !clean_name(name, label, sizeof(label))) {
		fprintf(stderr, "kdos webapp: the name has nothing a menu "
				"can show\n");
		rc = 2;
		goto out;
	}
	if (find_url(url, id, sizeof(id))) {
		fprintf(stderr, "kdos webapp: %s is already a web app: %s\n",
			url, id);
		goto out;
	}
	if (!kb_have_prog(WA_BROWSER)) {
		fprintf(stderr, "kdos webapp: a web app opens in Firefox, "
				"which is not installed: sudo kdos update "
				"install " WA_BROWSER "\n");
		goto out;
	}

	dir = apps_dir();
	work = kb_path_join(dir, ".new-XXXXXX");
	if (kb_mkdir_p(dir) != 0 || !mkdtemp(work)) {
		fprintf(stderr, "kdos webapp: %s: %s\n", dir, strerror(errno));
		goto out;
	}
	made = 1;
	snprintf(landed, sizeof(landed), "%s", url);
	if (pic) {
		const char *ext = image_ext(pic);
		char *to;

		if (!ext) {
			fprintf(stderr, "kdos webapp: %s is not a PNG, SVG, "
					"JPEG, WebP or ICO picture\n", pic);
			goto out;
		}
		snprintf(icon, sizeof(icon), "icon.%s", ext);
		to = kb_path_join(work, icon);
		if (kb_copy_file(pic, to) != 0) {
			fprintf(stderr, "kdos webapp: cannot copy %s\n", pic);
			free(to);
			goto out;
		}
		free(to);
	}
	if (online && look(work, url, !pic, &page, landed, sizeof(landed),
			   pic ? (char[16]){ 0 } : icon, sizeof(icon)) != 0)
		fprintf(stderr, "kdos webapp: %s could not be read; it is added "
				"with a plain icon and opens once it "
				"does\n", url);
	if (!*label) {
		const char *from[] = { page.mname, page.app, page.site,
				       page.title };

		for (int i = 0; i < 4 && !*label; i++)
			if (from[i])
				clean_name(from[i], label, sizeof(label));
		if (!*label) {
			char host[256] = "";

			url_host(url, host, sizeof(host));
			clean_name(!strncmp(host, "www.", 4) ? host + 4 : host,
				   label, sizeof(label));
		}
	}
	new_id(url, id, sizeof(id));
	kb_buf_str(&b, "{\"version\":1,\"id\":");
	kb_json_str(&b, id);
	kb_buf_str(&b, ",\"name\":");
	kb_json_str(&b, label);
	kb_buf_str(&b, ",\"url\":");
	kb_json_str(&b, url);
	kb_buf_str(&b, ",\"icon\":");
	kb_json_str(&b, icon);
	kb_buf_str(&b, "}\n");
	json = kb_path_join(work, "app.json");
	final = kb_path_join(dir, id);
	if (uuid4(uuid) != 0 ||
	    write_profile(work, id, uuid, label, url, landed) != 0 ||
	    kb_write_file_atomic(json, b.p) != 0 || rename(work, final) != 0) {
		fprintf(stderr, "kdos webapp: cannot write %s: %s\n", final,
			strerror(errno));
		goto out;
	}
	made = 0;
	/* The entry last: a menu row exists only for a web app that is
	 * complete behind it. */
	if (write_entry(id, uuid, label, url, icon, cat) != 0) {
		fprintf(stderr, "kdos webapp: cannot write the menu entry\n");
		kb_rmtree(final);
		goto out;
	}
	rebuild_sycoca();
	printf("%s\n", id);
	fprintf(stderr, "%s is in the menu\n", label);
	rc = 0;
out:
	if (made)
		kb_rmtree(work);
	page_free(&page);
	kb_buf_free(&b);
	free(known);
	free(ktext);
	free(dir);
	free(work);
	free(final);
	free(json);
	return rc;
}

/* ── removing ─────────────────────────────────────────────────────────── */

/* 1 while Firefox has the profile open: it holds a write lock on
 * .parentlock for as long as it runs, and a file left behind by a crash
 * holds none. */
static int in_use(const char *id)
{
	char *path = app_file(id, "profile/.parentlock");
	struct flock fl = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	int fd = open(path, O_RDWR | O_CLOEXEC | O_NOFOLLOW), held = 0;

	free(path);
	if (fd < 0)
		return 0;
	if (fcntl(fd, F_GETLK, &fl) == 0)
		held = fl.l_type != F_UNLCK;
	close(fd);
	return held;
}

static int cmd_remove(const char *id)
{
	char *dir, *ent;
	int rc = 0;

	if (!id_ok(id)) {
		fprintf(stderr, "kdos webapp: %s is not a web app's id; "
				"`kdos webapp list` prints them\n", id);
		return 2;
	}
	dir = app_file(id, "");
	ent = entry_path(id);
	dir[strlen(dir) - 1] = dir[strlen(dir) - 1] == '/'
				       ? 0 : dir[strlen(dir) - 1];
	if (!kb_path_exists(dir) && !kb_path_exists(ent)) {
		fprintf(stderr, "kdos webapp: there is no web app %s\n", id);
		rc = 1;
	} else if (in_use(id)) {
		KjNode *a = app_read(id);

		fprintf(stderr, "kdos webapp: %s is open; close its window "
				"and remove it again\n",
			a ? kj_str(a, "name", id) : id);
		if (a)
			kj_free(a);
		rc = 1;
	} else {
		if (unlink(ent) != 0 && errno != ENOENT)
			rc = 1;
		if (kb_rmtree(dir) != 0)
			rc = 1;
		rebuild_sycoca();
		if (rc)
			fprintf(stderr, "kdos webapp: %s could not be removed "
					"whole\n", dir);
		else
			fprintf(stderr, "%s is removed, with its logins and "
					"its data\n", id);
	}
	free(dir);
	free(ent);
	return rc;
}

int kdt_webapp(int argc, char **argv)
{
	const char *verb = argc && argv[0][0] != '-' ? argv[0] : "list";
	int at = argc && argv[0][0] != '-' ? 1 : 0, json = 0;

	if (!strcmp(verb, "add"))
		return cmd_add(argc - 1, argv + 1);
	if (!strcmp(verb, "remove"))
		return argc == 2 ? cmd_remove(argv[1]) : usage();
	for (int i = at; i < argc; i++) {
		if (strcmp(argv[i], "--json"))
			return usage();
		json = 1;
	}
	if (!strcmp(verb, "list"))
		return cmd_list(json);
	if (!strcmp(verb, "known"))
		return cmd_known(json);
	return usage();
}
