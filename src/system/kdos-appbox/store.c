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
 * The store: an application is built here, on this machine, out of the
 * catalogue.
 *
 * A CHAIN IS BUILT BOTTOM-UP AS A STACK OF IMAGES, one per catalogue row,
 * each `FROM` the one below. That is what makes a second GTK application one
 * apt pass instead of three: the base and the runtime are already images and
 * podman skips them. Flattening a chain into one Containerfile per application
 * would rebuild and restore every shared layer per application.
 *
 * AN IMAGE IS CURRENT ONLY WHILE ITS `io.kdos.row` LABEL IS ITS ROW'S DIGEST
 * (store_chain_digests), the hash of the Containerfile the catalogue writes
 * for the row today over the row below. Existence is not enough: a release
 * whose catalogue moves a row — another base image, snapshot or package —
 * leaves the image of that name out of date. An install and an update both
 * build from the first out-of-date row up (first_stale); a check on existence
 * alone would put a new application on the old chain, listed as needing an
 * update the moment it is installed. Each image a build replaced is then
 * offered to `podman rmi`, which keeps what a box still uses
 * (drop_replaced).
 *
 * THE CONTAINERFILE IS GENERATED, NEVER TEMPLATED FROM A FILE. It is the one
 * thing here that is pure, which is why it is the seam --selftest drives:
 * podman is not available where the tests run and never will be.
 *
 * PROGRESS IS ONE FLUSHED LINE PER STEP, so a surface reading this process's
 * stdout shows it without parsing podman. The child is a DIRECT child of the
 * surface and never a supervised one: a supervised service's output goes to
 * syslog and /run/kdos-svc.<name>.log, never to whoever started it, so a
 * surface would read nothing.
 *
 * NOTHING ROLLS BACK. Six applications where the fourth fails leaves five
 * installed and names the fourth: an installed application is not damaged by a
 * later one failing, and unwinding throws away twenty minutes of apt.
 */

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "kdos-appbox.h"

/* ── the snapshot ──────────────────────────────────────────────────────── */

/*
 * The image the catalogue's `base` row builds FROM: its `image` row when it
 * has one, which is how the shipped catalogue pins a dated Debian tag, and
 * STORE_BASE_IMAGE otherwise.
 */
static const char *store_base_image(void)
{
	const CatPack *b = cat_find("base");

	return b && b->image[0] ? b->image : STORE_BASE_IMAGE;
}

/*
 * `snapshot = auto` TAKES THE DATE FROM THE BASE IMAGE ITSELF. Debian's
 * official images record the snapshot they were built from as a comment in
 * their own sources file, so the packages installed on top cannot disagree
 * with the rootfs under them. The shipped catalogue names the date outright
 * beside a base image of the same date, and asks podman nothing.
 *
 * A RESOLUTION THAT FAILS IS `off` AND SAYS SO. An unpinned build still
 * produces a working application, so refusing to install because a comment
 * moved would be worse — but it stops being reproducible, and an unpinned
 * Containerfile is indistinguishable from a pinned one once it is written.
 * The warning is the only thing that tells the two apart.
 */
const char *store_snapshot(void)
{
	static char snap[64];
	const char *conf = cat_snapshot();
	KbArgv a = {0};
	char buf[4096] = "";

	if (snap[0])
		return snap;
	if (strcmp(conf, "auto")) {
		kb_strlcpy(snap, conf, sizeof(snap));
		return snap;
	}
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "run");
	kb_argv_add(&a, "--rm");
	kb_argv_add(&a, store_base_image());
	kb_argv_add(&a, "sed");
	kb_argv_add(&a, "-n");
	kb_argv_add(&a, "s|^# *https\\?://snapshot.debian.org/archive/debian/"
			"\\([0-9TZ]*\\)$|\\1|p");
	kb_argv_add(&a, "/etc/apt/sources.list.d/debian.sources");
	kb_argv_end(&a);
	if (kb_run_capture(&a, buf, sizeof(buf)) == 0) {
		char *nl = strchr(buf, '\n');
		if (nl)
			*nl = 0;
		if (buf[0])
			kb_strlcpy(snap, buf, sizeof(snap));
	}
	if (!snap[0]) {
		kb_warn("could not read the snapshot date out of %s — building "
			"against the live archive, which is not reproducible",
			store_base_image());
		kb_strlcpy(snap, "off", sizeof(snap));
	}
	return snap;
}

/* ── the Containerfile ─────────────────────────────────────────────────── */

/* Append to `out` and say whether it still fits. Truncation here is a failure,
 * never a cosmetic one: half a Containerfile builds an image missing whatever
 * the tail would have installed. */
static int addf(char *out, size_t n, const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));

static int addf(char *out, size_t n, const char *fmt, ...)
{
	size_t used = strlen(out);
	va_list ap;
	int w;

	va_start(ap, fmt);
	w = vsnprintf(out + used, n - used, fmt, ap);
	va_end(ap);
	return w >= 0 && (size_t)w < n - used;
}

/*
 * WHICH PROGRAMS RUN ON A BROWSER ENGINE, measured in the image as it is
 * built, because a store box's launchers are written from its desktop entries
 * alone and an Exec line does not say. A directory holding Chromium's setuid
 * helper, under the name Chromium, Edge or Opera gives it (`chrome-sandbox`,
 * `msedge-sandbox`, `opera_sandbox`), is a Chromium build; one also holding
 * `resources/app.asar` or `resources/app` (or holding the archive alone) is
 * an Electron application. Every executable in such a directory or its
 * `bin/`, and every /usr/bin entry that resolves into it, is written to
 * STORE_ENGINES as `chromium <name>` or
 * `electron <name>`, which is the form the launcher generator matches an
 * Exec's program against. An image with no engine gets an empty file.
 */
static const char store_engine_scan[] =
	"mkdir -p " STORE_ENGINES_DIR " && find /opt /usr/lib /usr/share "
	"-maxdepth 4 \\( -name chrome-sandbox -o -name msedge-sandbox -o "
	"-name opera_sandbox -o -name app.asar \\) -type f "
	"2>/dev/null | while IFS= read -r s; do d=${s%/*}; k=chromium; "
	"case $s in */resources/app.asar) d=${d%/resources} ;; esac; "
	"{ [ -e \"$d/resources/app.asar\" ] || [ -d \"$d/resources/app\" ]; } "
	"&& k=electron; for f in \"$d\"/* \"$d\"/bin/* /usr/bin/*; do "
	"[ -f \"$f\" ] && [ -x \"$f\" ] || continue; "
	"case $(readlink -f \"$f\") in \"$d\"/*) echo \"$k ${f##*/}\" ;; esac; "
	"done; done | sort -u > " STORE_ENGINES;

/* ── the publisher's download (`deb`, `repo`, `bin`, `entry`) ────────── */

/*
 * EVERY CATALOGUE WORD THAT REACHES A RUN LINE IS CHECKED, character by
 * character, before it is written. URLs, names and paths land inside single
 * quotes, a template inside double quotes, and a launcher's program in a
 * script a shell reads at every start; a quote, a `$` or a backslash in any
 * of them is a Containerfile that runs something nobody wrote, so the row
 * gets no Containerfile at all, which the install reports by name.
 */
static int only(const char *s, const char *allow)
{
	if (!s || !*s)
		return 0;
	for (; *s; s++)
		if (!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') ||
		      (*s >= '0' && *s <= '9') || strchr(allow, *s)))
			return 0;
	return 1;
}

#define URL_CHARS ":/._-?=&%+~,@"

static int url_ok(const char *u)
{
	return !strncmp(u, "https://", 8) && only(u, URL_CHARS);
}

/* A file-name tail as a grep pattern anchored at the URL's closing quote, its
 * dots literal. */
static int tail_regex(const char *pat, char *re, size_t n)
{
	size_t o = 0;

	if (!only(pat, "._+-"))
		return -1;
	for (const char *c = pat; *c; c++) {
		if (o + 3 > n)
			return -1;
		if (*c == '.')
			re[o++] = '\\';
		re[o++] = *c;
	}
	re[o] = 0;
	return 0;
}

/*
 * A GitHub asset template as the shell reads it: `{tag}` is "${t}",
 * `{version}` "${v}", and every other character a letter, a digit or one of
 * `. _ + -`. -1 on anything else.
 */
static int asset_tmpl(const char *tmpl, char *out, size_t n)
{
	size_t o = 0;

	if (!*tmpl)
		return -1;
	for (const char *c = tmpl; *c;) {
		const char *put;
		size_t pl;

		if (!strncmp(c, "{tag}", 5)) {
			put = "${t}";
			c += 5;
		} else if (!strncmp(c, "{version}", 9)) {
			put = "${v}";
			c += 9;
		} else if (only((char[]){ *c, 0 }, "._+-")) {
			if (o + 1 >= n)
				return -1;
			out[o++] = *c++;
			continue;
		} else {
			return -1;
		}
		pl = strlen(put);
		if (o + pl >= n)
			return -1;
		memcpy(out + o, put, pl);
		o += pl;
	}
	out[o] = 0;
	return 0;
}

/* A `deb github` row's template: an asset template that ends in `.deb`,
 * because whatever is fetched is handed to apt as a package. */
static int deb_asset(const char *tmpl, char *out, size_t n)
{
	size_t l = strlen(tmpl);

	if (l < 5 || strcmp(tmpl + l - 4, ".deb"))
		return -1;
	return asset_tmpl(tmpl, out, n);
}

/*
 * A GITHUB RELEASE, for a `deb github` and a `bin <format> github` row alike:
 * sets `u` to the asset's download URL.
 *
 * NO API CALL. GitHub's REST API answers 60 unauthenticated requests an hour
 * per address, which a campus, a household behind one NAT or a second install
 * in the hour exhausts. The tag comes from the `releases/latest` redirect
 * instead, and the asset's URL is built from the row's template, neither of
 * which is counted.
 *
 * A TAG PREFIX picks one product of a repository that releases several:
 * Bitwarden's `releases/latest` is its command-line client (`cli-v…`), and
 * its desktop releases are `desktop-v…`. When the latest release's tag does
 * not start with the prefix, the newest one in the repository's release feed
 * that does is taken. `{version}` is the tag less the prefix.
 *
 * AN EMPTY TAG STOPS THE RUN WITH A SENTENCE. /bin/sh has no pipefail, so a
 * refused request leaves the pipeline's status 0 and an empty tag, which
 * would otherwise reach curl as a URL with a hole in it.
 */
static int github_url(const CatPack *p, const char *repo, const char *asset,
		      const char *prefix, char *out, size_t n)
{
	char grep_pre[64];
	const char *slash = strchr(repo, '/');
	size_t o = 0;

	if (!slash || slash == repo || strchr(slash + 1, '/') ||
	    !only(repo, "._-/") || (prefix[0] && !only(prefix, "._-")) ||
	    strlen(prefix) * 2 >= sizeof(grep_pre))
		return -1;
	for (const char *c = prefix; *c; c++) {
		if (*c == '.')
			grep_pre[o++] = '\\';
		grep_pre[o++] = *c;
	}
	grep_pre[o] = 0;
	return addf(out, n,
		    "r='https://github.com/%s' && \\\n"
		    "    t=$(curl -fsSLI -o /dev/null -w '%%{url_effective}' "
		    "\"$r/releases/latest\" \\\n"
		    "      | sed -n 's|^.*/releases/tag/||p') && \\\n"
		    "    case \"$t\" in '%s'?*) ;; *) "
		    "t=$(curl -fsSL \"$r/releases.atom\" \\\n"
		    "      | grep -o 'releases/tag/%s[^\"<]*' | head -1 "
		    "| cut -d/ -f3) ;; esac && \\\n"
		    "    { [ -n \"$t\" ] || { echo '%s: no release%s%s of %s "
		    "could be read: GitHub could not be reached, or it "
		    "lists none' >&2; exit 1; }; } && \\\n"
		    "    v=${t#%s} && u=\"$r/releases/download/$t/%s\" && \\\n    ",
		    repo, prefix, grep_pre, p->id,
		    prefix[0] ? " tagged " : "", prefix, repo, prefix, asset)
		       ? 0 : -1;
}

/*
 * A `bin` ROW'S DOWNLOAD, BEFORE apt: an archive or an AppImage, unpacked
 * after apt, which is what brings the unzip or zstd its row names. Three ways
 * to the URL: the row's URL is the download; a GitHub release
 * (github_url()); or the first `"https://…<tail>"` in the URL's answer,
 * which reads a vendor's JSON. A .deb is never a `bin` row: a `deb` row hands
 * apt its publisher's package.
 *
 * A CHECKSUM OR A SIGNATURE IS CHECKED BEFORE ANYTHING UNPACKS. A `sig` row
 * fetches the key from its URL into a keyring of the build's own, and takes
 * the download only when gpg reports a good signature by the fingerprint the
 * row pins: whoever controls the key URL can serve another key, and that
 * key's signature names another fingerprint.
 */
static int bin_fetch(const CatPack *p, const CatBin *b, char *out, size_t n)
{
	const char *file = "/tmp/kdos-bin";

	if (b->repo[0]) {
		char asset[256];

		if (asset_tmpl(b->asset, asset, sizeof(asset)) != 0 ||
		    github_url(p, b->repo, asset, b->prefix, out, n) != 0)
			return -1;
	} else if (!url_ok(b->url)) {
		return -1;
	} else if (!b->tmpl[0]) {
		if (!addf(out, n, "u='%s' && \\\n    ", b->url))
			return -1;
	} else {
		char re[256];

		if (tail_regex(b->tmpl, re, sizeof(re)) != 0)
			return -1;
		if (!addf(out, n,
			  "u=$(curl -fsSL '%s' \\\n"
			  "      | grep -o '\"https://[^\"]*%s\"' | head -1 "
			  "| tr -d '\"') && \\\n"
			  "    { [ -n \"$u\" ] || { echo '%s: no download ends in "
			  "%s. The query failed, was refused or lists none: "
			  "%s' >&2; exit 1; }; } && \\\n    ",
			  b->url, re, p->id, b->tmpl, b->url))
			return -1;
	}
	if (!addf(out, n, "curl -fsSLo %s \"$u\" && \\\n    ", file))
		return -1;
	if (b->sha256[0]) {
		if (strlen(b->sha256) != 64 || !only(b->sha256, ""))
			return -1;
		if (!addf(out, n, "echo '%s  %s' | sha256sum -c --quiet - && "
			  "\\\n    ", b->sha256, file))
			return -1;
	}
	if (b->sigfpr[0]) {
		char fpr[41];

		if (strlen(b->sigfpr) != 40 || !url_ok(b->sigkey))
			return -1;
		for (int i = 0; i < 40; i++) {
			char c = b->sigfpr[i];

			if (c >= 'a' && c <= 'f')
				c = (char)(c - 'a' + 'A');
			else if (!((c >= 'A' && c <= 'F') ||
				   (c >= '0' && c <= '9')))
				return -1;
			fpr[i] = c;
		}
		fpr[40] = 0;
		if (!addf(out, n,
			  "mkdir -m 700 /tmp/kdos-gpg && curl -fsSLo %s.asc "
			  "\"$u.asc\" && \\\n"
			  "    curl -fsSL '%s' | gpg --batch --quiet --homedir "
			  "/tmp/kdos-gpg --import && \\\n"
			  "    { gpg --batch --homedir /tmp/kdos-gpg --status-fd 1 "
			  "--verify %s.asc %s 2>/dev/null \\\n"
			  "      | grep -q '^\\[GNUPG:\\] VALIDSIG .* %s$' || "
			  "{ echo '%s: the download is not signed by %s' >&2; "
			  "exit 1; }; } && \\\n    ",
			  file, b->sigkey, file, file, fpr, p->id, fpr))
			return -1;
	}
	return 0;
}

/*
 * AN ARCHIVE UNPACKS UNDER /opt/<id>. Most hold one top directory and some
 * hold their files loose, so the unpack lands in a directory of its own
 * first and a single directory there is what moves into place; an AppImage
 * extracts itself into one (squashfs-root) and moves the same way.
 *
 * IT BELONGS TO THE BOX'S USER, uid 1000. A box runs `--userns keep-id`, so
 * the first user is uid 1000 inside it, and an application that updates
 * itself into its own directory (Telegram, Tor Browser) can then do so; the
 * update lives in the box until `kdos app update` replaces the box with a
 * fresh download.
 */
static int bin_unpack(const CatPack *p, const CatBin *b, char *out, size_t n)
{
	const char *x;

	if (!strcmp(b->format, "tar"))
		x = "tar -xf /tmp/kdos-bin -C /tmp/kdos-x";
	else if (!strcmp(b->format, "zip"))
		x = "unzip -q /tmp/kdos-bin -d /tmp/kdos-x";
	else if (!strcmp(b->format, "appimage"))
		x = "chmod 755 /tmp/kdos-bin && (cd /tmp/kdos-x && "
		    "/tmp/kdos-bin --appimage-extract >/dev/null)";
	else
		return -1;
	return addf(out, n,
		    "rm -rf /tmp/kdos-x && mkdir -p /tmp/kdos-x /opt && \\\n"
		    "    %s && \\\n"
		    "    set -- /tmp/kdos-x/* && \\\n"
		    "    if [ $# -eq 1 ] && [ -d \"$1\" ]; then mv \"$1\" /opt/%s; "
		    "else mv /tmp/kdos-x /opt/%s; fi && \\\n"
		    "    chown -R 1000:1000 /opt/%s && \\\n    ",
		    x, p->id, p->id, p->id) ? 0 : -1;
}

/*
 * THE LAUNCHER A DOWNLOAD DOES NOT SHIP, WRITTEN INTO THE IMAGE. A command on
 * the box's PATH, /usr/local/bin/<command>, that runs the program with the
 * row's arguments, and a desktop entry named for the command whose Exec is
 * that command: the store copies an image's desktop entries and icons out
 * like any Debian package's, so genlaunchers makes the host's launcher, shim
 * and window rule from these with nothing of its own to know.
 *
 * THE ICON is copied out of the download (a path under /opt/<id>), fetched
 * (an https URL) or named (an icon-theme name); a copied or fetched one goes
 * into hicolor under the command's name, where the store looks for it.
 */
static int entry_write(const CatPack *p, const CatEntry *e, char *out,
		       size_t n)
{
	char prog[256], path[384], icon[80];
	const char *args, *ext;
	size_t plen;
	int url, file;

	if (!only(e->cmd, "._-") || !only(e->name, " ._+-(),&") ||
	    !only(e->program, "._+-/= ,:") || !only(e->cats, ";._+-") ||
	    (e->mime[0] && !only(e->mime, ";/._+-")) ||
	    !only(e->icon, URL_CHARS))
		return -1;
	plen = strcspn(e->program, " ");
	if (plen >= sizeof(prog))
		return -1;
	memcpy(prog, e->program, plen);
	prog[plen] = 0;
	args = e->program + plen;
	while (*args == ' ')
		args++;
	if (prog[0] == '/')
		snprintf(path, sizeof(path), "%s", prog);
	else
		snprintf(path, sizeof(path), "/opt/%s/%s", p->id, prog);

	if (!addf(out, n,
		  "mkdir -p /usr/share/applications /usr/local/bin && \\\n"
		  "    printf '%%s\\n' '#!/bin/sh' 'exec \"%s\"%s%s \"$@\"' "
		  "> /usr/local/bin/%s && \\\n"
		  "    chmod 755 /usr/local/bin/%s && \\\n    ",
		  path, *args ? " " : "", args, e->cmd, e->cmd))
		return -1;

	ext = strrchr(e->icon, '.');
	url = !strncmp(e->icon, "https://", 8);
	file = url || strchr(e->icon, '/') ||
	       (ext && (!strcmp(ext, ".png") || !strcmp(ext, ".svg")));
	if (file) {
		const char *dir;

		if (!ext || (strcmp(ext, ".png") && strcmp(ext, ".svg")) ||
		    (!url && strstr(e->icon, "://")))
			return -1;
		dir = !strcmp(ext, ".svg") ? "scalable" : "256x256";
		if (!addf(out, n, "mkdir -p /usr/share/icons/hicolor/%s/apps && ",
			  dir))
			return -1;
		if (url ? !addf(out, n, "curl -fsSLo /usr/share/icons/hicolor/"
				"%s/apps/%s%s '%s' && \\\n    ", dir, e->cmd,
				ext, e->icon)
			: !addf(out, n, "cp \"/opt/%s/%s\" /usr/share/icons/"
				"hicolor/%s/apps/%s%s && \\\n    ", p->id,
				e->icon, dir, e->cmd, ext))
			return -1;
		kb_strlcpy(icon, e->cmd, sizeof(icon));
	} else {
		if (!only(e->icon, "._-"))
			return -1;
		kb_strlcpy(icon, e->icon, sizeof(icon));
	}
	if (!addf(out, n,
		  "printf '%%s\\n' '[Desktop Entry]' 'Type=Application' "
		  "'Name=%s' 'Exec=%s %%U' 'Icon=%s' 'Categories=%s'%s%s%s "
		  "> /usr/share/applications/%s.desktop && \\\n    ",
		  e->name, e->cmd, icon, e->cats,
		  e->mime[0] ? " 'MimeType=" : "", e->mime,
		  e->mime[0] ? "'" : "", e->cmd))
		return -1;
	return 0;
}

/* The suite a `release` row adds, for this row or the nearest row below it.
 * The Debian lane's row is in no catalogue line, so its parent is asked. */
static void row_release(const CatPack *p, const CatPack *parent, char *out,
			size_t n)
{
	out[0] = 0;
	if (cat_find(p->id))
		cat_release(p->id, out, n);
	else if (parent)
		cat_release(parent->id, out, n);
}

int store_containerfile(const CatPack *p, const CatPack *parent,
			const char *snapshot, char *out, size_t n)
{
	char rel[32];
	CatSource src;
	CatEntry ent[4];
	CatBin bin;
	int deb = 0, have_bin, nent, apt;

	if (!out || n == 0)
		return -1;
	out[0] = 0;
	if (!p)
		return -1;
	/* An AppImage's row (appimage_chain()): its `packages` is the file's
	 * digest. */
	if (parent && !strncmp(p->id, STORE_APPIMAGE_PREFIX,
			       sizeof(STORE_APPIMAGE_PREFIX) - 1))
		return appimage_containerfile(p->id, parent->id, p->packages,
					      NULL, out, n);

	/*
	 * A BASE MAY NAME ITS OWN IMAGE. An `image` row points a base at the
	 * image it is built FROM: the shipped `base` at Debian's dated slim tag
	 * of the snapshot's date, and `alpine` at a 3 MB alpine rootfs, which
	 * is how another userland costs one line. A base with none is built
	 * FROM STORE_BASE_IMAGE.
	 */
	if (parent) {
		if (!addf(out, n, "FROM %s%s\n", STORE_IMG_PREFIX, parent->id))
			return -1;
	} else if (p->image[0]) {
		if (!addf(out, n, "FROM %s\n", p->image))
			return -1;
	} else if (!addf(out, n, "FROM %s\n", STORE_BASE_IMAGE)) {
		return -1;
	}

	/* A Debian-lane image names the row it is built on, which no
	 * catalogue row records for it (store_deb_parent()). */
	if (parent && !strncmp(p->id, STORE_DEB_PREFIX,
			       sizeof(STORE_DEB_PREFIX) - 1) &&
	    !addf(out, n, "LABEL " STORE_PARENT_LABEL "=%s\n", parent->id))
		return -1;

	cat_source(p->id, &src);
	if (src.kind == CAT_SRC_BAD)
		return -2;
	have_bin = cat_bin(p->id, &bin) == 0;
	nent = cat_entries(p->id, ent, 4);
	row_release(p, parent, rel, sizeof(rel));
	/* ONE DOWNLOAD PER ROW: a `deb` or `repo` row and a `bin` row for one
	 * id are two answers to what the application is. */
	if (src.kind != CAT_SRC_NONE && have_bin)
		return -1;
	if (rel[0] && !only(rel, "-"))
		return -1;
	apt = (p->packages && p->packages[0]) || src.kind != CAT_SRC_NONE;

	/*
	 * A ROW WITH NOTHING TO INSTALL GETS NO `RUN`, AND THAT IS WHAT MAKES A
	 * NON-DEBIAN BASE POSSIBLE. Everything below the FROM line is apt, so
	 * emitting it against an alpine rootfs fails on `apt-get: not found`
	 * rather than on anything a reader could act on. A row whose one
	 * package is its vendor's, or whose application is a download, has a
	 * RUN all the same.
	 */
	if (!apt && !have_bin && !nent)
		return 0;

	if (!addf(out, n, "ENV DEBIAN_FRONTEND=noninteractive\nRUN "))
		return -1;

	/*
	 * THE SOURCES FILE IS WRITTEN, NEVER SED'D: a rewrite that depends on
	 * the base image's exact formatting breaks the day Debian reflows it,
	 * and silently, by leaving the live URI in place.
	 *
	 * HTTP AND NOT HTTPS, and it is not laziness. The base row is the one
	 * that INSTALLS ca-certificates, so pinning it over TLS is a
	 * chicken-and-egg: apt cannot verify the certificate and the row dies
	 * on "certificate verify failed". An apt repository's integrity is the
	 * GPG signature named by Signed-By, not the transport.
	 *
	 * Check-Valid-Until is off because a snapshot's Release file is stale
	 * by definition.
	 *
	 * A `release` SUITE IS ONE MORE SUITE OF THE SAME ARCHIVE, at the same
	 * snapshot, and the install takes its packages from it (`-t`). Every
	 * row built on the one that names it does the same: a row above
	 * rt-gaming that installed one Mesa package from trixie beside
	 * rt-gaming's backported Mesa would ask for two versions of
	 * mesa-libgallium at once. Unpinned, the suite is a file of its own
	 * beside the base image's live sources.
	 */
	if (apt && snapshot && strcmp(snapshot, "off")) {
		if (!addf(out, n,
			  "printf '%%s\\n' \\\n"
			  "'Types: deb' \\\n"
			  "'URIs: http://snapshot.debian.org/archive/debian/%s/' \\\n"
			  "'Suites: trixie trixie-updates%s%s' \\\n"
			  "'Components: main' \\\n"
			  "'Signed-By: /usr/share/keyrings/debian-archive-keyring.pgp' \\\n"
			  "'' \\\n"
			  "'Types: deb' \\\n"
			  "'URIs: http://snapshot.debian.org/archive/debian-security/%s/' \\\n"
			  "'Suites: trixie-security' \\\n"
			  "'Components: main' \\\n"
			  "'Signed-By: /usr/share/keyrings/debian-archive-keyring.pgp' \\\n"
			  " > /etc/apt/sources.list.d/debian.sources && \\\n"
			  "    echo 'Acquire::Check-Valid-Until \"false\";' "
			  "> /etc/apt/apt.conf.d/99snapshot && ",
			  snapshot, rel[0] ? " " : "", rel, snapshot))
			return -1;
	} else if (apt && rel[0]) {
		if (!addf(out, n,
			  "printf '%%s\\n' 'Types: deb' "
			  "'URIs: http://deb.debian.org/debian/' 'Suites: %s' "
			  "'Components: main' "
			  "'Signed-By: /usr/share/keyrings/debian-archive-keyring.pgp' "
			  "> /etc/apt/sources.list.d/kdos-release.sources && ", rel))
			return -1;
	}

	/* A `:i386` package needs the architecture enabling first — the image
	 * is amd64 and apt answers "wine32 has no installation candidate",
	 * naming the package rather than the architecture it is not looking
	 * in. */
	if (apt && p->packages && strstr(p->packages, ":i386") &&
	    !addf(out, n, "dpkg --add-architecture i386 && "))
		return -1;

	/* What the sources directory holds before the vendor's package
	 * arrives, which the sweep below keeps. */
	if (src.kind != CAT_SRC_NONE &&
	    !addf(out, n, "ls -A /etc/apt/sources.list.d > /tmp/apt-sources "
		  "&& \\\n    "))
		return -1;

	/*
	 * A VENDOR'S PACKAGE MAY PLACE ITS LAUNCHER FROM ITS MAINTAINER
	 * SCRIPT, with xdg-desktop-menu (Spotify's does), and in an image with
	 * no /usr/share/desktop-directories xdg-desktop-menu installs nothing:
	 * it prints "No writable system menu directory found", the script goes
	 * on, the build succeeds and the application gets no launcher.
	 */
	if (src.kind != CAT_SRC_NONE &&
	    !addf(out, n, "mkdir -p /usr/share/desktop-directories && \\\n    "))
		return -1;

	/*
	 * NOT EVERY APPLICATION IS IN DEBIAN, and a row's own package then
	 * comes from its vendor, in one of three forms (cat_source()). The
	 * fetch is part of the same RUN, so apt resolves the package's
	 * dependencies from the snapshot as it installs it; a download that is
	 * not a Debian package fails on dpkg-deb rather than inside apt.
	 */
	switch (src.kind) {
	case CAT_SRC_NONE:
		break;
	case CAT_SRC_GITHUB: {
		/* A .deb its publisher attaches to a GitHub release
		 * (github_url()). */
		char asset[256];

		if (deb_asset(src.asset, asset, sizeof(asset)) != 0 ||
		    github_url(p, src.repo, asset, src.prefix, out, n) != 0)
			return -2;
		if (!addf(out, n,
			  "curl -fsSLo /tmp/pack.deb \"$u\" && "
			  "dpkg-deb --info /tmp/pack.deb >/dev/null && \\\n    "))
			return -1;
		deb = 1;
		break;
	}
	case CAT_SRC_URL:
		/*
		 * A VENDOR'S .deb URL, which may redirect to the current
		 * release. A row that pins a digest refuses any other bytes,
		 * with a sentence naming the URL; one that does not is as
		 * good as the vendor's TLS, which is what a `latest` URL has
		 * to be, since its bytes change with every release.
		 */
		if (!addf(out, n, "curl -fsSLo /tmp/pack.deb '%s' && \\\n    ",
			  src.url))
			return -1;
		if (src.sha256[0] &&
		    !addf(out, n,
			  "{ echo '%s  /tmp/pack.deb' | sha256sum -c --quiet - "
			  "|| { echo '%s: %s is not the pinned download "
			  "(sha256 %s)' >&2; exit 1; }; } && \\\n    ",
			  src.sha256, p->id, src.url, src.sha256))
			return -1;
		if (!addf(out, n,
			  "dpkg-deb --info /tmp/pack.deb >/dev/null && \\\n    "))
			return -1;
		deb = 1;
		break;
	case CAT_SRC_REPO: {
		/*
		 * A VENDOR'S APT REPOSITORY, trusted through the keys the row
		 * pins and no other. The key file is fetched over TLS into a
		 * throwaway keyring; each pinned fingerprint must be in it,
		 * and the keyring apt is given holds those keys alone, so a
		 * further key in the vendor's file signs nothing here. The
		 * row's packages are then the vendor's, resolved against the
		 * repository and the snapshot together, and the repository
		 * stays in the image's sources, so an apt pass over the image
		 * reaches the vendor's newer release.
		 */
		char fprs[sizeof(src.fpr)];

		kb_strlcpy(fprs, src.fpr, sizeof(fprs));
		for (char *c = fprs; *c; c++)
			if (*c == ',')
				*c = ' ';
		if (!addf(out, n,
			  "mkdir -p /etc/apt/keyrings && "
			  "curl -fsSLo /tmp/vendor.key '%s' && \\\n"
			  "    export GNUPGHOME=\"$(mktemp -d)\" && "
			  "gpg --batch --quiet --import /tmp/vendor.key && \\\n"
			  "    for f in %s; do gpg --batch --list-keys \"$f\" "
			  ">/dev/null 2>&1 || { echo '%s: the key at %s does "
			  "not hold the pinned key' \"$f\" >&2; exit 1; }; "
			  "done && \\\n"
			  "    gpg --batch --export %s > " STORE_VENDOR_KEYRING
			  "%s.gpg && rm -rf \"$GNUPGHOME\" /tmp/vendor.key && "
			  "unset GNUPGHOME && \\\n"
			  "    printf '%%s\\n' 'Types: deb' 'URIs: %s' "
			  "'Suites: %s' %s%s%s'Architectures: amd64' \\\n"
			  "      'Signed-By: " STORE_VENDOR_KEYRING "%s.gpg' "
			  "> " STORE_VENDOR_SOURCES "%s.sources && \\\n    ",
			  src.key, fprs, p->id, src.key, fprs, p->id,
			  src.url, src.suite,
			  src.component[0] ? "'Components: " : "",
			  src.component, src.component[0] ? "' " : "",
			  p->id, p->id))
			return -1;
		break;
	}
	default:
		return -2;
	}

	if (have_bin && bin_fetch(p, &bin, out, n) != 0)
		return -1;

	/* ONE RUN, so the image has exactly two layers over its parent — the
	 * ENV is free — and the top one is this row's own diff.
	 *
	 * EVERY DOWNLOAD IS TRIED THREE TIMES. snapshot.debian.org is one
	 * archive with no mirror and throttles a busy client; a dropped
	 * connection on the four-hundredth package of a runtime otherwise
	 * fails the whole build at its end. */
	if (apt && !addf(out, n,
			 "apt-get -o Acquire::Retries=3 "
			 "-o APT::Update::Error-Mode=any update && \\\n"
			 "    apt-get -o Acquire::Retries=3 install -y "
			 "--no-install-recommends%s%s %s%s && \\\n    ",
			 rel[0] ? " -t " : "", rel,
			 p->packages ? p->packages : "",
			 deb ? " /tmp/pack.deb" : ""))
		return -1;

	/*
	 * THE IMAGE'S APT SOURCES ARE THE CATALOGUE'S AND NO ONE ELSE'S. A
	 * vendor package's maintainer script adds its own repository, often
	 * under its own key, and a second entry for a URI apt already has,
	 * with another Signed-By, is "Conflicting values set for option
	 * Signed-By" on the next apt pass over the image. Every file this RUN
	 * added is removed but a `repo` row's own, which leaves what the
	 * parent images wrote (the snapshot, a runtime's further suite) and
	 * that file.
	 */
	if (src.kind != CAT_SRC_NONE &&
	    !addf(out, n,
		  "for f in /etc/apt/sources.list.d/*; do "
		  "[ -e \"$f\" ] || continue; case \"$f\" in "
		  STORE_VENDOR_SOURCES "%s.sources) continue ;; esac; "
		  "grep -qxF \"${f##*/}\" /tmp/apt-sources || rm -f \"$f\"; "
		  "done && rm -f /tmp/apt-sources && \\\n    ", p->id))
		return -1;

	if (have_bin && bin_unpack(p, &bin, out, n) != 0)
		return -1;
	for (int i = 0; i < nent; i++)
		if (entry_write(p, &ent[i], out, n) != 0)
			return -1;

	/* An application row records which of its programs run on a browser
	 * engine, for its launchers (store_engine_scan), after whatever its
	 * download unpacked under /opt. */
	if (!strcmp(p->kind, "app") &&
	    !addf(out, n, "%s && \\\n    ", store_engine_scan))
		return -1;

	if (!addf(out, n, "rm -rf /tmp/pack.deb /tmp/kdos-bin /tmp/kdos-bin.asc "
		  "/tmp/kdos-gpg /var/lib/apt/lists/*\n"))
		return -1;
	return 0;
}

/* ── building ──────────────────────────────────────────────────────────── */

/*
 * box.c's image_exists() takes a full ref; a row is asked about by id.
 *
 * kb_strlcpy AND NOT snprintf: an id reaches here out of a row of a 2-D array,
 * which a compiler must assume runs to the end of it. The bounded copy says
 * what is true — an id is at most CAT_ID_MAX — instead of sizing the buffer
 * for a string that cannot occur.
 */
static int row_built(const char *id)
{
	char tag[sizeof(STORE_IMG_PREFIX) + CAT_ID_MAX];

	kb_strlcpy(tag, STORE_IMG_PREFIX, sizeof(tag));
	kb_strlcpy(tag + sizeof(STORE_IMG_PREFIX) - 1, id,
		   sizeof(tag) - (sizeof(STORE_IMG_PREFIX) - 1));
	return image_exists(tag);
}

/*
 * WHAT THIS RUN HAS ALREADY BUILT. A real install asks podman, and the second
 * GTK application finds the runtime the first one left behind. A DRY RUN has
 * nothing to ask, so without this it prints every chain in full and shows four
 * builds where a real install does two — a preview that disagrees with the
 * thing it is previewing is worse than none.
 */
static char g_done[CAT_MAX_PACKS][CAT_ID_MAX];
static int  g_ndone;

static int done_this_run(const char *id)
{
	for (int i = 0; i < g_ndone; i++)
		if (!strcmp(g_done[i], id))
			return 1;
	if (g_ndone < CAT_MAX_PACKS)
		kb_strlcpy(g_done[g_ndone++], id, CAT_ID_MAX);
	return 0;
}

/*
 * WHY A BUILD FAILED IS SAID, NOT ONLY THAT IT DID. Both of podman's streams
 * go to a log of the row's own, ~/.cache/kdos-appbox/build-<id>.log, rewritten
 * by each build of the row: the STEP lines and every RUN's output are on its
 * stdout, and its verdict — `Error: … no space left on device`, a step's exit
 * status — on its stderr, which `--logfile` does not capture. On a failure the
 * log's last lines are printed, and Discover shows what this prints. Without
 * them a failed build reads only "did not build", which names no cause and
 * no next step.
 *
 * UNDER -v THE BUILD DRAWS ON THE TERMINAL INSTEAD, as it runs, and no log is
 * written: a person watching a twenty-minute apt pass wants it live.
 */
static void build_log_path(const char *id, char *out, size_t n)
{
	const char *cache = getenv("XDG_CACHE_HOME");
	char dir[MAX_LINE];

	if (cache && *cache)
		snprintf(dir, sizeof(dir), "%s/kdos-appbox", cache);
	else
		snprintf(dir, sizeof(dir), "%s/.cache/kdos-appbox",
			 getenv("HOME") ? getenv("HOME") : "/tmp");
	kb_mkdir_p(dir);
	/* A throwaway's builds share its application's log: one named after the
	 * pid would leave a file for every try. */
	snprintf(out, n, "%s/build-%.*s.log", dir,
		 store_try_box(id) ? (int)(strrchr(id, '.') - id)
				   : (int)strlen(id), id);
}

static void build_log_tail(const char *path, int lines)
{
	size_t len = 0;
	char *text = kb_read_all(path, &len);
	const char *start;
	int seen = 0;

	if (!text)
		return;
	while (len && (text[len - 1] == '\n' || text[len - 1] == '\r'))
		text[--len] = '\0';
	start = text + len;
	while (start > text) {
		if (start[-1] == '\n' && ++seen == lines)
			break;
		start--;
	}
	/* A long line keeps its head and its TAIL: podman's `Error:` repeats
	 * the whole RUN it was building and puts its reason — the exit status,
	 * "no space left on device" — at the very end. */
	fprintf(stderr, "  the build's last lines (all of it: %s):\n", path);
	for (const char *l = start; *l;) {
		const char *nl = strchr(l, '\n');
		int ll = nl ? (int)(nl - l) : (int)strlen(l);

		if (ll > 300)
			fprintf(stderr, "    %.100s … %.*s\n", l, 180,
				l + ll - 180);
		else
			fprintf(stderr, "    %.*s\n", ll, l);
		l = nl ? nl + 1 : l + ll;
	}
	free(text);
}

/*
 * THE IMAGE CARRIES ITS ROW'S DIGEST, as the label io.kdos.row: the SHA-256
 * of its parent's digest and its own Containerfile, written with the
 * catalogue's `snapshot` as the file says it (`auto` included). Whatever
 * changes what a row's build does — its packages, its download rows, its
 * parent, the snapshot pin, the generator itself — changes the digest of it
 * and of every row built on it; an `env`, `cmd` or `meta` row changes what a
 * launch does and leaves the image alone. An image whose label is not its
 * row's digest, or that has none, is out of date, and `kdos app update`
 * builds it again.
 *
 * A DOWNLOAD THAT FOLLOWS ITS PUBLISHER'S NEWEST RELEASE is the same row
 * text from one release to the next, so its digest cannot say a newer one
 * exists; `update` builds such a row again whenever it is asked.
 */
#define STORE_ROW_LABEL "io.kdos.row"

int store_chain_digests(const CatPack *const *chain, int n,
			char dig[][65])
{
	char cf[16384];

	for (int i = 0; i < n; i++) {
		KbSha256 s;

		if (store_containerfile(chain[i], i ? chain[i - 1] : NULL,
					cat_snapshot(), cf, sizeof(cf)) != 0)
			return -1;
		kb_sha256_init(&s);
		if (i)
			kb_sha256_update(&s, dig[i - 1], 64);
		kb_sha256_update(&s, "\n", 1);
		kb_sha256_update(&s, cf, strlen(cf));
		kb_sha256_final(&s, dig[i]);
	}
	return 0;
}

/* The digest an image was built with; "" for an image with none or none at
 * all. */
static void image_digest(const char *id, char *out, size_t n)
{
	KbArgv a = {0};

	out[0] = 0;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "image");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{index .Labels \"" STORE_ROW_LABEL "\"}}");
	kb_argv_addf(&a, "%s%s", STORE_IMG_PREFIX, id);
	kb_argv_end(&a);
	if (kb_run_capture(&a, out, n) != 0)
		out[0] = 0;
	out[strcspn(out, "\r\n")] = 0;
}

/* The ID of the image a row's name stands for now; "" for none. */
static void image_id(const char *id, char *out, size_t n)
{
	KbArgv a = {0};

	out[0] = 0;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "image");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Id}}");
	kb_argv_addf(&a, "%s%s", STORE_IMG_PREFIX, id);
	kb_argv_end(&a);
	if (kb_run_capture(&a, out, n) != 0)
		out[0] = 0;
	out[strcspn(out, "\r\n")] = 0;
}

/*
 * THE IMAGES A BUILD REPLACED ARE OFFERED TO `podman rmi`, top first: by an
 * install as soon as its builds end, built or not, since its box is new and
 * stands on the new images; by an update once the box is made again, since
 * until then it stands on the old ones. `old[i]` is the ID row i's name
 * stood for before this run built it, "" for a row it did not build or that
 * had no image; a row whose name still stands for that ID was answered from
 * the cache and is passed over. podman refuses an image a box still uses;
 * for one another image was built from, it drops the image and keeps the
 * layers that other image uses. Neither is a failure. A build moves the
 * name and leaves the old image nameless, so one nothing stands on would
 * otherwise hold its space with nothing left that removes it.
 */
static void drop_replaced(const CatPack *const *chain, int n,
			  char old[][96])
{
	for (int i = n - 1; i >= 0; i--) {
		char now[96], out[512];
		KbArgv r = {0};

		if (!old[i][0])
			continue;
		image_id(chain[i]->id, now, sizeof(now));
		if (!strcmp(old[i], now))
			continue;
		kb_argv_add(&r, "podman");
		kb_argv_add(&r, "rmi");
		kb_argv_add(&r, old[i]);
		kb_argv_end(&r);
		kb_run_capture(&r, out, sizeof(out));
	}
}

/* The name kdos/<id> back to the image `old`, and the one built since goes: a
 * box that still stands on `old` is told apart from a newer one by the labels
 * of the image its name finds. */
static void image_back(const char *id, const char *old)
{
	char now[96], out[512];
	KbArgv t = {0}, r = {0};

	image_id(id, now, sizeof(now));
	if (!old[0] || !strcmp(old, now))
		return;
	kb_argv_add(&t, "podman");
	kb_argv_add(&t, "tag");
	kb_argv_add(&t, old);
	kb_argv_addf(&t, "%s%s", STORE_IMG_PREFIX, id);
	kb_argv_end(&t);
	if (kb_run_capture(&t, out, sizeof(out)) != 0 || !now[0])
		return;
	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rmi");
	kb_argv_add(&r, now);
	kb_argv_end(&r);
	kb_run_capture(&r, out, sizeof(out));
}

/* The first row, base-first, whose image is not its digest's — absent,
 * unlabelled or labelled for another catalogue; n when none is. Every row
 * above it is built FROM it, so an install and an update both build from
 * here up. */
static int first_stale(const CatPack *const *chain, int n,
		       char dig[][65])
{
	char have[96];

	for (int i = 0; i < n; i++) {
		image_digest(chain[i]->id, have, sizeof(have));
		if (strcmp(have, dig[i]))
			return i;
	}
	return n;
}

/*
 * THE LABELS AN APPIMAGE'S IMAGE CARRIES ARE ARGUMENTS, never lines of its
 * Containerfile: the name and the path are the file's author's and the
 * person's, in any characters.
 */
typedef struct {
	const char *ctx;	/* the build context; NULL for the empty one  */
	const char *name, *version, *source;	/* NULL for no such label     */
	int nopull;		/* every image it names is this machine's     */
} BuildExtra;

static int build_image(const char *id, const char *cf, const char *digest,
		       const BuildExtra *x, int nocache, int dry);

static int build_one(const CatPack *p, const CatPack *parent,
		     const char *digest, int nocache, int dry)
{
	char cf[16384];
	int rc;

	rc = store_containerfile(p, parent, store_snapshot(), cf, sizeof(cf));
	if (rc == -2) {
		fprintf(stderr, "  %s: its `deb` or `repo` row is not in a form "
			"the build accepts\n", p->id);
		return -1;
	}
	if (rc != 0) {
		fprintf(stderr, "  %s: the Containerfile does not fit\n", p->id);
		return -1;
	}
	/* An AppImage built again is taken out of its own image, whose labels
	 * the new one keeps. */
	if (parent && !strncmp(p->id, STORE_APPIMAGE_PREFIX,
			       sizeof(STORE_APPIMAGE_PREFIX) - 1)) {
		char name[128], version[APPIMAGE_VERSION_MAX], source[4096];
		BuildExtra x = { NULL, name, version, source, 1 };

		store_image_label(p->id, APPIMAGE_LABEL "name", name,
				  sizeof(name));
		store_image_label(p->id, APPIMAGE_LABEL "version", version,
				  sizeof(version));
		store_image_label(p->id, APPIMAGE_LABEL "source", source,
				  sizeof(source));
		return build_image(p->id, cf, digest, &x, nocache, dry);
	}
	return build_image(p->id, cf, digest, NULL, nocache, dry);
}

static int build_image(const char *id, const char *cf, const char *digest,
		       const BuildExtra *x, int nocache, int dry)
{
	char tag[MAX_LINE], log[MAX_LINE + CAT_ID_MAX + 16];
	KbArgv a = {0};
	int rc;

	snprintf(tag, sizeof(tag), "%s%s", STORE_IMG_PREFIX, id);

	if (dry) {
		printf("--- %s\n%s", tag, cf);
		return 0;
	}
	printf("==> building %s\n", tag);
	fflush(stdout);

	/*
	 * THE BUILD CONTEXT IS AN EMPTY DIRECTORY, except for an AppImage's,
	 * which holds that one file (appimage_stage()). Nothing is COPY'd in,
	 * and handing podman a real directory makes it read and hash whatever
	 * is there for nothing.
	 */
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "build");
	kb_argv_add(&a, "-t");
	kb_argv_add(&a, tag);
	kb_argv_add(&a, "--label");
	kb_argv_addf(&a, STORE_ROW_LABEL "=%s", digest);
	if (nocache)
		kb_argv_add(&a, "--no-cache");
	if (x) {
		const char *const v[][2] = {
			{ "name", x->name }, { "version", x->version },
			{ "source", x->source }
		};

		for (int i = 0; i < 3; i++) {
			if (!v[i][1])
				continue;
			char enc[3 * 4096 + 1];

			appimage_label_encode(v[i][1], enc, sizeof(enc));
			kb_argv_add(&a, "--label");
			kb_argv_addf(&a, APPIMAGE_LABEL "%s=%s", v[i][0], enc);
		}
		if (x->nopull)
			kb_argv_add(&a, "--pull=never");
	}
	kb_argv_add(&a, "-f");
	kb_argv_add(&a, "-");
	kb_argv_add(&a, x && x->ctx ? x->ctx : STORE_EMPTY_CTX);
	kb_argv_end(&a);
	if (kb_proc_verbose)
		return kb_run_feed_tty(&a, cf, strlen(cf));
	build_log_path(id, log, sizeof(log));
	rc = kb_run_feed_to_file(&a, cf, strlen(cf), log);
	if (rc < 0) {
		/* -1 is the log, not podman: nothing has run yet, so the build
		 * still runs, on the terminal, rather than failing for want of
		 * a cache directory. */
		fprintf(stderr, "  %s: cannot write the build log %s (%s); "
			"podman prints to the terminal instead\n", id, log,
			strerror(errno));
		return kb_run_feed_tty(&a, cf, strlen(cf));
	}
	if (rc != 0)
		build_log_tail(log, 8);
	return rc;
}

/*
 * BUILD `chain` FROM ITS FIRST OUT-OF-DATE ROW UP, for an install. A row
 * below that one is current and is used as it is. A row at or above it is
 * built again even when an image of that name is here: an image a release's
 * catalogue has moved past — a new base image, a new snapshot pin, a package
 * added to the row — would otherwise carry the new application, which is
 * then labelled today's and listed by `catalogue --updates` the moment it is
 * installed. The ID each built row's name stood for goes in `old` (""
 * for a row not built), for drop_replaced; the boxes still on an old image
 * `update` moves. A row this run has already been through is passed over
 * without a second line; a dry run, which has no images to ask, prints every
 * such row.
 */
static int build_from_stale(const CatPack *const *chain, int n,
			    char dig[][65], char old[][96], const char *spec,
			    int dry)
{
	int first = dry ? 0 : first_stale(chain, n, dig);

	for (int i = 0; i < n; i++)
		old[i][0] = 0;
	for (int i = 0; i < n; i++) {
		if (done_this_run(chain[i]->id))
			continue;
		if (i < first) {
			printf("    %s%s is already here\n", STORE_IMG_PREFIX,
			       chain[i]->id);
			fflush(stdout);
			continue;
		}
		if (!dry)
			image_id(chain[i]->id, old[i], sizeof(old[i]));
		if (old[i][0]) {
			printf("    %s%s is out of date and is built again\n",
			       STORE_IMG_PREFIX, chain[i]->id);
			fflush(stdout);
		}
		if (build_one(chain[i], i ? chain[i - 1] : NULL, dig[i], 0,
			      dry) != 0) {
			fprintf(stderr, "  %s: %s did not build\n", spec,
				chain[i]->id);
			return -1;
		}
	}
	return 0;
}

/* ── launchers ─────────────────────────────────────────────────────────── */

/*
 * AN ENTRY THAT IS A LINK NAMES A FILE IN THE IMAGE, not on the host.
 * Discord's discord.desktop is `../discord/discord.desktop`: copied out on its
 * own it dangles (or, were it absolute, would name a host file), genlaunchers
 * cannot read it and the application gets no launcher. Each link copied out
 * of the image's applications directory is replaced by the file it names
 * there, which `podman cp` resolves inside the image.
 */
static void entry_links(const char *cid, const char *dir)
{
	char apps[MAX_LINE + CAT_ID_MAX + 64];
	char **files;

	snprintf(apps, sizeof(apps), "%s/applications", dir);
	if (!(files = kb_listdir(apps, NULL)))
		return;
	for (char **f = files; *f; f++) {
		char path[sizeof(apps) + 256], to[512], src[MAX_LINE];
		struct stat st;
		ssize_t l;
		KbArgv c = {0};

		snprintf(path, sizeof(path), "%s/%s", apps, *f);
		if (lstat(path, &st) != 0 || !S_ISLNK(st.st_mode) ||
		    (l = readlink(path, to, sizeof(to) - 1)) <= 0)
			continue;
		to[l] = '\0';
		snprintf(src, sizeof(src), "%s:%s%s", cid,
			 to[0] == '/' ? "" : "/usr/share/applications/", to);
		unlink(path);
		kb_argv_add(&c, "podman");
		kb_argv_add(&c, "cp");
		kb_argv_add(&c, src);
		kb_argv_add(&c, path);
		kb_argv_end(&c);
		kb_run(&c);
	}
	kb_strv_free(files);
}

static int copy_out(const char *cid, const char *from, const char *to)
{
	KbArgv c = {0};

	kb_argv_add(&c, "podman");
	kb_argv_add(&c, "cp");
	kb_argv_addf(&c, "%s:%s", cid, from);
	kb_argv_add(&c, to);
	kb_argv_end(&c);
	return kb_run(&c);
}

/*
 * A container of `image` to copy files out of, never started. NEVER PULLED: an
 * application imported from an archive has no runtime image beside it, and
 * podman would ask docker.io for a `kdos/<runtime>` that is nobody's here, on
 * every regeneration, and take a stranger's for it.
 */
static int copy_container(const char *image, char *cid, size_t n)
{
	KbArgv a = {0};

	cid[0] = '\0';
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, "--pull=never");
	kb_argv_add(&a, image);
	kb_argv_add(&a, "/bin/true");
	kb_argv_end(&a);
	if (kb_run_capture(&a, cid, n) != 0 || !cid[0])
		return -1;
	cid[strcspn(cid, "\r\n")] = 0;
	return 0;
}

static void copy_done(const char *cid)
{
	KbArgv r = {0};

	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rm");
	kb_argv_add(&r, cid);
	kb_argv_end(&r);
	kb_run(&r);
}

/*
 * THE FILE TYPES THE ROW ITSELF ADDS, and not its runtime's: an image holds
 * every package of its chain, and a runtime's types are the same under each
 * application on it and none of them its own. A package the parent image has
 * too, by name, is dropped; each parent's are copied out once a run, into a
 * directory beside `root`, where genlaunchers does not take it for a box. A
 * parent that cannot be read leaves the application without its types rather
 * than with the runtime's. mimepkg.c reads what is left.
 */
static void extract_mime(const char *id, const char *cid, const char *dir,
			 const char *root)
{
	const CatPack *p = cat_find(id);
	char parent[CAT_ID_MAX] = "", img[CAT_ID_MAX + 16], pc[256];
	char *to = kb_path_join(dir, "mime"), *mine, *up, *theirs;
	char **names;

	if (store_lane_box(id))
		store_deb_parent(id, parent, sizeof(parent));
	else if (p)
		kb_strlcpy(parent, p->parent, sizeof(parent));
	kb_mkdir_p(to);
	if (!parent[0] || copy_out(cid, "/usr/share/mime/packages", to) != 0) {
		free(to);
		return;
	}
	mine = kb_path_join(to, "packages");
	{
		char beside[MAX_LINE + 16];

		snprintf(beside, sizeof(beside), "%s.parents", root);
		up = kb_path_join(beside, parent);
	}
	theirs = kb_path_join(up, "packages");
	if (!kb_is_dir(up)) {
		kb_mkdir_p(up);
		snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, parent);
		if (copy_container(img, pc, sizeof(pc)) == 0) {
			/* A parent with no such directory has no types to
			 * tell apart, which is an answer; one that could not
			 * be made a container of is none. */
			if (copy_out(pc, "/usr/share/mime/packages", up) != 0)
				kb_mkdir_p(theirs);
			copy_done(pc);
		}
	}
	names = kb_listdir(mine, NULL);
	for (char **f = names; f && *f; f++) {
		char *a = kb_path_join(mine, *f);
		char *b = kb_path_join(theirs, *f);

		if (!kb_is_dir(theirs) || kb_path_exists(b))
			unlink(a);
		free(b);
		free(a);
	}
	kb_strv_free(names);
	free(theirs);
	free(up);
	free(mine);
	free(to);
}

/*
 * THE PACK WALK CANNOT SEE A STORE BOX. `genlaunchers` with no source asks
 * kdos-packd which packs are installed, and a store-built box is an IMAGE —
 * the daemon has never heard of it, so an application installed here would get
 * no launcher, no shim and no mime entry, and nothing on the desktop could
 * reach it.
 *
 * `--packs-dir` is the shape that fits: one directory per id, each holding
 * the image's `usr/share/applications`, `usr/share/icons/hicolor`,
 * `usr/share/pixmaps`, the engine record STORE_ENGINES and the
 * `usr/share/mime/packages` its own row added, which is what `podman cp`
 * gives from a built image.
 * The icons are what genlaunchers copies out under the launcher id: without
 * them a launcher keeps upstream's icon name, which no icon theme on the host
 * carries, and the Start menu, the Task Manager and the Boxes page draw a
 * generic icon. The directory NAME is the id the launcher table's third field
 * carries, so a launcher clicked here dispatches to the box that was created.
 *
 * EVERY INSTALLED APPLICATION IS RE-READ, not just the new one. The table,
 * the mime cache and the shims are written whole each time, so generating from
 * one application would delete the launchers of every other.
 */
static int extract_entries(const char *id, const char *root)
{
	/* root is a runtime path and id a catalogue id; the destination holds
	 * both plus a suffix, so it is sized for the sum rather than for one. */
	char dir[MAX_LINE + CAT_ID_MAX + 32], img[CAT_ID_MAX + 16], cid[256];
	int rc;

	snprintf(dir, sizeof(dir), "%s/%s/usr/share", root, id);
	if (kb_mkdir_p(dir) != 0)
		return -1;
	snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, id);
	if (copy_container(img, cid, sizeof(cid)) != 0)
		return -1;

	rc = copy_out(cid, "/usr/share/applications", dir);
	if (rc == 0)
		entry_links(cid, dir);
	/* The icons, the engine record and the file types, none of them
	 * required: an image with no hicolor tree or no pixmaps directory only
	 * leaves its launcher without them, and one built with no engine record
	 * gets no engine flags. */
	{
		char to[sizeof(dir) + 8];

		snprintf(to, sizeof(to), "%s/icons", dir);
		kb_mkdir_p(to);
		copy_out(cid, "/usr/share/icons/hicolor", to);
		copy_out(cid, "/usr/share/pixmaps", dir);
		copy_out(cid, STORE_ENGINES_DIR, dir);
	}
	extract_mime(id, cid, dir, root);
	copy_done(cid);
	return rc;
}

/*
 * Regenerate the user's launchers from every store box made from its store
 * image AND every installed app pack. Called after an install, an uninstall and an import,
 * and by `genlaunchers --packs --user`: the user tree is written whole, so a
 * regeneration from either source alone deletes the other's launchers. With
 * no catalogue or no podman answer it is the pack walk alone.
 */
int store_launchers(int verbose)
{
	char boxes[1 << 16] = "";
	char root[MAX_LINE];
	KbArgv a = {0};
	char *line, *save;
	char err[256];
	int n = 0;

	if (!cat_count() && cat_load(NULL, err, sizeof(err)) != 0) {
		cmd_genlaunchers(NULL, NULL, 1, 0, verbose);
		return 0;
	}

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "ps");
	kb_argv_add(&a, "--all");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Names}}");
	kb_argv_end(&a);
	if (kb_run_capture(&a, boxes, sizeof(boxes)) != 0) {
		cmd_genlaunchers(NULL, NULL, 1, 0, verbose);
		return 0;
	}

	snprintf(root, sizeof(root), "%s/kdos-launchers-%u",
		 kb_runtime_dir(), (unsigned)getpid());
	kb_mkdir_p(root);

	for (line = strtok_r(boxes, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		const CatPack *p = cat_find(line);
		Profile prof;
		char img[sizeof(prof.base)];

		/* A box whose profile names another base takes no entries from
		 * the store image of its name. A box moved onto an imported
		 * pack gets its launchers from the pack walk, and the image it
		 * left behind would add a second launcher for the same program.
		 * A profile with no base is a store box all the same. */
		profile_load(&prof, line);
		snprintf(img, sizeof(img), "image:%s%s", STORE_IMG_PREFIX, line);
		if (prof.base[0] && strcmp(prof.base, img))
			continue;

		/* An app row, or a box of the Debian or the AppImage lane
		 * (`deb.<package>`, `appimage.<id>`, which no row names) that
		 * is not a throwaway's. A runtime's applications directory is
		 * whatever Debian's libraries dropped there and is not this
		 * desktop's business. */
		if (store_try_box(line))
			continue;
		if (store_lane_box(line)) {
			if (extract_entries(line, root) == 0)
				n++;
			continue;
		}
		if (!p || strcmp(p->kind, "app"))
			continue;
		/* A command-only row, or one whose launcher is a written entry
		 * (Surf), may have no applications directory to copy and is
		 * still a box to write for: extract_entries made its
		 * directory, and genlaunchers takes its `cmd` and entry rows. */
		{
			char cmds[1][64];

			if (extract_entries(line, root) == 0 ||
			    cat_cmds(line, cmds, 1) > 0 ||
			    launcher_entry_rows(line) > 0)
				n++;
		}
	}
	if (n)
		cmd_genlaunchers(root, NULL, 1, 1, verbose);
	else
		cmd_genlaunchers(NULL, NULL, 1, 0, verbose);

	{
		KbArgv rm = {0};
		kb_argv_add(&rm, "rm");
		kb_argv_add(&rm, "-rf");
		kb_argv_add(&rm, root);
		kb_argv_addf(&rm, "%s.parents", root);
		kb_argv_end(&rm);
		kb_run(&rm);
	}
	return n;
}

/* ── install ───────────────────────────────────────────────────────────── */

/*
 * ROOM FOR THE BUILD, ASKED BEFORE IT STARTS. A build that fills its
 * filesystem fails part-way with apt's or podman's sentence about a write,
 * and on a live session the filesystem is the RAM overlay: the whole session
 * then runs out of memory to write to, with nothing having said so first.
 *
 * THE ESTIMATE IS EVERY ROW `chain` HOLDS: the caller passes the rows it
 * builds, from the first out-of-date one up (first_stale), each counted in
 * full even when an older image of it is here, since that image stays until
 * the build has ended (drop_replaced). A row's `meta` size is what its
 * image adds over its parent's — measured with du for a base and a runtime,
 * summed from apt's Installed-Size for an application (testing/catsizes.py)
 * — and the build holds the downloaded packages beside the unpacked ones and
 * then commits a copy of the layer, so it counts twice. The estimate is only
 * as honest as those figures: one that undershoots lets a build start that
 * then fills the overlay at its commit. Installed-Size leaves out what the
 * packages' maintainer scripts write (byte-compiled Python, a JVM's class
 * archive, regenerated icon, font and MIME caches, which the layer holds as
 * whole copies of its parent's), so every row still to build adds
 * STORE_ROW_SLACK on top. A row with no size counts STORE_ROW_FLOOR, which is
 * what one measured on trixie (a base and rt-gtk under Mousepad took 692 MB
 * together).
 */
#define STORE_ROW_FLOOR (384ULL << 20)
#define STORE_ROW_SLACK (128ULL << 20)

static int store_room(const CatPack *const *chain, int n, const char *id)
{
	char dir[MAX_LINE];
	unsigned long long need = 0, have;

	for (int i = 0; i < n; i++)
		need += chain[i]->bytes ? 2 * chain[i]->bytes + STORE_ROW_SLACK
					: STORE_ROW_FLOOR;
	if (!need)
		return 0;
	podman_storage_dir(dir, sizeof(dir));
	have = fs_free_bytes(dir);
	if (!have || have >= need)
		return 0;
	fprintf(stderr, "  %s: not enough room — the build needs about %s and "
		"%s is free where podman keeps its images", id,
		kb_human_size(need), kb_human_size(have));
	if (fs_in_memory(dir))
		fprintf(stderr, ", which on this live session is the memory "
			"overlay: everything the session writes shares it. "
			"Install it on an installed system, on a live session "
			"with a persistent store (kdos persist), or on a machine "
			"with more memory");
	fputs("\n", stderr);
	return -1;
}

/*
 * INSTALLED IS AN ANSWER, NOT A FAILURE. A box called `box` over the store's
 * own image of the same name is what an install makes, so asking again — a
 * second `kdos app install`, a group naming an application already there,
 * `--pending` run twice — says so and succeeds: 1. A box of that name over
 * anything else is somebody's own box, and the install stops rather than
 * build an image it cannot then create the box for: -1, said. No such box:
 * 0. `what` is how the install names it.
 */
static int store_have_box(const char *box, const char *what)
{
	Profile have;
	char want[sizeof(have.base)];

	if (!box_exists(box))
		return 0;
	profile_load(&have, box);
	snprintf(want, sizeof(want), "image:%s%s", STORE_IMG_PREFIX, box);
	if (strcmp(have.base, want)) {
		fprintf(stderr, "  %s: a box called %s exists over %s, not the "
			"store's image; `kdos-box remove %s` first\n", what,
			box, have.base[0] ? have.base : "another base", box);
		return -1;
	}
	printf("==> %s is already installed\n", what);
	fflush(stdout);
	return 1;
}

/*
 * THE LICENCE IS SAID BEFORE ANYTHING IS DOWNLOADED, for a row whose `about`
 * names one. A proprietary row's line says what that means here: the
 * software comes from its vendor, onto this computer, under the vendor's
 * licence, and KDOS neither hosts nor passes it on. The line is indented and
 * not a `==>` line, so a surface's meter, which counts those, is not moved
 * by it.
 */
static void store_say_licence(const char *id)
{
	char lic[256], who[128];

	if (cat_about(id, lic, sizeof(lic), who, sizeof(who)) != 0 || !lic[0])
		return;
	if (cat_proprietary(id)) {
		const char *terms = strchr(lic, '=');

		printf("    %s is proprietary software. It is downloaded from "
		       "%s onto this computer under %s licence%s%s; KDOS does "
		       "not host or redistribute it.\n", id,
		       who[0] ? who : "its vendor", who[0] ? "its" : "the "
		       "vendor's", terms ? ", " : "", terms ? terms + 1 : "");
	} else
		printf("    %s: licence %s%s%s\n", id, lic,
		       who[0] ? ", from " : "", who);
	fflush(stdout);
}

int store_install(const char *id, int dry)
{
	const CatPack *chain[CAT_CHAIN_MAX];
	char nd[8][CAT_ID_MAX], dig[CAT_CHAIN_MAX][65];
	char old[CAT_CHAIN_MAX][96];
	KbArgv a = {0};
	int n, nneed;

	n = cat_chain(id, chain);
	if (n < 0) {
		fprintf(stderr, "  %s: no chain — a parent is missing from the "
				"catalogue\n", id);
		return -1;
	}
	if (store_chain_digests(chain, n, dig) != 0) {
		fprintf(stderr, "  %s: a row of its chain has no Containerfile — "
			"a catalogue word it names is not one a build can "
			"carry\n", id);
		return -1;
	}

	if (!dry) {
		int have = store_have_box(id, id);

		if (have)
			return have > 0 ? 0 : -1;
	}

	/* A data row an application is useless without arrives with it, or the
	 * Start menu offers a launcher onto an empty database. */
	nneed = cat_needs(id, nd, 8);
	for (int i = 0; i < nneed; i++)
		if (!row_built(nd[i]) && store_install(nd[i], dry) != 0)
			fprintf(stderr, "  %s: its data row %s did not build\n",
				id, nd[i]);
	if (!dry) {
		int first = first_stale(chain, n, dig);

		if (store_room(chain + first, n - first, id) != 0)
			return -1;
	}
	store_say_licence(id);

	{
		int rc = build_from_stale(chain, n, dig, old, id, dry);

		drop_replaced(chain, n, old);
		if (rc != 0)
			return -1;
	}
	if (dry)
		return 0;

	/*
	 * The box, over the top image.
	 *
	 * THE ENVIRONMENT IS NOT A PROFILE KEY AND IS NOT BAKED INTO THE
	 * IMAGE. The launch path reads the catalogue for it, the same way the
	 * pack lane reads pack metadata — see the env block in main.c. An
	 * image `ENV` could not carry the one value that names `$HOME`, and a
	 * profile key would be a second place a variable can be set.
	 */
	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, id);
	kb_argv_addf(&a, "base=image:%s%s", STORE_IMG_PREFIX, id);
	/*
	 * A ROW'S GRANT IS ITS BOX'S FROM THE START. An Electron program keeps
	 * its logins in the Secret Service and refuses to start, or loses
	 * them, without it; the `grant` rows say so for the row, and the
	 * profile then carries it like a grant given by hand, which
	 * `kdos-box profile <id> grant=` takes back.
	 */
	{
		char grant[128];

		if (cat_grant(id, grant, sizeof(grant)) == 0)
			kb_argv_addf(&a, "grant=%s", grant);
	}
	kb_argv_end(&a);
	{
		char why[512];

		if (run_last_line(&a, why, sizeof(why)) != 0) {
			fprintf(stderr, "  %s: the image built and the box did "
				"not: %s\n", id, why);
			return -1;
		}
	}

	store_launchers(0);
	printf("==> %s installed\n", id);
	fflush(stdout);
	return 0;
}

int store_install_many(const char *const *ids, int n, int dry)
{
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char err[256];
	int nw, failed = 0;

	/* Line-buffered, so a surface reading this pipe sees each step as it
	 * happens rather than in one burst at exit. */
	setvbuf(stdout, NULL, _IOLBF, 0);
	g_ndone = 0;

	nw = cat_expand(ids, n, want, CAT_MAX_PACKS, err, sizeof(err));
	if (nw < 0) {
		fprintf(stderr, "kdos-appbox: %s\n", err);
		return 1;
	}
	for (int i = 0; i < nw; i++)
		if (store_install(want[i], dry) != 0)
			failed++;
	if (failed)
		fprintf(stderr, "%d of %d did not install\n", failed, nw);
	return failed;
}

/* ── uninstall ─────────────────────────────────────────────────────────── */

/*
 * A RUNTIME IMAGE IS KEPT WHILE ANY REMAINING BOX'S CHAIN NAMES IT, and that
 * question is asked of the CATALOGUE rather than of podman: a dangling-image
 * sweep cannot tell a runtime nothing uses yet from one whose only application
 * is mid-install. A `deb.<P>` or `appimage.<id>` box has no catalogue row, so it is asked about
 * as the chain of the row its image is built on (store_deb_parent()):
 * without it, a Debian box would leave its runtime and the base looking
 * unused.
 */
static int still_wanted(const char *img_id, const char *dropped)
{
	char boxes[1 << 16] = "";
	KbArgv a = {0};
	char *line, *save;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "ps");
	kb_argv_add(&a, "--all");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Names}}");
	kb_argv_end(&a);
	if (kb_run_capture(&a, boxes, sizeof(boxes)) != 0)
		return 1;	/* cannot tell: keep it */

	for (line = strtok_r(boxes, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		const CatPack *chain[CAT_CHAIN_MAX];
		char on[CAT_ID_MAX];
		int n;

		if (!strcmp(line, dropped))
			continue;
		if (store_lane_box(line))
			store_deb_parent(line, on, sizeof(on));
		else
			kb_strlcpy(on, line, sizeof(on));
		n = cat_chain(on, chain);
		for (int i = 0; i < n; i++)
			if (!strcmp(chain[i]->id, img_id))
				return 1;
	}
	return 0;
}

/*
 * THE BOX GOES BEFORE ITS IMAGE: STOPPED, THEN REMOVED. `exists` is what
 * `podman container exists` returned for it, 0 or 1.
 *
 * A box outlives its application's last window — it stops on its own later —
 * and `kdos-box remove` refuses a running one, so the stop sequence runs
 * first, and an uninstall right after quitting the app goes through. A box
 * installed and never started, or one an earlier `kdos-box remove` took the
 * container of, has a profile and no container; `kdos-box remove --purge`
 * deletes that profile, kept or not, without which `kdos-box list` keeps
 * listing the box as `not created` after its app is gone. A box with a
 * container keeps its profile, as `kdos-box remove` does. Returns 0 when the
 * box is gone; otherwise it has said why, and the uninstall stops.
 */
static int drop_box(const char *box, int exists)
{
	KbArgv a = {0};

	if (exists == 1) {
		char *pp = profile_path(box);
		int had = kb_path_exists(pp);

		free(pp);
		if (!had)
			return 0;
	} else if (box_stop_many(&box, 1, 10) != 0) {
		fprintf(stderr, "kdos-appbox: %s did not stop\n", box);
		return 1;
	}
	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "remove");
	kb_argv_add(&a, box);
	if (exists == 1)
		kb_argv_add(&a, "--purge");
	kb_argv_end(&a);
	return kb_run_tty(&a) != 0;
}

/*
 * THE KEPT BASE IS SAID AT REMOVE TIME. The base image and the image it is
 * built FROM stay when the last box over them goes: they are every chain's
 * floor, and the next install would otherwise build them again. The three
 * lines name both and the command that gives the space back, so the space a
 * removal leaves taken is not a surprise in `podman images`. Said only when
 * the base image is there; its size is podman's for the base, which counts
 * the layers of the image below it, and is left out when podman cannot say.
 */
static void say_kept_base(const CatPack *base)
{
	char img[CAT_ID_MAX + sizeof(STORE_IMG_PREFIX)];
	char sz[64] = "", about[96] = "";
	const char *from = base->image[0] ? base->image : STORE_BASE_IMAGE;
	KbArgv a = {0};

	snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, base->id);
	if (!image_exists(img))
		return;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "image");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Size}}");
	kb_argv_add(&a, img);
	kb_argv_end(&a);
	if (kb_run_capture(&a, sz, sizeof(sz)) == 0) {
		char *end;
		unsigned long long b = strtoull(sz, &end, 10);

		if (end != sz && b > 0) {
			if (b >= 1000000000ULL)
				snprintf(about, sizeof(about), " (about %.1f GB "
					 "together)", b / 1e9);
			else
				snprintf(about, sizeof(about), " (about %llu MB "
					 "together)", (b + 500000) / 1000000);
		}
	}
	printf("    kept %s and %s%s,\n"
	       "    the floor of every store application; to give the space back:\n"
	       "    podman rmi %s %s\n",
	       img, from, about, img, from);
}

int store_uninstall(const char *id)
{
	const CatPack *chain[CAT_CHAIN_MAX];
	KbArgv q = {0};
	int n, rc;

	/* An image still holding a container cannot be removed, so a box that
	 * refused to go ends the uninstall here; kdos-box has said why. Any
	 * status of `podman container exists` but 0 (a container) and 1 (none)
	 * is a podman that could not tell, and the uninstall stops before an
	 * image is touched. */
	kb_argv_add(&q, "podman");
	kb_argv_add(&q, "container");
	kb_argv_add(&q, "exists");
	kb_argv_add(&q, id);
	kb_argv_end(&q);
	rc = kb_run(&q);
	if (rc != 0 && rc != 1) {
		fprintf(stderr, "kdos-appbox: podman could not say whether %s "
			"has a container (podman container exists exited %d); "
			"%s was not uninstalled\n", id, rc, id);
		return rc;
	}
	/* Nothing to remove is said as such: no container and no image of the
	 * application's own is an id that is not installed, and "removed"
	 * there would report work that was never done. The profile does not
	 * count: `kdos-box remove` keeps it on purpose, so an application
	 * removed once still has one, and a second removal would otherwise
	 * delete that kept profile and report the application removed again.
	 * The profile is left as it is. It is not a failure: a group's removal
	 * names every member, installed or not, and the outcome asked for —
	 * the application absent — holds. */
	if (rc == 1) {
		char img[CAT_ID_MAX + sizeof(STORE_IMG_PREFIX)];

		snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, id);
		if (!image_exists(img)) {
			printf("==> %s is not installed\n", id);
			return 0;
		}
	}
	if (drop_box(id, rc) != 0) {
		fprintf(stderr, "kdos-appbox: %s was not uninstalled\n", id);
		return 1;
	}

	n = cat_chain(id, chain);
	/* The application's own image first, then any runtime above the base
	 * that nothing else needs. The base itself is never removed: it is
	 * every chain's floor and about 550 MB, and the next install would
	 * build it again. When no remaining box stands on it, the uninstall
	 * says it was kept and how to give it back. The application's image
	 * is gone already when the `kdos-box remove --purge` above released
	 * it, and the runtimes are still looked at then. */
	for (int i = n - 1; i >= 1; i--) {
		KbArgv r = {0};
		char img[CAT_ID_MAX + sizeof(STORE_IMG_PREFIX)];

		if (i < n - 1 && still_wanted(chain[i]->id, id))
			break;
		snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, chain[i]->id);
		if (i == n - 1 && !image_exists(img))
			continue;
		kb_argv_add(&r, "podman");
		kb_argv_add(&r, "rmi");
		kb_argv_addf(&r, "%s%s", STORE_IMG_PREFIX, chain[i]->id);
		kb_argv_end(&r);
		if (kb_run(&r) != 0)
			break;
		printf("    removed %s%s\n", STORE_IMG_PREFIX, chain[i]->id);
	}
	if (n > 0 && !still_wanted(chain[0]->id, id))
		say_kept_base(chain[0]);

	/* The table, the mime cache and the shims are written whole, so this
	 * regenerates from what REMAINS rather than removing one entry. */
	store_launchers(0);
	printf("==> %s removed\n", id);
	return 0;
}

int store_uninstall_many(const char *const *ids, int n)
{
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char err[256];
	int nw, failed = 0;

	setvbuf(stdout, NULL, _IOLBF, 0);
	nw = cat_expand(ids, n, want, CAT_MAX_PACKS, err, sizeof(err));
	if (nw < 0) {
		fprintf(stderr, "kdos-appbox: %s\n", err);
		return 1;
	}
	for (int i = 0; i < nw; i++)
		if (store_uninstall(want[i]) != 0)
			failed++;
	return failed;
}

/* ── the Debian lane ───────────────────────────────────────────────────── */

/*
 * `deb:<package>`: one Debian package, no catalogue row, for Discover's
 * Debian lane. The box is `deb.<P>` over the image `kdos/deb.<P>`, which is
 * that package installed on top of the runtime deb_runtime() chooses for it
 * (or the `base` row), where <P> is the package with each `+` written `_`: a
 * box name has no `+` and a Debian package name has no `_`, so no two
 * packages share a box. Discover names the box by the same rule
 * (Kdos::boxNameForDebian), and its meter counts the lines an install
 * prints: one per row of the chain, the package's image, and the closing
 * `==> deb:<package> installed`.
 *
 * THE NAME IS CHECKED BEFORE IT MEANS ANYTHING. It reaches apt-get's
 * argument list inside a Containerfile RUN line, so a name outside Debian's
 * own policy (^[a-z0-9][a-z0-9.+-]{0,62}$) is refused with nothing changed.
 */
static int deb_name(const char *spec, char *pkg, size_t pn, char *box,
		    size_t bn)
{
	const char *p = spec + 4;
	size_t len = strlen(p);

	if (strncmp(spec, "deb:", 4) || len < 1 || len > 63 || len >= pn)
		return -1;
	for (size_t i = 0; i < len; i++) {
		char c = p[i];
		int ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
			 (i && (c == '.' || c == '+' || c == '-'));
		if (!ok)
			return -1;
	}
	kb_strlcpy(pkg, p, pn);
	snprintf(box, bn, STORE_DEB_PREFIX "%s", p);
	for (char *c = box; *c; c++)
		if (*c == '+')
			*c = '_';
	return 0;
}

/*
 * THE RUNTIME A DEBIAN PACKAGE IS BUILT ON, read from what installing it
 * pulls in. A package on the bare base draws with whatever its toolkit finds
 * there, which is no platform theme and no Breeze GTK theme: a Qt program in
 * Qt's built-in light palette, a GTK one in Adwaita under every accent. The
 * runtimes carry exactly those pieces, so the package goes on the one its
 * toolkit needs, in the order a package that pulls several needs them:
 *
 *   KDE Frameworks 5       rt-qt   (plasma-integration is Qt 6 only, so a
 *                                   Frameworks 5 program takes qgtk3's
 *                                   route, as Okteta does; one that also
 *                                   pulls a Frameworks 6 library through a
 *                                   helper is still one)
 *   KDE Frameworks 6       rt-kde
 *   Qt 5 or Qt 6 widgets   rt-qt
 *   GTK 3 or GTK 4         rt-gtk
 *   none of these          base
 *
 * `sim` is `apt-get install -s` output; its `Inst <package> (…)` lines name
 * everything the install would add over the base. A runtime the catalogue
 * does not carry is no choice, and the package goes on the base.
 */
static int sim_installs(const char *sim, const char *prefix)
{
	size_t pl = strlen(prefix);

	for (const char *l = sim; l && *l; l = strchr(l, '\n'), l = l ? l + 1 : l)
		if (!strncmp(l, "Inst ", 5) && !strncmp(l + 5, prefix, pl))
			return 1;
	return 0;
}

static const char *deb_runtime_of(const char *sim)
{
	static const struct {
		const char *rt;
		const char *pulls[4];
	} pick[] = {
		{ "rt-qt",  { "libkf5", NULL } },
		{ "rt-kde", { "libkf6", NULL } },
		{ "rt-qt",  { "libqt5widgets5", "libqt6widgets6", NULL } },
		{ "rt-gtk", { "libgtk-3-0", "libgtk-4-1", NULL } },
	};

	for (size_t i = 0; i < sizeof(pick) / sizeof(*pick); i++) {
		if (!cat_find(pick[i].rt))
			continue;
		for (int k = 0; pick[i].pulls[k]; k++)
			if (sim_installs(sim, pick[i].pulls[k]))
				return pick[i].rt;
	}
	return "base";
}

/*
 * The simulation runs in the built base image, in a container of its own
 * that this function removes again: an `apt-get update` against the base's
 * own pinned sources, then `apt-get install -s`. Every word is an argument
 * of its own, never a shell line, and the package name has already passed
 * deb_name(). A simulation that cannot run (no network, no base image yet on
 * a dry run) chooses the base and says so: the package then works, drawn
 * without the session's theme.
 */
static const char *deb_runtime(const char *pkg)
{
	char cid[256] = "";
	char *sim;
	const char *rt = "base";
	KbArgv a = {0}, u = {0}, s = {0}, r = {0};

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "run");
	kb_argv_add(&a, "-d");
	kb_argv_add(&a, "--rm");
	kb_argv_add(&a, STORE_IMG_PREFIX "base");
	kb_argv_add(&a, "sleep");
	kb_argv_add(&a, "600");
	kb_argv_end(&a);
	if (kb_run_capture(&a, cid, sizeof(cid)) != 0 || !cid[0]) {
		printf("    %s: the runtime could not be chosen, so it goes on "
		       "the base\n", pkg);
		return rt;
	}
	cid[strcspn(cid, "\r\n")] = 0;

	sim = kb_calloc(1, 1 << 20);
	kb_argv_add(&u, "podman");
	kb_argv_add(&u, "exec");
	kb_argv_add(&u, cid);
	kb_argv_add(&u, "apt-get");
	kb_argv_add(&u, "-qq");
	kb_argv_add(&u, "update");
	kb_argv_end(&u);
	kb_argv_add(&s, "podman");
	kb_argv_add(&s, "exec");
	kb_argv_add(&s, cid);
	kb_argv_add(&s, "apt-get");
	kb_argv_add(&s, "install");
	kb_argv_add(&s, "-s");
	kb_argv_add(&s, "--no-install-recommends");
	kb_argv_add(&s, pkg);
	kb_argv_end(&s);
	if (kb_run(&u) == 0 && kb_run_capture(&s, sim, 1 << 20) == 0)
		rt = deb_runtime_of(sim);
	else
		printf("    %s: apt could not say what it pulls in, so it goes "
		       "on the base\n", pkg);
	free(sim);

	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rm");
	kb_argv_add(&r, "-f");
	kb_argv_add(&r, cid);
	kb_argv_end(&r);
	kb_run(&r);
	return rt;
}

/* Build every row of `chain` this machine does not have current yet
 * (build_from_stale), once there is room for them, and offer the images
 * they replaced to `podman rmi` (drop_replaced). */
static int build_chain(const CatPack *const *chain, int n, const char *spec,
		       int dry)
{
	char dig[CAT_CHAIN_MAX][65], old[CAT_CHAIN_MAX][96];
	int rc;

	if (store_chain_digests(chain, n, dig) != 0) {
		fprintf(stderr, "  %s: a row of its chain has no Containerfile\n",
			spec);
		return -1;
	}
	if (!dry) {
		int first = first_stale(chain, n, dig);

		if (store_room(chain + first, n - first, spec) != 0)
			return -1;
	}
	rc = build_from_stale(chain, n, dig, old, spec, dry);
	drop_replaced(chain, n, old);
	return rc;
}

/*
 * The Debian lane's chain: the chain of the row `on` (the runtime deb_runtime()
 * chose, or the base), and over it a row of the lane's own that no catalogue
 * line names, the one package. `top` holds that row and `pkg` its package
 * list, so both outlive the call. Returns the chain's length with the top row
 * last, or -1 when the catalogue has no chain for `on`.
 */
static int deb_chain(const char *pkg, const char *box, const char *on,
		     CatPack *top, const CatPack *chain[CAT_CHAIN_MAX])
{
	int n = cat_chain(on, chain);

	if (n < 1 || n >= CAT_CHAIN_MAX)
		return -1;
	memset(top, 0, sizeof(*top));
	kb_strlcpy(top->id, box, sizeof(top->id));
	kb_strlcpy(top->kind, "app", sizeof(top->kind));
	kb_strlcpy(top->parent, chain[n - 1]->id, sizeof(top->parent));
	top->packages = (char *)pkg;
	chain[n] = top;
	return n + 1;
}

/* `deb.<package>` or `appimage.<id>`: a box whose image no catalogue row
 * describes and which names its own parent. */
int store_lane_box(const char *box)
{
	return !strncmp(box, STORE_DEB_PREFIX, sizeof(STORE_DEB_PREFIX) - 1) ||
	       !strncmp(box, STORE_APPIMAGE_PREFIX,
			sizeof(STORE_APPIMAGE_PREFIX) - 1);
}

int store_try_box(const char *box)
{
	const char *t = strrchr(box, '.');

	return t && !strncmp(t, ".tw", 3) && t[3] &&
	       strspn(t + 3, "0123456789") == strlen(t + 3);
}

void store_image_label(const char *box, const char *label, char *out, size_t n)
{
	KbArgv a = {0};
	char buf[3 * 4096 + 2];

	out[0] = 0;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "image");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--format");
	kb_argv_addf(&a, "{{index .Labels \"%s\"}}", label);
	kb_argv_addf(&a, "%s%s", STORE_IMG_PREFIX, box);
	kb_argv_end(&a);
	if (kb_run_capture(&a, buf, sizeof(buf)) != 0 ||
	    !strcmp(buf, "<no value>"))
		return;
	if (!strncmp(label, APPIMAGE_LABEL, sizeof(APPIMAGE_LABEL) - 1))
		appimage_label_decode(buf);
	kb_strlcpy(out, buf, n);
}

/* The row a lane box's image was built on, from the image's own label,
 * written as it is built. An image without the label is on the base. */
void store_deb_parent(const char *box, char *out, size_t n)
{
	char buf[CAT_ID_MAX + 8];

	kb_strlcpy(out, "base", n);
	store_image_label(box, STORE_PARENT_LABEL, buf, sizeof(buf));
	if (buf[0] && cat_find(buf))
		kb_strlcpy(out, buf, n);
}

int store_deb_install(const char *spec, int dry)
{
	char pkg[64], box[80];
	const CatPack *chain[CAT_CHAIN_MAX];
	const char *rt;
	KbArgv a = {0};

	if (deb_name(spec, pkg, sizeof(pkg), box, sizeof(box)) != 0) {
		fprintf(stderr, "kdos-appbox: '%s' is not deb:<a Debian package "
				"name>\n", spec);
		return 1;
	}
	if (!dry) {
		int have = store_have_box(box, spec);

		if (have)
			return have > 0 ? 0 : 1;
	}
	int n = cat_chain("base", chain);
	if (n < 1) {
		fprintf(stderr, "kdos-appbox: the catalogue has no `base` row to "
				"install %s on\n", pkg);
		return 1;
	}
	if (build_chain(chain, n, spec, dry) != 0)
		return 1;

	/* The runtime is asked of the built base, so a dry run on a machine
	 * that has none previews the base alone. */
	rt = dry && !row_built("base") ? "base" : deb_runtime(pkg);
	if (strcmp(rt, "base")) {
		printf("    %s is built on %s\n", pkg, rt);
		fflush(stdout);
		n = cat_chain(rt, chain);
		if (n < 1) {
			fprintf(stderr, "  %s: %s has no chain in the "
				"catalogue\n", spec, rt);
			return 1;
		}
		if (build_chain(chain, n, spec, dry) != 0)
			return 1;
	}
	{
		char dig[CAT_CHAIN_MAX][65], old[1][96] = {""};
		CatPack top;
		int rc;

		n = deb_chain(pkg, box, rt, &top, chain);
		if (n < 2 || store_chain_digests(chain, n, dig) != 0) {
			fprintf(stderr, "  %s: %s has no chain in the "
				"catalogue\n", spec, rt);
			return 1;
		}
		if (!dry)
			image_id(box, old[0], sizeof(old[0]));
		rc = build_one(&top, chain[n - 2], dig[n - 1], 0, dry);
		drop_replaced(chain + n - 1, 1, old);
		if (rc != 0) {
			fprintf(stderr, "  %s: %s%s did not build\n", spec,
				STORE_IMG_PREFIX, box);
			return 1;
		}
	}
	if (dry)
		return 0;
	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, box);
	kb_argv_addf(&a, "base=image:%s%s", STORE_IMG_PREFIX, box);
	kb_argv_end(&a);
	{
		char why[512];

		if (run_last_line(&a, why, sizeof(why)) != 0) {
			fprintf(stderr, "  %s: the image built and the box did "
				"not: %s\n", spec, why);
			return 1;
		}
	}
	store_launchers(0);
	printf("==> %s installed\n", spec);
	fflush(stdout);
	return 0;
}

/* A lane box gone: its container, its image, and the runtimes that nothing
 * else needs. `spec` is how a person names it. */
static int lane_uninstall(const char *spec, const char *box)
{
	char on[CAT_ID_MAX];
	KbArgv q = {0}, r = {0};
	int rc;

	kb_argv_add(&q, "podman");
	kb_argv_add(&q, "container");
	kb_argv_add(&q, "exists");
	kb_argv_add(&q, box);
	kb_argv_end(&q);
	rc = kb_run(&q);
	if (rc != 0 && rc != 1) {
		fprintf(stderr, "kdos-appbox: podman could not say whether %s "
			"has a container; %s was not uninstalled\n", box, spec);
		return 1;
	}
	/* Installed is a container or the package's own image, never the kept
	 * profile, as in store_uninstall. */
	if (rc == 1) {
		char img[CAT_ID_MAX + 32 + sizeof(STORE_IMG_PREFIX)];

		snprintf(img, sizeof(img), "%s%s", STORE_IMG_PREFIX, box);
		if (!image_exists(img)) {
			printf("==> %s is not installed\n", spec);
			return 0;
		}
	}
	if (drop_box(box, rc) != 0) {
		fprintf(stderr, "kdos-appbox: %s was not uninstalled\n", spec);
		return 1;
	}
	/* The row the image stands on is read off the image, so before it
	 * goes. */
	store_deb_parent(box, on, sizeof(on));
	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rmi");
	kb_argv_addf(&r, "%s%s", STORE_IMG_PREFIX, box);
	kb_argv_end(&r);
	if (kb_run(&r) == 0)
		printf("    removed %s%s\n", STORE_IMG_PREFIX, box);
	/* Then its runtimes that nothing else needs, top-down, as in
	 * store_uninstall; the base is kept and the last box over it going
	 * says so. */
	{
		const CatPack *chain[CAT_CHAIN_MAX];
		int n = cat_chain(on, chain);

		for (int i = n - 1; i >= 1; i--) {
			KbArgv x = {0};

			if (still_wanted(chain[i]->id, box))
				break;
			kb_argv_add(&x, "podman");
			kb_argv_add(&x, "rmi");
			kb_argv_addf(&x, "%s%s", STORE_IMG_PREFIX, chain[i]->id);
			kb_argv_end(&x);
			if (kb_run(&x) != 0)
				break;
			printf("    removed %s%s\n", STORE_IMG_PREFIX,
			       chain[i]->id);
		}
		if (n > 0 && !still_wanted(chain[0]->id, box))
			say_kept_base(chain[0]);
	}
	store_launchers(0);
	printf("==> %s removed\n", spec);
	return 0;
}

int store_deb_uninstall(const char *spec)
{
	char pkg[64], box[80];

	if (deb_name(spec, pkg, sizeof(pkg), box, sizeof(box)) != 0) {
		fprintf(stderr, "kdos-appbox: '%s' is not deb:<a Debian package "
				"name>\n", spec);
		return 1;
	}
	return lane_uninstall(spec, box);
}

/* ── the AppImage lane ─────────────────────────────────────────────────── */

/*
 * `appimage:<path>` is a file to install and `appimage:<id>` an installed
 * one; a `/` tells them apart, which no id holds. The box is `appimage.<id>`
 * over the image `kdos/appimage.<id>`, which is the file's payload unpacked
 * over the row rt-appimage (appimage.c).
 *
 * The chain is that row's and, over it, a row of the lane's own that no
 * catalogue line names: its `packages` field carries the file's SHA-256,
 * which is what its Containerfile, and so its digest, is made from. `top`
 * and `sha` outlive the call.
 */
static int appimage_chain(const char *box, const char *sha, CatPack *top,
			  const CatPack *chain[CAT_CHAIN_MAX])
{
	int n = cat_chain(STORE_APPIMAGE_ROW, chain);

	if (n < 1 || n >= CAT_CHAIN_MAX || strlen(sha) != 64 ||
	    strspn(sha, "0123456789abcdef") != 64)
		return -1;
	memset(top, 0, sizeof(*top));
	kb_strlcpy(top->id, box, sizeof(top->id));
	kb_strlcpy(top->kind, "app", sizeof(top->kind));
	kb_strlcpy(top->parent, STORE_APPIMAGE_ROW, sizeof(top->parent));
	top->packages = (char *)sha;
	chain[n] = top;
	return n + 1;
}

/* `appimage:<id>` to its box; -1 for anything else. */
static int appimage_box(const char *spec, char *box, size_t n)
{
	if (strncmp(spec, "appimage:", 9) || !appimage_id_ok(spec + 9))
		return -1;
	snprintf(box, n, STORE_APPIMAGE_PREFIX "%s", spec + 9);
	return 0;
}

static int appimage_bad_spec(const char *spec)
{
	fprintf(stderr, "kdos-appbox: '%s' is not appimage:<an installed "
		"AppImage's id> — `kdos-appbox appimage list` names them\n",
		spec);
	return 1;
}

int store_appimage_build(const char *box, const AppImage *ai, const char *ctx,
			 int dry, char replaced[96])
{
	const CatPack *chain[CAT_CHAIN_MAX];
	char dig[CAT_CHAIN_MAX][65], cf[16384];
	BuildExtra x = { ctx, ai->name, ai->version, ai->path, 1 };
	CatPack top;
	int n = cat_chain(STORE_APPIMAGE_ROW, chain), rc;

	replaced[0] = 0;
	if (n < 1) {
		fprintf(stderr, "kdos-appbox: the catalogue has no `"
			STORE_APPIMAGE_ROW "` row to run an AppImage on\n");
		return 1;
	}
	/*
	 * THE RUNTIME IS DEBIAN'S AND COMES FROM THE NETWORK, ONCE. Without a
	 * way out its build fails after minutes of retries with apt's
	 * sentence about a name that did not resolve, so a computer that is
	 * offline is told first.
	 */
	if (!dry) {
		if (store_chain_digests(chain, n, dig) != 0)
			return 1;
		if (first_stale(chain, n, dig) < n && !appimage_online()) {
			fprintf(stderr, "  the system AppImages run on here is "
				"not on this computer yet, or a KDOS update "
				"changed it since. It has to be downloaded, "
				"and this computer is offline: connect it and "
				"try again\n");
			return 1;
		}
	}
	if (build_chain(chain, n, ai->name, dry) != 0)
		return 1;
	n = appimage_chain(box, ai->sha256, &top, chain);
	if (n < 2 || store_chain_digests(chain, n, dig) != 0 ||
	    appimage_containerfile(box, STORE_APPIMAGE_ROW, ai->sha256, ai, cf,
				   sizeof(cf)) != 0) {
		fprintf(stderr, "  %s: its image has no Containerfile\n",
			ai->name);
		return 1;
	}
	/* A compressed payload opens to about three times the file. */
	top.bytes = 3 * ai->size;
	if (!dry) {
		if (store_room(chain + n - 1, 1, ai->name) != 0)
			return 1;
		image_id(box, replaced, 96);
	}
	rc = build_image(box, cf, dig[n - 1], &x, 0, dry);
	if (rc != 0) {
		fprintf(stderr, "  %s: %s%s did not build\n", ai->name,
			STORE_IMG_PREFIX, box);
		return 1;
	}
	return 0;
}

/*
 * A NEWER FILE OF AN INSTALLED APPLICATION REPLACES IT: the image is built
 * first, so a file that does not build leaves the old application as it was,
 * then the box is made again over it with its profile and its home kept. The
 * same file again is already installed. An application that is open is not
 * replaced: its box would be stopped under it, and what it has not saved lost.
 * That is asked before the build and again after it, which takes minutes.
 *
 * A NEW BOX GETS A HOME OF ITS OWN, a network namespace that reaches the
 * internet and none of this computer's own ports, and none of its devices but
 * the graphics card: nobody has checked the program. `shared` is the person
 * saying it may use their files; the settings page changes any of it later.
 */
int store_appimage_install(const char *spec, const char *sha256, int shared,
			   int dry)
{
	char why[512], ctx[MAX_LINE], box[CAT_ID_MAX], real[4096];
	char name[sizeof(((AppImage *)0)->name)];
	const char *arg = spec + 9;
	char old[1][96];
	AppImage ai;
	KbArgv a = {0};
	int have, rc;

	if (strncmp(spec, "appimage:", 9) || !strchr(arg, '/')) {
		fprintf(stderr, "kdos-appbox: '%s' is not appimage:<path>, and "
			"the path needs a / in it\n", spec);
		return 1;
	}
	{
		char *r = realpath(arg, NULL);

		if (!r || strlen(r) >= sizeof(real)) {
			fprintf(stderr, "  %s: %s\n", arg, strerror(errno));
			free(r);
			return 1;
		}
		kb_strlcpy(real, r, sizeof(real));
		free(r);
	}
	if (!dry) {
		printf("    reading %s\n", kb_basename(real));
		fflush(stdout);
	}
	if (appimage_stage(real, sha256, &ai, ctx, sizeof(ctx), why,
			   sizeof(why)) != 0) {
		fprintf(stderr, "  %s: %s\n", kb_basename(real), why);
		return 1;
	}
	kb_strlcpy(ai.path, real, sizeof(ai.path));
	snprintf(box, sizeof(box), STORE_APPIMAGE_PREFIX "%s", ai.id);
	have = !dry && box_exists(box);
	if (have) {
		char old[65];
		Profile p;

		profile_load(&p, box);
		snprintf(why, sizeof(why), "image:%s%s", STORE_IMG_PREFIX, box);
		if (strcmp(p.base, why)) {
			fprintf(stderr, "  %s: a box called %s exists over %s, "
				"not an AppImage's; `kdos-box remove %s` first\n",
				ai.name, box, p.base, box);
			appimage_unstage(ctx);
			return 1;
		}
		store_image_label(box, APPIMAGE_LABEL "sha256", old,
				  sizeof(old));
		if (!strcmp(old, ai.sha256)) {
			printf("==> appimage:%s is already installed\n", ai.id);
			appimage_unstage(ctx);
			return 0;
		}
		if (running_in_box(box, box)) {
			fprintf(stderr, "  %s: it is open. Close it, then try "
				"again\n", ai.name);
			appimage_unstage(ctx);
			return 1;
		}
		printf("    it replaces the installed %s and keeps its files\n",
		       ai.name);
		fflush(stdout);
	}
	rc = store_appimage_build(box, &ai, ctx, dry, old[0]);
	appimage_unstage(ctx);
	if (rc != 0 || dry)
		return rc;

	if (have && running_in_box(box, box)) {
		image_back(box, old[0]);
		fprintf(stderr, "  %s: it was opened meanwhile, and is still "
			"the old application. Close it, then try again\n",
			ai.name);
		return 1;
	}
	if (have && drop_box(box, 0) != 0) {
		image_back(box, old[0]);
		fprintf(stderr, "  %s: the image built and the box did not stop; "
			"it is still the old application\n", ai.name);
		return 1;
	}
	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, box);
	kb_argv_addf(&a, "base=image:%s%s", STORE_IMG_PREFIX, box);
	if (!have) {
		/* The title is at most 80 bytes of one line, which
		 * appimage_text() and the field's size make it. */
		kb_strlcpy(name, ai.name, sizeof(name));
		kb_argv_addf(&a, "title=%s", name);
		kb_argv_addf(&a, "home=%s", shared ? "shared" : "private");
		kb_argv_add(&a, "devices=private");
		kb_argv_add(&a, "ipc=private");
		kb_argv_add(&a, "network=private");
		/* A profile an earlier one left behind hands on no grant. */
		kb_argv_add(&a, "grant=");
	}
	kb_argv_end(&a);
	rc = run_last_line(&a, why, sizeof(why));
	/* Only now: until the old box is gone podman keeps its image. */
	{
		CatPack top = {0};
		const CatPack *row = &top;

		kb_strlcpy(top.id, box, sizeof(top.id));
		drop_replaced(&row, 1, old);
	}
	if (rc != 0) {
		fprintf(stderr, "  %s: the image built and the box did not: %s\n",
			ai.name, why);
		return 1;
	}
	store_launchers(0);
	printf("==> appimage:%s installed\n", ai.id);
	fflush(stdout);
	return 0;
}

int store_appimage_command(const char *box, char *out, size_t n, char *id,
			   size_t in, int *terminal)
{
	char root[MAX_LINE], dir[MAX_LINE + CAT_ID_MAX + 2];
	int rc;

	snprintf(root, sizeof(root), "%s/kdos-try-%ld", kb_runtime_dir(),
		 (long)getpid());
	snprintf(dir, sizeof(dir), "%s/%s", root, box);
	rc = kb_mkdir_p(root) == 0 && extract_entries(box, root) == 0
		? launcher_command(dir, box, out, n, id, in, terminal) : -1;
	kb_rmtree(root);
	snprintf(dir, sizeof(dir), "%s.parents", root);
	kb_rmtree(dir);
	return rc;
}

void store_appimage_try_rm(const char *tw)
{
	KbArgv r = {0};

	throwaway_drop(tw);
	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rmi");
	kb_argv_addf(&r, STORE_IMG_PREFIX "%s", tw);
	kb_argv_end(&r);
	kb_run(&r);
}

void store_appimage_sweep(void)
{
	KbArgv a = {0};
	KbBuf out = {0};
	char *l, *save;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "image");
	kb_argv_add(&a, "list");
	kb_argv_add(&a, "--filter");
	kb_argv_add(&a, "label=" APPIMAGE_LABEL "sha256");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Repository}}");
	kb_argv_end(&a);
	if (kb_run_capture_buf(&a, &out) != 0) {
		kb_buf_free(&out);
		return;
	}
	for (l = out.p ? strtok_r(out.p, "\n", &save) : NULL; l;
	     l = strtok_r(NULL, "\n", &save)) {
		const char *box = strrchr(l, '/'), *t = strrchr(l, '.');
		long pid;

		box = box ? box + 1 : l;
		if (!store_try_box(box) || !box_name_ok(box))
			continue;
		pid = strtol(t + 3, NULL, 10);
		if (pid < 2 || kill((pid_t)pid, 0) == 0 || errno != ESRCH)
			continue;
		store_appimage_try_rm(box);
	}
	kb_buf_free(&out);
}

int store_appimage_uninstall(const char *spec)
{
	char box[CAT_ID_MAX], *h, *home;
	int rc;

	if (appimage_box(spec, box, sizeof(box)) != 0)
		return appimage_bad_spec(spec);
	rc = lane_uninstall(spec, box);
	h = profile_home(box);
	home = kb_path_join(h, "home");
	if (!rc && kb_is_dir(home))
		printf("    its own files are kept in %s;\n"
		       "    `kdos-box remove %s --purge --data` deletes them\n",
		       home, box);
	free(home);
	free(h);
	return rc;
}

/* ── update ────────────────────────────────────────────────────────────── */

/*
 * AN UPDATE BUILDS AGAIN EVERY ROW FROM THE FIRST OUT-OF-DATE ONE UP, and
 * makes the box again over the new top image, keeping its profile.
 *
 * WHICH ROWS: the first row, base-first, whose image's digest is not its
 * row's (store_chain_digests), and every row above it, since each is built
 * FROM the one below. A row whose download follows its publisher's newest
 * release is built again even when its digest matches, with podman's layer
 * cache off for it, since the same RUN line would otherwise be answered from
 * the cache with the old download.
 *
 * THE BOX IS TOUCHED ONLY ONCE EVERY IMAGE HAS BUILT. A build that fails
 * leaves the box as it was, on its old image, which a rebuilt tag does not
 * move; the box is then stopped, removed with its profile kept
 * (`kdos-box remove`), and made again over the new image, which reads that
 * profile. The files the application wrote are under the box's home and are
 * not in the image, so they stay.
 *
 * THE OLD IMAGES GO LAST (drop_replaced), top first, and podman keeps what
 * another box still on an old runtime uses.
 */

/* A row whose download is its publisher's newest release — a GitHub release,
 * an unpinned URL, a vendor's apt repository or an unpinned `bin` row —
 * which no digest can show to have moved. */
static int follows_release(const char *id)
{
	CatSource src;
	CatBin b;
	int k = cat_source(id, &src);

	return k == CAT_SRC_GITHUB || k == CAT_SRC_REPO ||
	       (k == CAT_SRC_URL && !src.sha256[0]) ||
	       (cat_bin(id, &b) == 0 && !b.sha256[0]);
}

static int update_chain(const char *label, const CatPack *chain[], int n,
			int dry)
{
	char dig[CAT_CHAIN_MAX][65], old[CAT_CHAIN_MAX][96];
	const char *box = chain[n - 1]->id;
	int first, vendor;
	KbArgv a = {0};

	if (store_chain_digests(chain, n, dig) != 0) {
		fprintf(stderr, "  %s: a row of its chain has no Containerfile\n",
			label);
		return -1;
	}
	first = first_stale(chain, n, dig);
	vendor = follows_release(box);
	if (first == n && !vendor) {
		printf("==> %s is up to date\n", label);
		return 0;
	}
	if (first == n)
		first = n - 1;
	if (dry) {
		for (int i = 0; i < n; i++)
			printf("    %s%s %s\n", STORE_IMG_PREFIX, chain[i]->id,
			       i < first ? "is current" : "is built again");
		return 0;
	}
	if (store_room(chain + first, n - first, label) != 0)
		return -1;
	for (int i = 0; i < n; i++) {
		old[i][0] = 0;
		if (i < first) {
			printf("    %s%s is already here\n", STORE_IMG_PREFIX,
			       chain[i]->id);
			fflush(stdout);
			continue;
		}
		image_id(chain[i]->id, old[i], sizeof(old[i]));
		if (build_one(chain[i], i ? chain[i - 1] : NULL, dig[i],
			      vendor && i == n - 1, 0) != 0) {
			fprintf(stderr, "  %s: %s did not build; the box is as it "
				"was\n", label, chain[i]->id);
			return -1;
		}
	}
	if (box_exists(box) && drop_box(box, 0) != 0) {
		fprintf(stderr, "  %s: the images built and the box did not stop; "
			"it is still on the old image\n", label);
		return -1;
	}
	kb_argv_add(&a, "kdos-box");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, box);
	kb_argv_addf(&a, "base=image:%s%s", STORE_IMG_PREFIX, box);
	kb_argv_end(&a);
	{
		char why[512];

		if (run_last_line(&a, why, sizeof(why)) != 0) {
			fprintf(stderr, "  %s: the images built and the box did "
				"not: %s — `kdos-box create %s base=image:%s%s` "
				"makes it again\n", label, why, box,
				STORE_IMG_PREFIX, box);
			return -1;
		}
	}
	drop_replaced(chain, n, old);
	store_launchers(0);
	printf("==> %s updated\n", label);
	fflush(stdout);
	return 0;
}

/* A box this store made over its own image: a container, and a profile that
 * names that image or no base at all. A box moved onto an imported pack is
 * the pack lane's to update. */
static int store_box(const char *box)
{
	Profile prof;
	char img[sizeof(prof.base)];

	if (!box_exists(box))
		return 0;
	profile_load(&prof, box);
	snprintf(img, sizeof(img), "image:%s%s", STORE_IMG_PREFIX, box);
	return !prof.base[0] || !strcmp(prof.base, img);
}

/* The Debian lane's package, out of its box name: `_` back to `+`, which no
 * Debian package name holds. */
static void deb_pkg_of(const char *box, char *pkg, size_t n)
{
	kb_strlcpy(pkg, box + sizeof(STORE_DEB_PREFIX) - 1, n);
	for (char *c = pkg; *c; c++)
		if (*c == '_')
			*c = '+';
}

static int update_one(const char *id, int dry, int named)
{
	const CatPack *chain[CAT_CHAIN_MAX];
	char pkg[64], box[80], label[96], on[CAT_ID_MAX], sha[65];
	CatPack top;
	int n;

	if (!strncmp(id, "deb:", 4)) {
		if (deb_name(id, pkg, sizeof(pkg), box, sizeof(box)) != 0) {
			fprintf(stderr, "kdos-appbox: '%s' is not deb:<a Debian "
				"package name>\n", id);
			return -1;
		}
		store_deb_parent(box, on, sizeof(on));
		n = deb_chain(pkg, box, on, &top, chain);
	} else if (!strncmp(id, "appimage:", 9)) {
		if (appimage_box(id, box, sizeof(box)) != 0)
			return -appimage_bad_spec(id);
		if (!box_exists(box)) {
			printf("==> %s is not installed\n", id);
			return named ? -1 : 0;
		}
		store_image_label(box, APPIMAGE_LABEL "sha256", sha,
				  sizeof(sha));
		n = appimage_chain(box, sha, &top, chain);
	} else {
		kb_strlcpy(box, id, sizeof(box));
		n = cat_chain(id, chain);
	}
	if (n < 1) {
		fprintf(stderr, "  %s: no chain — a parent is missing from the "
			"catalogue\n", id);
		return -1;
	}
	if (!store_box(box)) {
		printf("==> %s is not installed\n", id);
		return named ? -1 : 0;
	}
	kb_strlcpy(label, id, sizeof(label));
	return update_chain(label, chain, n, dry);
}

/*
 * EVERY STORE BOX, as `catalogue --updates` and `update --all` see them: the
 * catalogue's application boxes, the Debian lane's `deb.<package>` ones and
 * the AppImages' `appimage.<id>` ones. `fn` gets the id a person would name —
 * the catalogue id, deb:<package> or appimage:<id> — and the chain.
 *
 * AN APPIMAGE IS OUT OF DATE WHEN THE RUNTIME UNDER IT IS. Nothing here asks
 * its publisher for a newer one: that is a newer file, opened by a person.
 */
static int each_store_box(int (*fn)(const char *id, const CatPack *chain[],
				   int n, void *ctx), void *ctx)
{
	char boxes[1 << 16] = "";
	KbArgv a = {0};
	char *line, *save;
	int rc = 0;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "ps");
	kb_argv_add(&a, "--all");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{.Names}}");
	kb_argv_end(&a);
	if (kb_run_capture(&a, boxes, sizeof(boxes)) != 0)
		return -1;
	for (line = strtok_r(boxes, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		const CatPack *chain[CAT_CHAIN_MAX];
		char id[96], pkg[64], on[CAT_ID_MAX], sha[65];
		CatPack top;
		int n;

		if (store_try_box(line))
			continue;

		if (!strncmp(line, STORE_DEB_PREFIX,
			     sizeof(STORE_DEB_PREFIX) - 1)) {
			deb_pkg_of(line, pkg, sizeof(pkg));
			snprintf(id, sizeof(id), "deb:%s", pkg);
			store_deb_parent(line, on, sizeof(on));
			n = deb_chain(pkg, line, on, &top, chain);
		} else if (!strncmp(line, STORE_APPIMAGE_PREFIX,
				    sizeof(STORE_APPIMAGE_PREFIX) - 1)) {
			snprintf(id, sizeof(id), "appimage:%.63s",
				 line + sizeof(STORE_APPIMAGE_PREFIX) - 1);
			store_image_label(line, APPIMAGE_LABEL "sha256", sha,
					  sizeof(sha));
			n = appimage_chain(line, sha, &top, chain);
		} else {
			const CatPack *p = cat_find(line);

			if (!p || strcmp(p->kind, "app"))
				continue;
			kb_strlcpy(id, line, sizeof(id));
			n = cat_chain(line, chain);
		}
		if (n < 1 || !store_box(line))
			continue;
		if (fn(id, chain, n, ctx) != 0)
			rc = -1;
	}
	return rc;
}

/* `catalogue --updates`: `<id> TAB <the top image's digest, or -> TAB <the
 * catalogue's>`, one line per store box with any image of its chain out of
 * date — the same question `update` asks (first_stale). The top label alone
 * is not the answer: an application installed over a runtime image that was
 * already out of date carries today's digest on an image built FROM the old
 * runtime. */
static int print_stale(const char *id, const CatPack *chain[], int n,
		       void *ctx)
{
	char dig[CAT_CHAIN_MAX][65], have[96];

	(void)ctx;
	if (store_chain_digests(chain, n, dig) != 0)
		return 0;
	if (first_stale(chain, n, dig) == n)
		return 0;
	image_digest(chain[n - 1]->id, have, sizeof(have));
	printf("%s\t%s\t%s\n", id, have[0] ? have : "-", dig[n - 1]);
	return 0;
}

int store_list_updates(void)
{
	return each_store_box(print_stale, NULL) == 0 ? 0 : 1;
}

/* `update --all`: every store box whose digest moved, and every one whose
 * download follows its publisher's newest release. */
struct listed {
	int dry, seen;
};

static int update_listed(const char *id, const CatPack *chain[], int n,
			 void *ctx)
{
	struct listed *l = ctx;
	char dig[CAT_CHAIN_MAX][65];

	if (store_chain_digests(chain, n, dig) != 0)
		return -1;
	if (first_stale(chain, n, dig) == n &&
	    !follows_release(chain[n - 1]->id))
		return 0;
	l->seen++;
	return update_chain(id, chain, n, l->dry);
}

int store_update_many(const char *const *ids, int n, int all, int dry)
{
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char err[256];
	int nw, failed = 0;

	setvbuf(stdout, NULL, _IOLBF, 0);
	if (all) {
		struct listed l = { dry, 0 };

		if (each_store_box(update_listed, &l) != 0)
			failed++;
		if (!failed && !l.seen)
			printf("==> every application is up to date\n");
		return failed;
	}
	for (int i = 0; i < n; i++) {
		if (!strncmp(ids[i], "deb:", 4) ||
		    !strncmp(ids[i], "appimage:", 9)) {
			if (update_one(ids[i], dry, 1) != 0)
				failed++;
			continue;
		}
		nw = cat_expand(&ids[i], 1, want, CAT_MAX_PACKS, err,
				sizeof(err));
		if (nw < 0) {
			fprintf(stderr, "kdos-appbox: %s\n", err);
			failed++;
			continue;
		}
		/* A group names what it holds, installed or not: a member that
		 * is not here is said, not failed. */
		for (int k = 0; k < nw; k++)
			if (update_one(want[k], dry, !cat_group_find(ids[i])) != 0)
				failed++;
	}
	if (failed)
		fprintf(stderr, "%d did not update\n", failed);
	return failed;
}

/* One installed AppImage, as Discover and `kdos app list` read it. */
static int list_appimage(const char *id, const CatPack *chain[], int n,
			 void *ctx)
{
	KbBuf *j = ctx;
	const char *box = chain[n - 1]->id;
	char name[128], version[APPIMAGE_VERSION_MAX], source[4096];

	if (strncmp(id, "appimage:", 9))
		return 0;
	store_image_label(box, APPIMAGE_LABEL "name", name, sizeof(name));
	store_image_label(box, APPIMAGE_LABEL "version", version,
			  sizeof(version));
	store_image_label(box, APPIMAGE_LABEL "source", source, sizeof(source));
	kb_buf_printf(j, "%s{\"spec\":", j->n > 1 ? "," : "");
	json_text(j, id);
	kb_buf_str(j, ",\"box\":");
	json_text(j, box);
	kb_buf_str(j, ",\"name\":");
	json_text(j, name[0] ? name : id + 9);
	kb_buf_str(j, ",\"version\":");
	json_text(j, version);
	kb_buf_str(j, ",\"sha256\":");
	json_text(j, chain[n - 1]->packages);
	kb_buf_str(j, ",\"source\":");
	json_text(j, source);
	kb_buf_str(j, "}");
	return 0;
}

int store_appimage_list(void)
{
	KbBuf j = {0};
	char err[256];
	int rc;

	if (cat_load(NULL, err, sizeof(err)) != 0)
		kb_die("%s", err);
	kb_buf_str(&j, "[");
	rc = each_store_box(list_appimage, &j);
	kb_buf_str(&j, "]\n");
	fputs(j.p, stdout);
	kb_buf_free(&j);
	return rc == 0 ? 0 : 1;
}

/* ── export ────────────────────────────────────────────────────────────── */

/*
 * A SET, AS SIGNED PACKS IN ONE FILE.
 *
 * WHY PACKS AND NOT `podman save`. A store install is unsigned content from
 * somebody else's registry; a pack is installed through kdos-packd, which
 * hashes its payload against the pack's own footer and checks a signature
 * block when the pack carries one. The packs built here carry none, so the
 * footer hash catches a damaged file and not a tampered one: whoever can
 * rewrite the payload can rewrite the footer. It is the only route to
 * software on a machine with no network.
 *
 * `podman export` AND NOT THE OVERLAY STORE. An image's own content is spread
 * across its layers and only the export flattens them — the same reason the
 * base row is exported rather than read as a diff. It also means no overlay
 * whiteout and no `trusted.overlay.*` xattr is in play, which is the one thing
 * that would force this to run as root.
 *
 * `kdos-pack build` AND NOT mkfs.erofs FOLLOWED BY `assemble`. The build verb
 * already runs mkfs with the reproducible flag set, and a second copy of that
 * list is a second answer to how a pack is made. Its --force-uid=1000 is what
 * lets this run unprivileged: a box runs `--userns keep-id`, so the process
 * inside it is uid 1000 and a tree owned by real root is one it can create
 * nothing in.
 */

/*
 * The SELECTION manifest. Flat and commentable because the set is meant to be
 * diffed and hand-edited; a format only this program can write is one nobody
 * can correct when an id is wrong.
 */

/* One id line, unless the manifest already has it. An id both named and held
 * by a picked group, or held by two, is listed once, under the first group
 * that holds it; listed twice, an import stages and installs the same pack
 * twice. Every line ends in a newline and the header comes first, so an id
 * line is always "\n<id>\n". */
static int sel_add_id(char *out, size_t outn, const char *id)
{
	size_t len = strlen(id);

	for (const char *p = strchr(out, '\n'); p; p = strchr(p + 1, '\n'))
		if (!strncmp(p + 1, id, len) && p[1 + len] == '\n')
			return 1;
	return addf(out, outn, "%s\n", id);
}

int store_selection(const char *const *ids, int n, const char *catver,
		    char *out, size_t outn)
{
	char date[32];
	time_t now = time(NULL);
	struct tm tm;

	if (!out || outn == 0)
		return -1;
	out[0] = 0;
	gmtime_r(&now, &tm);
	strftime(date, sizeof(date), "%Y-%m-%d", &tm);

	if (!addf(out, outn,
		  "# kdos app set \xc2\xb7 exported %s \xc2\xb7 catalogue %s\n"
		  "#\n"
		  "# One id per line. A `group` line records what was PICKED and the\n"
		  "# ids under it are what that group held on the day, so a group\n"
		  "# whose membership changed later still imports the software this\n"
		  "# archive actually carries.\n", date, catver ? catver : "unknown"))
		return -1;
	for (int i = 0; i < n; i++) {
		const CatGroup *g = cat_group_find(ids[i]);

		if (!g)
			continue;
		if (!addf(out, outn, "group %s\n", ids[i]))
			return -1;
		for (int m = 0; m < g->nmember; m++)
			if (!sel_add_id(out, outn, g->members[m]))
				return -1;
	}
	for (int i = 0; i < n; i++)
		if (!cat_group_find(ids[i]) && !sel_add_id(out, outn, ids[i]))
			return -1;
	return 0;
}

/* Skips blanks, `#` comments and `group` lines — a group line records what was
 * picked; the id lines are what is installed. */
int store_selection_parse(const char *text, char out[][CAT_ID_MAX], int max)
{
	char *copy, *line, *save;
	int n = 0;

	if (!text)
		return -1;
	copy = kb_strdup(text);
	for (line = strtok_r(copy, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char *p = line;

		while (*p == ' ' || *p == '\t')
			p++;
		if (!*p || *p == '#' || !strncmp(p, "group ", 6))
			continue;
		p[strcspn(p, " \t\r")] = 0;
		if (n < max)
			kb_strlcpy(out[n++], p, CAT_ID_MAX);
	}
	free(copy);
	return n;
}

/* Flatten one built image into a directory. */
static int flatten(const char *id, const char *dir)
{
	char cid[256] = "";
	KbArgv a = {0};
	int rc;

	if (kb_mkdir_p(dir) != 0)
		return -1;
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "create");
	kb_argv_addf(&a, "%s%s", STORE_IMG_PREFIX, id);
	kb_argv_add(&a, "/bin/true");
	kb_argv_end(&a);
	if (kb_run_capture(&a, cid, sizeof(cid)) != 0 || !cid[0])
		return -1;
	cid[strcspn(cid, "\r\n")] = 0;
	{
		KbArgv e = {0};
		/* `dir` is already a runtime path plus an id; the tarball path
		 * is that plus a suffix. */
		char sh[MAX_LINE + CAT_ID_MAX + 64];

		/* `podman export | tar -x` is the flatten. kb_run takes no
		 * pipeline, so the export goes to a file and tar reads it —
		 * one more temporary and no shell. */
		snprintf(sh, sizeof(sh), "%s/.export.tar", dir);
		kb_argv_add(&e, "podman");
		kb_argv_add(&e, "export");
		kb_argv_add(&e, "-o");
		kb_argv_add(&e, sh);
		kb_argv_add(&e, cid);
		kb_argv_end(&e);
		rc = kb_run(&e);
		if (rc == 0) {
			KbArgv t = {0};
			kb_argv_add(&t, "tar");
			kb_argv_add(&t, "-xf");
			kb_argv_add(&t, sh);
			kb_argv_add(&t, "-C");
			kb_argv_add(&t, dir);
			kb_argv_end(&t);
			rc = kb_run(&t);
		}
		unlink(sh);
	}
	{
		KbArgv r = {0};
		kb_argv_add(&r, "podman");
		kb_argv_add(&r, "rm");
		kb_argv_add(&r, cid);
		kb_argv_end(&r);
		kb_run(&r);
	}
	return rc;
}

/*
 * THE CATALOGUE'S ROWS TRAVEL WITH THE PACK. An exported pack is a flattened
 * stack read by the pack lane, which asks the pack's own metadata and never
 * the catalogue: the stack's `env` rows are what pack_env() exports at a
 * launch, a data row's `graft`/`boxgraft` are what kdos-packd lands, and
 * `needs` and `cmd` are recorded for `kdos-pack info` to print. Written
 * only where kpk_meta_valid() allows them — grafts on a data pack, commands
 * never on one — or kdos-pack refuses the build.
 */
static int write_meta(const CatPack *p, const char *path)
{
	KbBuf m = {0};
	int data = !strcmp(p->kind, "data");
	int rc;

	kb_buf_printf(&m, "id          = %s\n", p->id);
	kb_buf_printf(&m, "kind        = %s\n", p->kind);
	kb_buf_printf(&m, "version     = %ld\n", (long)time(NULL));
	kb_buf_printf(&m, "release     = 1\n");
	/* `name` is written only when it differs from the id: the id already
	 * names the pack, and a `name` that repeats it says nothing more. */
	if (strcmp(p->name, p->id))
		kb_buf_printf(&m, "name        = %s\n", p->name);
	if (p->tagline[0])
		kb_buf_printf(&m, "summary     = %s\n", p->tagline);
	if (data) {
		char from[16][256], to[16][256];
		int ng;

		ng = cat_grafts(p->id, 0, from, to, 16);
		for (int i = 0; i < ng; i++)
			kb_buf_printf(&m, "graft       = %s %s\n", from[i],
				      to[i]);
		ng = cat_grafts(p->id, 1, from, to, 16);
		for (int i = 0; i < ng; i++)
			kb_buf_printf(&m, "boxgraft    = %s %s\n", from[i],
				      to[i]);
	} else {
		char env[PACK_ENV_MAX][256], cmds[16][64];
		char needs[8][CAT_ID_MAX];
		int ne = cat_env(p->id, env, PACK_ENV_MAX);
		int nc = cat_cmds(p->id, cmds, 16);
		int nn = cat_needs(p->id, needs, 8);

		for (int i = 0; i < ne; i++)
			kb_buf_printf(&m, "env         = %s\n", env[i]);
		for (int i = 0; i < nc; i++)
			kb_buf_printf(&m, "command     = %s\n", cmds[i]);
		for (int i = 0; i < nn; i++)
			kb_buf_printf(&m, "needs       = %s\n", needs[i]);
	}
	rc = kb_write_all(path, m.p, m.n);
	kb_buf_free(&m);
	return rc;
}

int store_export(const char *out, const char *const *ids, int n)
{
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char root[MAX_LINE], err[256], sel[8192];
	KbArgv a = {0};
	int nw, made = 0;

	setvbuf(stdout, NULL, _IOLBF, 0);
	nw = cat_expand(ids, n, want, CAT_MAX_PACKS, err, sizeof(err));
	if (nw < 0) {
		fprintf(stderr, "kdos-appbox: %s\n", err);
		return 1;
	}
	snprintf(root, sizeof(root), "%s/kdos-export-%u", kb_runtime_dir(),
		 (unsigned)getpid());
	kb_mkdir_p(root);

	for (int i = 0; i < nw; i++) {
		const CatPack *p = cat_find(want[i]);
		/* BOUND THE ID TO WHAT AN ID IS. `want` is a 2-D array, so a
		 * row of it is a string a compiler must assume runs to the end
		 * of the whole thing; copying it out once says the truth and
		 * sizes every path below for a real id. */
		char id[CAT_ID_MAX];
		char dir[MAX_LINE + CAT_ID_MAX + 32];
		char meta[MAX_LINE + CAT_ID_MAX + 32];
		char kpack[MAX_LINE + CAT_ID_MAX + 32];
		KbArgv b = {0};

		if (!p)
			continue;
		kb_strlcpy(id, want[i], sizeof(id));
		if (!row_built(id)) {
			fprintf(stderr, "  %s: not installed here — skipped\n",
				id);
			continue;
		}
		printf("==> flattening %s\n", id);
		snprintf(dir, sizeof(dir), "%s/%s.root", root, id);
		if (flatten(id, dir) != 0) {
			fprintf(stderr, "  %s: could not export its image\n",
				id);
			continue;
		}
		snprintf(meta, sizeof(meta), "%s/%s.meta", root, id);
		snprintf(kpack, sizeof(kpack), "%s/%s.kpack", root, id);
		if (write_meta(p, meta) != 0)
			continue;

		printf("==> packing %s\n", id);
		kb_argv_add(&b, "kdos-pack");
		kb_argv_add(&b, "build");
		kb_argv_add(&b, dir);
		kb_argv_add(&b, meta);
		kb_argv_add(&b, kpack);
		kb_argv_end(&b);
		if (kb_run(&b) != 0) {
			fprintf(stderr, "  %s: kdos-pack could not build it\n",
				id);
			continue;
		}
		unlink(meta);
		{
			KbArgv rm = {0};
			kb_argv_add(&rm, "rm");
			kb_argv_add(&rm, "-rf");
			kb_argv_add(&rm, dir);
			kb_argv_end(&rm);
			kb_run(&rm);
		}
		made++;
	}
	if (!made) {
		fprintf(stderr, "kdos-appbox: nothing to export\n");
		return 1;
	}

	/* The manifest, then the index, then the tar. */
	store_selection(ids, n, cat_version(), sel, sizeof(sel));
	{
		char selp[MAX_LINE + 32];
		snprintf(selp, sizeof(selp), "%s/SELECTION", root);
		kb_write_all(selp, sel, strlen(sel));
	}

	/*
	 * `kdos-pack index --sign` when a key is readable, and WITHOUT one
	 * otherwise — plainly said, so nobody is left thinking it was signed
	 * when it was not. Import stages a signed index beside the packs, and
	 * kdos-packd accepts a pack whose hash a signed index it trusts lists;
	 * an unsigned index is not staged, and a pack built here carries no
	 * signature block, so it is installed as unsigned and logged so.
	 */
	kb_argv_add(&a, "kdos-pack");
	kb_argv_add(&a, "index");
	kb_argv_add(&a, root);
	{
		const char *key = getenv("KDOS_PACK_KEY");
		if (key && *key && kb_path_exists(key)) {
			kb_argv_add(&a, "--sign");
			kb_argv_add(&a, key);
		} else {
			printf("==> no signing key (KDOS_PACK_KEY) — the index "
			       "is UNSIGNED, and an import treats these packs "
			       "as unsigned\n");
		}
	}
	kb_argv_end(&a);
	if (kb_run(&a) != 0) {
		fprintf(stderr, "kdos-appbox: could not index the set\n");
		return 1;
	}

	{
		KbArgv t = {0};
		kb_argv_add(&t, "tar");
		kb_argv_add(&t, "-cf");
		kb_argv_add(&t, out);
		kb_argv_add(&t, "-C");
		kb_argv_add(&t, root);
		kb_argv_add(&t, ".");
		kb_argv_end(&t);
		if (kb_run(&t) != 0) {
			fprintf(stderr, "kdos-appbox: could not write %s\n", out);
			return 1;
		}
	}
	{
		KbArgv rm = {0};
		kb_argv_add(&rm, "rm");
		kb_argv_add(&rm, "-rf");
		kb_argv_add(&rm, root);
		kb_argv_end(&rm);
		kb_run(&rm);
	}
	printf("==> %s: %d application(s)\n", out, made);
	return 0;
}

/* ── import ────────────────────────────────────────────────────────────── */

/*
 * EVERYTHING AN IMPORT PUTS IN THE STAGING DIRECTORY CARRIES ITS TAG: the
 * name of the directory it unpacks into, `kdos-import-XXXXXX`, which mkdtemp
 * made unique. The packs are staged as `<tag>.<id>.kpack` and the index as
 * `<tag>.PACKAGES`, so two imports never stage under one name, and what a
 * killed import left is found by its tag alone (store_import_sweep).
 */
#define IMPORT_PREFIX "kdos-import-"
#define IMPORT_HELD ".held"

static char import_tag[32];

static void staged_name(char *out, size_t n, const char *base)
{
	snprintf(out, n, "%s.%s", import_tag, base);
}

/*
 * EVERY PACK GOES THROUGH kdos-packd's `install`, which hashes its payload
 * against its own footer and checks a signature block when the pack carries
 * one — so a damaged pack is refused rather than installed. The packs
 * `export` builds carry no signature block of their own: a set exported with
 * a key is covered by its signed index, which store_import stages beside
 * them, and a set exported without one has only the footer hash, which does
 * not catch a pack whose payload and footer were rewritten together. A pack
 * in the store is not hashed again at mount.
 *
 * THE DAEMON IS HANDED A FILENAME IN ITS OWN STAGING DIRECTORY AND NEVER A
 * PATH. That is the rule the whole daemon is built on and it is what keeps
 * something reachable from `wheel` from being `mount /dev/sda2 /etc`.
 *
 * A PACK THE DAEMON REFUSES IS NAMED AND SKIPPED. The rest of the archive
 * still imports: one bad member is not a reason to refuse software that
 * verified perfectly.
 */
static int stage_and_install(const char *file, const char *index,
			     char *idout, size_t idn)
{
	char *staging, *dst;
	char req[512], msg[512] = "", name[256];
	const char *base;
	int rc;

	staging = kb_path_join(pack_store(), "staging");
	base = kb_basename(file);
	staged_name(name, sizeof(name), base);
	dst = kb_path_join(staging, name);
	free(staging);

	/* The set unpacks inside the staging directory (store_import), so
	 * staging a pack is a rename on one filesystem; a copy is the
	 * fallback for a file that is elsewhere. */
	if (rename(file, dst) != 0 && kb_copy_file(file, dst) != 0) {
		fprintf(stderr, "  %s: cannot stage it (is kdos-packd "
				"running?)\n", base);
		free(dst);
		return -1;
	}
	if (index)
		snprintf(req, sizeof(req), "install %s %s", name, index);
	else
		snprintf(req, sizeof(req), "install %s", name);
	rc = packd_ask(req, msg, sizeof(msg));
	if (rc != 0) {
		unlink(dst);
		free(dst);
		fprintf(stderr, "  %s: %s\n", base,
			msg[0] ? msg : "kdos-packd is not running");
		return -1;
	}
	free(dst);
	/* `install` answered `<id> <version>`; the id is what a box's base
	 * names. */
	kb_strlcpy(idout, strtok(msg, " \t\n"), idn);
	return 0;
}

/*
 * A DATA PACK IS GRAFTED, NOT BOXED. kdos-packd refuses to compose one into a
 * root filesystem, so a box made over it would never start; what makes it
 * reach a program is its `graft`/`boxgraft` lines, which the daemon lands on
 * `graft <id>`. The kind is read back from `info` rather than from the
 * catalogue, because the pack is what was installed and the catalogue may not
 * be the one it was exported from. Answers 1 for a data pack (grafted or
 * not), 0 for any other.
 */
static int graft_if_data(const char *id)
{
	char req[256], info[8192], msg[512];
	char *line, *save;
	int data = 0;

	snprintf(req, sizeof(req), "info %s", id);
	if (packd_ask(req, info, sizeof(info)) != 0)
		return 0;
	for (line = strtok_r(info, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		if (!strncmp(line, "kind", 4) && strstr(line, "= data")) {
			data = 1;
			break;
		}
	}
	if (!data)
		return 0;
	snprintf(req, sizeof(req), "graft %s", id);
	if (packd_ask(req, msg, sizeof(msg)) == 0)
		printf("  %s\n", msg);
	else
		fprintf(stderr, "  %s: installed, not grafted: %s\n", id,
			msg[0] ? msg : "kdos-packd is not running");
	return 1;
}

/*
 * THE SET'S INDEX GOES INTO STAGING WITH ITS PACKS, under a name this import
 * owns. A pack whose hash a signed index lists is accepted on that signature,
 * and staged alone every pack of a signed set would be installed as unsigned,
 * so each `install` names the index (`<tag>.PACKAGES`, its signature beside
 * it as `<tag>.PACKAGES.sig`). The daemon reads only an index a request
 * names: another import, or a single `kdos-box import`, running meanwhile is
 * judged on its own index or none. Only a signed index is staged — an
 * unsigned one vouches for nothing — and it is taken away when the import
 * ends.
 */
static const char *const index_files[2] = { "PACKAGES", "PACKAGES.sig" };

static void index_name(char *out, size_t n, int sig)
{
	staged_name(out, n, sig ? "PACKAGES.sig" : "PACKAGES");
}

static void unstage_index(void)
{
	char *staging = kb_path_join(pack_store(), "staging");

	for (int i = 0; i < 2; i++) {
		char name[64], *p;

		index_name(name, sizeof(name), i);
		p = kb_path_join(staging, name);
		unlink(p);
		free(p);
	}
	free(staging);
}

/* Answers 1 with `name` set to the staged index, or 0 with none staged. */
static int stage_index(const char *root, char *name, size_t n)
{
	char *staging;
	int ok = 1;

	for (int i = 0; i < 2 && ok; i++) {
		char *src = kb_path_join(root, index_files[i]);
		ok = kb_path_exists(src);
		free(src);
	}
	if (!ok)
		return 0;
	staging = kb_path_join(pack_store(), "staging");
	for (int i = 0; i < 2 && ok; i++) {
		char dname[64], *src, *dst;

		index_name(dname, sizeof(dname), i);
		src = kb_path_join(root, index_files[i]);
		dst = kb_path_join(staging, dname);
		ok = kb_copy_file(src, dst) == 0;
		free(src);
		free(dst);
	}
	free(staging);
	if (!ok) {
		unstage_index();
		return 0;
	}
	index_name(name, n, 0);
	return 1;
}

/*
 * A SET UNPACKS BESIDE THE STORE IT INSTALLS INTO, AND ONLY WHAT IS ASKED
 * FOR. The members are read from the archive's listing and extracted by
 * name: its SELECTION when no id was given, its index and signature, and the
 * pack of each id wanted. They land in a directory of the pack store's
 * staging directory, made with a name nobody can have chosen first, which is
 * on the filesystem the packs are installed to: a set the size of the
 * runtime directory's tmpfs imports, and each pack is staged by a rename.
 * An import that returns removes that directory and everything it staged; one
 * that is killed leaves them, on disk and across reboots, until the sweep
 * below runs.
 *
 * `want` names a member without its directory; the archive `export` writes
 * spells each `./<name>`, and either spelling is taken. Appends each member
 * found to `found` (NUL-separated, as tar reads it back).
 */
static int set_member(const char *list, const char *want, KbBuf *found)
{
	size_t wl = strlen(want);

	for (const char *l = list; l && *l;) {
		size_t len = strcspn(l, "\n");
		const char *nm = l;
		size_t nl = len;

		if (nl > 2 && nm[0] == '.' && nm[1] == '/') {
			nm += 2;
			nl -= 2;
		}
		if (nl == wl && !strncmp(nm, want, wl)) {
			kb_buf_add(found, l, len);
			kb_buf_add(found, "", 1);
			return 1;
		}
		l += len + (l[len] == '\n');
	}
	return 0;
}

static int set_extract(const char *archive, const char *root,
		       const KbBuf *members)
{
	KbArgv t = {0};

	if (!members->n)
		return 0;
	kb_argv_add(&t, "tar");
	kb_argv_add(&t, "-x");
	kb_argv_add(&t, "-f");
	kb_argv_add(&t, archive);
	kb_argv_add(&t, "-C");
	kb_argv_add(&t, root);
	kb_argv_add(&t, "--no-wildcards");
	kb_argv_add(&t, "--null");
	kb_argv_add(&t, "--verbatim-files-from");
	kb_argv_add(&t, "-T");
	kb_argv_add(&t, "-");
	kb_argv_end(&t);
	return kb_run_feed(&t, members->p, members->n);
}

/*
 * WHAT A KILLED IMPORT LEFT IS TAKEN BACK BY THE NEXT IMPORT AND AT LOGIN
 * (`session restore`), for the account that runs it; another account's
 * leftovers are not this one's to remove, and the sticky staging directory
 * would refuse it. An import holds an flock on its directory for its whole
 * life and writes IMPORT_HELD into it once it holds it, so a directory that
 * has the marker and whose lock can be taken belongs to an import that has
 * died: the kernel drops the lock with the process, however it ended. One
 * without the marker is an import between mkdtemp and its lock, and is left.
 */
void store_import_sweep(void)
{
	char *staging = kb_path_join(pack_store(), "staging");
	char **names = kb_listdir(staging, NULL);
	uid_t me = geteuid();

	for (char **p = names; p && *p; p++) {
		size_t tl = strlen(*p);
		struct stat st;
		char *dir;
		int fd;

		if (strncmp(*p, IMPORT_PREFIX, strlen(IMPORT_PREFIX)) ||
		    strchr(*p, '.'))
			continue;
		dir = kb_path_join(staging, *p);
		fd = open(dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (fd >= 0 && fstat(fd, &st) == 0 && st.st_uid == me &&
		    fstatat(fd, IMPORT_HELD, &st, AT_SYMLINK_NOFOLLOW) == 0 &&
		    flock(fd, LOCK_EX | LOCK_NB) == 0) {
			for (char **q = names; *q; q++) {
				char *f;

				if (strncmp(*q, *p, tl) || (*q)[tl] != '.')
					continue;
				f = kb_path_join(staging, *q);
				if (lstat(f, &st) == 0 && st.st_uid == me)
					unlink(f);
				free(f);
			}
			kb_rmtree(dir);
		}
		if (fd >= 0)
			close(fd);
		free(dir);
	}
	kb_strv_free(names);
	free(staging);
}

int store_import(const char *archive, const char *const *ids, int n)
{
	char root[MAX_LINE], selp[MAX_LINE + 32], index[64] = "";
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char *sel, *staging;
	size_t sn = 0;
	KbArgv t = {0};
	KbBuf list = {0}, members = {0};
	int nw = 0, done = 0, failed = 0, skipped = 0, staged_index = 0;
	int rc = 1, held, lock;

	setvbuf(stdout, NULL, _IOLBF, 0);
	if (!kb_path_exists(archive)) {
		fprintf(stderr, "kdos-appbox: %s is not here\n", archive);
		return 1;
	}
	store_import_sweep();
	staging = kb_path_join(pack_store(), "staging");
	snprintf(root, sizeof(root), "%s/" IMPORT_PREFIX "XXXXXX", staging);
	free(staging);
	if (!mkdtemp(root)) {
		fprintf(stderr, "kdos-appbox: cannot unpack beside the pack "
				"store (%s): %s\n", root, strerror(errno));
		return 1;
	}
	kb_strlcpy(import_tag, kb_basename(root), sizeof(import_tag));
	lock = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	held = lock >= 0 && flock(lock, LOCK_EX) == 0 ?
		openat(lock, IMPORT_HELD, O_WRONLY | O_CREAT | O_EXCL |
		       O_CLOEXEC, 0600) : -1;
	if (held < 0) {
		fprintf(stderr, "kdos-appbox: cannot hold %s: %s\n", root,
			strerror(errno));
		goto out;
	}
	close(held);

	kb_argv_add(&t, "tar");
	kb_argv_add(&t, "-tf");
	kb_argv_add(&t, archive);
	kb_argv_end(&t);
	if (kb_run_capture_buf(&t, &list) != 0) {
		fprintf(stderr, "kdos-appbox: %s does not unpack\n", archive);
		goto out;
	}

	/* The caller's narrowing, or the whole manifest. */
	if (n > 0) {
		for (int i = 0; i < n && nw < CAT_MAX_PACKS; i++)
			kb_strlcpy(want[nw++], ids[i], CAT_ID_MAX);
	} else {
		snprintf(selp, sizeof(selp), "%s/SELECTION", root);
		sel = set_member(list.p, "SELECTION", &members) &&
		      set_extract(archive, root, &members) == 0
			      ? kb_read_all(selp, &sn) : NULL;
		kb_buf_free(&members);
		if (!sel) {
			fprintf(stderr, "kdos-appbox: %s has no SELECTION\n",
				archive);
			goto out;
		}
		nw = store_selection_parse(sel, want, CAT_MAX_PACKS);
		free(sel);
	}
	for (int i = 0; i < 2; i++)
		set_member(list.p, index_files[i], &members);
	for (int i = 0; i < nw; i++) {
		char name[CAT_ID_MAX + 8];

		snprintf(name, sizeof(name), "%.63s.kpack", want[i]);
		set_member(list.p, name, &members);
	}
	if (set_extract(archive, root, &members) != 0) {
		fprintf(stderr, "kdos-appbox: %s does not unpack\n", archive);
		goto out;
	}

	staged_index = stage_index(root, index, sizeof(index));
	for (int i = 0; i < nw; i++) {
		char id[CAT_ID_MAX], kpack[MAX_LINE + CAT_ID_MAX + 32];
		char got[CAT_ID_MAX] = "";
		KbArgv c = {0};

		kb_strlcpy(id, want[i], sizeof(id));
		snprintf(kpack, sizeof(kpack), "%s/%s.kpack", root, id);
		if (!kb_path_exists(kpack)) {
			fprintf(stderr, "  %s: not in this archive\n", id);
			failed++;
			continue;
		}
		printf("==> %s\n", id);
		/* AN ID WHOSE BOX EXISTS IS SKIPPED, NOT FAILED. The create below
		 * would refuse it as a duplicate — a store box of that name, or
		 * the box an earlier import made — and installing its pack
		 * first would leave a pack no box is made of. Moving such a box
		 * onto this set's pack is `kdos-box remove <id>` and the import
		 * again. */
		if (box_exists(id)) {
			printf("  %s: already installed (box %s exists — "
			       "`kdos-box remove %s` first to take this set's "
			       "pack)\n", id, id, id);
			skipped++;
			continue;
		}
		if (stage_and_install(kpack, staged_index ? index : NULL, got,
				      sizeof(got)) != 0) {
			failed++;
			continue;
		}
		if (graft_if_data(got[0] ? got : id)) {
			done++;
			continue;
		}
		kb_argv_add(&c, "kdos-box");
		kb_argv_add(&c, "create");
		kb_argv_add(&c, id);
		kb_argv_addf(&c, "base=pack:%s", got[0] ? got : id);
		kb_argv_end(&c);
		/* A box that is not made takes its pack back out: an installed
		 * pack no box is made of is hundreds of megabytes the person
		 * was told did not import, and the next import of the same set
		 * would find it in the way. */
		{
			char why[512], req[CAT_ID_MAX + 8], msg[256];

			if (run_last_line(&c, why, sizeof(why)) != 0) {
				fprintf(stderr, "  %s: the pack installed and the "
					"box did not: %s\n", id, why);
				snprintf(req, sizeof(req), "remove %s",
					 got[0] ? got : id);
				if (packd_ask(req, msg, sizeof(msg)) == 0)
					fprintf(stderr, "  %s: its pack is removed "
						"again\n", id);
				else
					fprintf(stderr, "  %s: its pack stays "
						"installed: %s\n", id,
						msg[0] ? msg : "kdos-packd "
						"is not running");
				failed++;
				continue;
			}
		}
		done++;
	}
	if (staged_index)
		unstage_index();

	if (done)
		store_launchers(0);
	if (skipped)
		printf("==> %d imported, %d already installed, %d failed\n",
		       done, skipped, failed);
	else
		printf("==> %d imported, %d failed\n", done, failed);
	rc = failed ? 1 : 0;
out:
	kb_buf_free(&list);
	kb_buf_free(&members);
	kb_rmtree(root);
	if (lock >= 0)
		close(lock);
	return rc;
}

/* ── --selftest ────────────────────────────────────────────────────────── */

/*
 * The Containerfile generator, offline and pure. What is pinned here is what a
 * wrong Containerfile costs: a missing snapshot pin is an unreproducible
 * image, a missing `dpkg --add-architecture i386` is `wine32 has no
 * installation candidate` naming the package rather than the architecture, and
 * an apt RUN emitted against a row with no packages is `apt-get: not found`
 * against an alpine rootfs.
 */
int store_selftest(void)
{
	char buf[16384], err[256];
	int runs;

	if (cat_load(NULL, err, sizeof(err)) != 0) {
		fprintf(stderr, "cat_load: %s\n", err);
		return 1;
	}

	/* A base with its own image row builds FROM that ref and emits no apt
	 * line, because it declares no packages. */
	store_containerfile(cat_find("alpine"), NULL, cat_snapshot(),
			    buf, sizeof(buf));
	cat_chk(strstr(buf, "FROM alpine:3.24.1") != NULL, "alpine FROM its ref");
	cat_chk(strstr(buf, "apt-get") == NULL, "alpine emits no apt RUN");
	cat_chk(strstr(buf, "RUN") == NULL, "a row with no packages has no RUN");

	/* A base with no image row builds FROM the Debian default. */
	store_containerfile(cat_find("base"), NULL, cat_snapshot(),
			    buf, sizeof(buf));
	cat_chk(strstr(buf, "FROM debian:trixie-slim") != NULL, "base FROM debian");
	cat_chk(strstr(buf, "install -y --no-install-recommends "
			    "bash curl ca-certificates") != NULL,
		"base installs its packages");
	cat_chk(strstr(buf, "snapshot.debian.org/archive/debian/20260824T000000Z/")
		!= NULL, "the snapshot is pinned");
	cat_chk(strstr(buf, "URIs: http://snapshot") != NULL,
		"the pin is http, not https");
	cat_chk(strstr(buf, "Acquire::Check-Valid-Until \"false\";") != NULL,
		"valid-until is off");
	cat_chk(strstr(buf, "sed ") == NULL, "the sources file is written, not sed'd");

	/* A child builds FROM its parent's IMAGE, not from Debian. */
	store_containerfile(cat_find("rt-gtk"), cat_find("base"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "FROM kdos/base") != NULL, "rt-gtk FROM kdos/base");
	cat_chk(strstr(buf, "debian:trixie-slim") == NULL,
		"a child never names the Debian image");
	cat_chk(strstr(buf, "desktop-directories") == NULL,
		"a row with no vendor source makes no menu directory");

	/* The deb row's fetch runs before apt, so apt resolves its deps. */
	store_containerfile(cat_find("app.two"), cat_find("rt-extra"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "/tmp/pack.deb") != NULL, "the deb is handed to apt");
	{
		const char *fetch = strstr(buf, "curl -fsSLo /tmp/pack.deb");
		const char *apt = strstr(buf, "apt-get -o");
		cat_chk(fetch && apt && fetch < apt, "the deb is fetched before apt");
	}
	{
		const char *dirs = strstr(buf, "mkdir -p /usr/share/desktop-directories");
		const char *apt = strstr(buf, "apt-get -o");
		cat_chk(dirs && apt && dirs < apt,
			"a vendor row's image has the menu directory "
			"xdg-desktop-menu needs before its package installs");
	}
	/* The tag comes from the releases/latest redirect, never the API, and
	 * the asset's URL is the row's template; a tag without the prefix
	 * falls back to the release feed's newest one with it; an empty tag
	 * stops the RUN with a sentence instead of reaching apt as a missing
	 * file. */
	cat_chk(strstr(buf, "api.github.com") == NULL, "no API call");
	cat_chk(strstr(buf, "r='https://github.com/example/two'") != NULL &&
		strstr(buf, "-w '%{url_effective}' \"$r/releases/latest\"") != NULL,
		"the tag is the latest release's redirect");
	cat_chk(strstr(buf, "case \"$t\" in 'desktop-v'?*) ;;") != NULL &&
		strstr(buf, "grep -o 'releases/tag/desktop-v[^\"<]*'") != NULL,
		"a tag without the prefix falls back to the release feed");
	cat_chk(strstr(buf, "v=${t#desktop-v}") != NULL,
		"{version} is the tag less its prefix");
	cat_chk(strstr(buf, "\"$r/releases/download/$t/Two-${v}-amd64.deb\"") != NULL,
		"the asset's URL is the template filled in");
	cat_chk(strstr(buf, "[ -n \"$t\" ] || { echo 'app.two: no release") != NULL &&
		strstr(buf, "exit 1; }") != NULL,
		"an empty tag fails the RUN by name");
	cat_chk(strstr(buf, "dpkg-deb --info /tmp/pack.deb") != NULL,
		"the download is checked to be a package before apt");
	cat_chk(strstr(buf, "xargs") == NULL,
		"no xargs -r, whose empty input is a success");
	cat_chk(strstr(buf, "apt-get -o Acquire::Retries=3 -o "
			    "APT::Update::Error-Mode=any update") != NULL &&
		strstr(buf, "apt-get -o Acquire::Retries=3 install") != NULL,
		"every apt download is retried");

	/* With no prefix, any tag is the one, and {tag} is the whole tag. */
	store_containerfile(cat_find("app.three"), cat_find("base"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "case \"$t\" in ''?*) ;;") != NULL,
		"no prefix takes the latest release's tag");
	cat_chk(strstr(buf, "/releases/download/$t/three_${t}_amd64.deb\"") != NULL,
		"{tag} is the tag");

	/* What a row names that is not a plain name is no Containerfile. */
	{
		static const char *bad[] = {
			"Two-{version}-amd64.rpm", "Two'x.deb", "Two-{ver}.deb",
			"Two $(id).deb",
		};
		for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); i++) {
			char asset[64];
			cat_chk(deb_asset(bad[i], asset, sizeof(asset)) == -1,
				"a bad asset template is refused");
		}
	}

	/* ONE RUN, so the image has exactly two layers over its parent. */
	runs = 0;
	for (const char *q = buf; (q = strstr(q, "\nRUN ")); q++)
		runs++;
	cat_chk(runs == 1, "exactly one RUN");

	/* A GITHUB DOWNLOAD asks the redirect for its tag, never an API,
	 * fills the template from shell variables inside double quotes, and
	 * unpacks after apt has brought the zstd its row names. */
	cat_chk(store_containerfile(cat_find("app.dl"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == 0,
		"app.dl has a Containerfile");
	cat_chk(strstr(buf, "r='https://github.com/example/dl'") != NULL &&
		strstr(buf, "-w '%{url_effective}' \"$r/releases/latest\"") != NULL,
		"the tag comes from the redirect");
	cat_chk(strstr(buf, "u=\"$r/releases/download/$t/dl-${v}.tar.zst\"")
		!= NULL, "the template is filled from $t and $v");
	cat_chk(strstr(buf, "[ -n \"$t\" ] || { echo 'app.dl: no release") != NULL,
		"no tag stops the RUN");
	cat_chk(strstr(buf, "api.github.com") == NULL &&
		strstr(buf, "browser_download_url") == NULL,
		"a templated row asks no API");
	{
		const char *apt = strstr(buf, "apt-get -o Acquire::Retries=3 install");
		const char *tar = strstr(buf, "tar -xf /tmp/kdos-bin -C /tmp/kdos-x");
		const char *get = strstr(buf, "curl -fsSLo /tmp/kdos-bin \"$u\"");

		cat_chk(get && apt && tar && get < apt && apt < tar,
			"fetched before apt, unpacked after it");
	}
	cat_chk(strstr(buf, "mv \"$1\" /opt/app.dl; else mv /tmp/kdos-x "
			    "/opt/app.dl; fi") != NULL,
		"one top directory or loose files both land in /opt/<id>");
	cat_chk(strstr(buf, "chown -R 1000:1000 /opt/app.dl") != NULL,
		"the unpacked tree is the box user's");

	/* A PINNED ZIP WITH NO PACKAGES runs no apt and writes no sources, and
	 * its entry is a command on the box's PATH and a desktop entry. */
	cat_chk(store_containerfile(cat_find("app.pinned"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == 0,
		"app.pinned has a Containerfile");
	cat_chk(strstr(buf, "\nRUN ") != NULL, "a download with no packages "
		"still has its RUN");
	cat_chk(strstr(buf, "apt-get") == NULL &&
		strstr(buf, "snapshot.debian.org") == NULL,
		"no packages, no apt and no sources");
	cat_chk(strstr(buf, "echo '0123456789abcdef0123456789abcdef0123456789abcdef"
			    "0123456789abcdef  /tmp/kdos-bin' | sha256sum -c") != NULL,
		"the sha256 row is checked");
	cat_chk(strstr(buf, "unzip -q /tmp/kdos-bin -d /tmp/kdos-x") != NULL,
		"a zip is unzipped");
	cat_chk(strstr(buf, "'exec \"/opt/app.pinned/bin/pinned\" --flag \"$@\"' "
			    "> /usr/local/bin/pinned") != NULL,
		"the command runs the program with its arguments");
	cat_chk(strstr(buf, "'Exec=pinned %U' 'Icon=pinned' 'Categories=Utility;' "
			    "'MimeType=text/plain;' > /usr/share/applications/"
			    "pinned.desktop") != NULL,
		"the desktop entry runs the command");
	cat_chk(strstr(buf, "cp \"/opt/app.pinned/share/pinned.svg\" /usr/share/"
			    "icons/hicolor/scalable/apps/pinned.svg") != NULL,
		"an svg icon is copied into scalable under the command's name");
	{
		const char *sum = strstr(buf, "sha256sum");
		const char *unz = strstr(buf, "unzip");

		cat_chk(sum && unz && sum < unz, "checked before unpacked");
	}

	/* A SIGNED DOWNLOAD FOUND IN A JSON ANSWER: the fingerprint compared
	 * as gpg prints it, before the unpack, and a fetched png icon. */
	cat_chk(store_containerfile(cat_find("app.vend"), cat_find("rt-gtk"),
				    cat_snapshot(), buf, sizeof(buf)) == 0,
		"app.vend has a Containerfile");
	cat_chk(strstr(buf, "grep -o '\"https://[^\"]*\\.tar\\.xz\"'") != NULL,
		"the first URL ending in the tail is the download");
	cat_chk(strstr(buf, "VALIDSIG .* EF6E286DDA85EA2A4BA7DE684E2C6E8793298290$")
		!= NULL, "the fingerprint is compared in upper case, at the "
		"line's end");
	{
		const char *sig = strstr(buf, "--verify");
		const char *tar = strstr(buf, "tar -xf");

		cat_chk(sig && tar && sig < tar, "verified before unpacked");
	}
	cat_chk(strstr(buf, "curl -fsSLo /usr/share/icons/hicolor/256x256/apps/"
			    "vend.png 'https://example.org/vend.png'") != NULL,
		"a png icon URL is fetched into 256x256");

	/* A RELEASE: the suite beside trixie, and apt told to take from it,
	 * on the row that names it and on a row built on it. */
	store_containerfile(cat_find("rt-rel"), cat_find("base"), cat_snapshot(),
			    buf, sizeof(buf));
	cat_chk(strstr(buf, "'Suites: trixie trixie-updates trixie-backports'")
		!= NULL, "the release is a suite of the pinned archive");
	cat_chk(strstr(buf, "--no-install-recommends -t trixie-backports libfoo1")
		!= NULL, "the release's packages are taken from it");
	store_containerfile(cat_find("app.relchild"), cat_find("rt-rel"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "-t trixie-backports foo") != NULL,
		"a row built on a release takes from it too");
	store_containerfile(cat_find("rt-rel"), cat_find("base"), "off", buf,
			    sizeof(buf));
	cat_chk(strstr(buf, "'Suites: trixie-backports'") != NULL &&
		strstr(buf, "kdos-release.sources") != NULL,
		"unpinned, the release is a sources file of its own");

	/* NO CONTAINERFILE for a `$` in a URL, or for a row with two
	 * downloads. */
	cat_chk(store_containerfile(cat_find("app.bad"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == -1,
		"a URL with a shell character is refused");
	cat_chk(store_containerfile(cat_find("app.both"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == -1,
		"a row with a deb row and a bin row is refused");
	cat_chk(store_containerfile(cat_find("app.bindeb"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == -1,
		"a bin row is never a .deb: that is a deb row's");
	{
		CatEntry e;
		int ok;

		memset(&e, 0, sizeof(e));
		kb_strlcpy(e.cmd, "x", sizeof(e.cmd));
		kb_strlcpy(e.name, "X", sizeof(e.name));
		kb_strlcpy(e.program, "x; rm -rf ~", sizeof(e.program));
		kb_strlcpy(e.icon, "x", sizeof(e.icon));
		kb_strlcpy(e.cats, "Utility;", sizeof(e.cats));
		buf[0] = 0;
		ok = entry_write(cat_find("app.pinned"), &e, buf, sizeof(buf));
		cat_chk(ok == -1, "an entry whose program holds `;` is refused");
		kb_strlcpy(e.program, "x", sizeof(e.program));
		kb_strlcpy(e.name, "It's", sizeof(e.name));
		buf[0] = 0;
		cat_chk(entry_write(cat_find("app.pinned"), &e, buf,
				    sizeof(buf)) == -1,
			"an entry whose name holds a quote is refused");
	}

	/* THE DIGEST: one per row, chained, the same on every reading, and
	 * moved by anything under a row. */
	{
		const CatPack *chain[CAT_CHAIN_MAX];
		char d1[CAT_CHAIN_MAX][65], d2[CAT_CHAIN_MAX][65];
		int k = cat_chain("app.relchild", chain), same = 1;

		cat_chk(k == 3 && store_chain_digests(chain, k, d1) == 0 &&
			store_chain_digests(chain, k, d2) == 0,
			"app.relchild's chain has digests");
		for (int i = 0; i < k; i++)
			same &= !strcmp(d1[i], d2[i]) && strlen(d1[i]) == 64;
		cat_chk(same, "a digest is the same on every reading");
		cat_chk(k == 3 && strcmp(d1[1], d1[2]) && strcmp(d1[0], d1[1]),
			"each row has its own digest");
		{
			CatPack moved = *chain[1];

			moved.packages = (char *)"libfoo2";
			chain[1] = &moved;
			store_chain_digests(chain, k, d2);
			cat_chk(!strcmp(d1[0], d2[0]) && strcmp(d1[1], d2[1]) &&
				strcmp(d1[2], d2[2]),
				"a runtime's change moves its digest and its "
				"children's, not its parent's");
		}
		k = cat_chain("app.bad", chain);
		cat_chk(store_chain_digests(chain, k, d1) == -1,
			"a chain with no Containerfile has no digest");
	}
	{
		const CatPack *c1[CAT_CHAIN_MAX], *c2[CAT_CHAIN_MAX];
		char d1[CAT_CHAIN_MAX][65], d2[CAT_CHAIN_MAX][65];
		CatPack t1, t2;
		int k1 = deb_chain("hello", "deb.hello", "base", &t1, c1);
		int k2 = deb_chain("cowsay", "deb.cowsay", "base", &t2, c2);

		cat_chk(k1 == 2 && k2 == 2 && !strcmp(c1[1]->id, "deb.hello") &&
			store_chain_digests(c1, k1, d1) == 0 &&
			store_chain_digests(c2, k2, d2) == 0 &&
			!strcmp(d1[0], d2[0]) && strcmp(d1[1], d2[1]),
			"a Debian-lane box shares the base's digest and has "
			"its own");
	}

	/* `snapshot = off` emits no pin at all. */
	store_containerfile(cat_find("base"), NULL, "off", buf, sizeof(buf));
	cat_chk(strstr(buf, "snapshot.debian.org") == NULL,
		"snapshot = off emits no pin");
	cat_chk(strstr(buf, "apt-get -o Acquire::Retries=3 install") != NULL,
		"snapshot = off still installs");

	/* Only an application row records its browser engines; a runtime's
	 * files are not what a launcher runs. */
	store_containerfile(cat_find("app.two"), cat_find("rt-extra"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "/usr/share/kdos-appbox/engines") != NULL &&
		strstr(buf, "chrome-sandbox") != NULL &&
		strstr(buf, "msedge-sandbox") != NULL &&
		strstr(buf, "opera_sandbox") != NULL &&
		strstr(buf, "app.asar") != NULL,
		"an application row writes its engine record");
	store_containerfile(cat_find("rt-gtk"), cat_find("base"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "kdos-appbox/engines") == NULL,
		"a runtime row writes no engine record");

	/* A vendor .deb URL: fetched as named, its pinned digest checked, and
	 * only then handed to apt, which installs it even on a row that
	 * names no package of its own. */
	store_containerfile(cat_find("app.url"), cat_find("base"),
			    cat_snapshot(), buf, sizeof(buf));
	{
		const char *get = strstr(buf, "curl -fsSLo /tmp/pack.deb "
					 "'https://vendor.example/pkg_amd64.deb'");
		const char *sum = strstr(buf, "| sha256sum -c --quiet -");
		const char *apt = strstr(buf, "apt-get -o Acquire::Retries=3 install");

		cat_chk(get && sum && apt && get < sum && sum < apt,
			"a .deb URL is fetched, then checked, then installed");
		cat_chk(strstr(buf, "is not the pinned download") != NULL,
			"a digest that does not match fails the RUN by name");
		cat_chk(strstr(buf, "--no-install-recommends  /tmp/pack.deb")
			!= NULL, "a row with no packages still installs its "
			"vendor's");
		cat_chk(strstr(buf, "browser_download_url") == NULL,
			"a .deb URL asks no release API");
	}

	/* A vendor apt repository: its key fetched over TLS, every pinned
	 * fingerprint required, the keyring apt trusts made of those keys
	 * alone, and the sources file naming that keyring — all before the
	 * update that reads it. What a vendor's maintainer script adds to
	 * the sources is swept. */
	store_containerfile(cat_find("app.repo"), cat_find("rt-gtk"),
			    cat_snapshot(), buf, sizeof(buf));
	{
		const char *key = strstr(buf, "curl -fsSLo /tmp/vendor.key "
					 "'https://apt.example/key.asc'");
		const char *pin = strstr(buf, "gpg --batch --list-keys \"$f\"");
		const char *exp = strstr(buf, "gpg --batch --export "
					 "0123456789ABCDEF0123456789ABCDEF01234567 "
					 "89ABCDEF0123456789ABCDEF0123456789ABCDEF > "
					 "/etc/apt/keyrings/kdos-app.repo.gpg");
		const char *src = strstr(buf, "'URIs: https://apt.example/debian' "
					 "'Suites: stable' 'Components: main' ");
		const char *upd = strstr(buf, "-o APT::Update::Error-Mode=any update");

		cat_chk(key && pin && exp && src && upd && key < pin &&
			pin < exp && exp < src && src < upd,
			"a repository's key is pinned before apt reads it");
		cat_chk(strstr(buf, "'Signed-By: /etc/apt/keyrings/"
				    "kdos-app.repo.gpg' > /etc/apt/sources.list.d/"
				    "kdos-app.repo.sources") != NULL,
			"the repository is trusted through its own keyring");
		cat_chk(strstr(buf, "does not hold the pinned key") != NULL,
			"a key without the pin fails the RUN by name");
		cat_chk(strstr(buf, "ls -A /etc/apt/sources.list.d > "
				    "/tmp/apt-sources") != NULL &&
			strstr(buf, "/etc/apt/sources.list.d/kdos-app.repo.sources) "
				    "continue ;;") != NULL &&
			strstr(buf, "/tmp/apt-sources || rm -f \"$f\"") != NULL,
			"what the RUN adds to the sources is swept, but the "
			"row's own file");
		cat_chk(strstr(buf, "--no-install-recommends repo-pkg && \\\n")
			!= NULL, "a repository row hands apt its packages and "
			"no file");
	}

	/* A source outside its alphabet is refused, not emitted. */
	cat_chk(store_containerfile(cat_find("app.badurl"), cat_find("base"),
				    cat_snapshot(), buf, sizeof(buf)) == -2,
		"a source the parser refused makes no Containerfile");

	/* The Debian lane's runtime, from what the package pulls in: KDE
	 * Frameworks 5 is rt-qt's, Frameworks 6 rt-kde's, Qt wins over GTK,
	 * and nothing of these is the base. */
	cat_chk(!strcmp(deb_runtime_of("Inst libgtk-3-0t64 (3.24 Debian:13 "
				       "[amd64])\nInst foo (1 Debian [amd64])\n"),
			"rt-gtk"), "a GTK 3 package goes on rt-gtk");
	cat_chk(!strcmp(deb_runtime_of("Inst libfoo1 (1 Debian [amd64])\n"),
			"base"), "a package that pulls no toolkit goes on the base");
	cat_chk(!strcmp(deb_runtime_of("Conf libgtk-3-0t64 (3.24 Debian [amd64])\n"),
			"base"), "only an Inst line counts");
	cat_chk(!strcmp(deb_runtime_of("Inst libqt6widgets6 (6 Debian [amd64])\n"
				       "Inst libgtk-3-0t64 (3 Debian [amd64])\n"),
			"rt-qt"), "Qt wins over GTK");
	cat_chk(!strcmp(deb_runtime_of("Inst libkf6coreaddons6 (6 Debian [amd64])\n"
				       "Inst libqt6widgets6 (6 Debian [amd64])\n"),
			"rt-kde"), "a Frameworks 6 program goes on rt-kde");
	cat_chk(!strcmp(deb_runtime_of("Inst libkf6coreaddons6 (6 Debian [amd64])\n"
				       "Inst libkf5coreaddons5 (5 Debian [amd64])\n"),
			"rt-qt"), "a Frameworks 5 program goes on rt-qt, whatever "
		"Frameworks 6 library a helper pulls");

	/* A Debian-lane image names the row it stands on; a catalogue row's
	 * image does not need to. */
	{
		CatPack top;

		memset(&top, 0, sizeof(top));
		kb_strlcpy(top.id, "deb.foo", sizeof(top.id));
		kb_strlcpy(top.kind, "app", sizeof(top.kind));
		top.packages = (char *)"foo";
		store_containerfile(&top, cat_find("rt-gtk"), cat_snapshot(),
				    buf, sizeof(buf));
		cat_chk(strstr(buf, "FROM kdos/rt-gtk\nLABEL "
				    STORE_PARENT_LABEL "=rt-gtk\n") != NULL,
			"a Debian-lane image is labelled with its row");
		store_containerfile(cat_find("app.one"), cat_find("rt-gtk"),
				    cat_snapshot(), buf, sizeof(buf));
		cat_chk(strstr(buf, "LABEL") == NULL,
			"a catalogue row's image carries no parent label");
	}

	/* Truncation is refused rather than emitted half-written. */
	{
		char small[64];
		cat_chk(store_containerfile(cat_find("base"), NULL,
					    cat_snapshot(), small,
					    sizeof(small)) == -1,
			"a buffer too small is refused, not truncated");
	}

	/* The Debian lane's name rule is Discover's (Kdos::boxNameForDebian):
	 * `+` becomes `_`, and a name outside Debian's policy is refused
	 * before it can reach an apt-get argument list. */
	{
		char pkg[64], box[80];
		cat_chk(deb_name("deb:libc++-dev", pkg, sizeof(pkg), box,
				 sizeof(box)) == 0 &&
			!strcmp(pkg, "libc++-dev") &&
			!strcmp(box, "deb.libc__-dev"),
			"deb:libc++-dev is the box deb.libc__-dev");
		cat_chk(deb_name("deb:-x", pkg, sizeof(pkg), box,
				 sizeof(box)) == -1,
			"a deb name starting with a dash is refused");
		cat_chk(deb_name("deb:a;b", pkg, sizeof(pkg), box,
				 sizeof(box)) == -1,
			"a deb name with a shell character is refused");
		cat_chk(deb_name("deb:Gimp", pkg, sizeof(pkg), box,
				 sizeof(box)) == -1,
			"a deb name with a capital is refused");
		cat_chk(deb_name("deb:", pkg, sizeof(pkg), box,
				 sizeof(box)) == -1,
			"an empty deb name is refused");
	}

	/* The SELECTION manifest round-trips: what export writes, import reads
	 * back. A format whose writer and reader disagree is an archive that
	 * restores nothing and reports success. */
	{
		const char *sel[] = { "app.one", "beta", "app.two" };
		char m[4096], back[16][CAT_ID_MAX];
		int k;

		store_selection(sel, 3, "test", m, sizeof(m));
		cat_chk(m[0] == '#', "the manifest opens with a comment");
		cat_chk(strstr(m, "\ngroup beta\napp.two\napp.bare\n") != NULL,
			"a picked group is recorded with its members under it");
		cat_chk(strstr(m, "\napp.one\n") != NULL, "an id is recorded");

		k = store_selection_parse(m, back, 16);
		cat_chk(k == 3, "the group line is not read back as an id, and "
			"an id named and held by a group is listed once");
		cat_chk(k == 3 && !strcmp(back[0], "app.two") &&
			!strcmp(back[1], "app.bare") &&
			!strcmp(back[2], "app.one"), "the ids survive");

		k = store_selection_parse("# only a comment\n\n", back, 16);
		cat_chk(k == 0, "a manifest with no ids is empty, not an error");
	}

	/* An `args` row replaces the engine's flags for its program; a
	 * program it does not name keeps them. */
	{
		static const char rec[] = "electron repo-bin\nelectron other\n";
		char x[512];

		launch_extra("app.repo", "repo-bin", rec, x, sizeof(x));
		cat_chk(!strcmp(x, "--flag-one --flag-two"),
			"an args row replaces the engine's flags");
		launch_extra("app.repo", "other", rec, x, sizeof(x));
		cat_chk(strstr(x, "--ozone-platform-hint=auto") != NULL &&
			strstr(x, "--flag-one") == NULL,
			"a program the args row does not name keeps the engine's");
		launch_extra("app.repo", "absent", rec, x, sizeof(x));
		cat_chk(!x[0], "a program on no engine and in no args row gets none");
	}

	cat_free();
	printf("store: %s\n", cat_fail ? "FAILED" : "ok");
	return cat_fail ? 1 : 0;
}
