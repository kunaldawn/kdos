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
 * AN IMAGE ALREADY PRESENT IS NEVER REBUILT. `podman image exists` is the
 * whole check — the catalogue has no version per row, so the image is current
 * by definition until somebody removes it.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "kdos-appbox.h"

/* ── the snapshot ──────────────────────────────────────────────────────── */

/*
 * `snapshot = auto` TAKES THE DATE FROM THE BASE IMAGE ITSELF. Debian's
 * official images record the snapshot they were built from as a comment in
 * their own sources file, so the packages installed on top cannot disagree
 * with the rootfs under them.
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
	kb_argv_add(&a, STORE_BASE_IMAGE);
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
			STORE_BASE_IMAGE);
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

int store_containerfile(const CatPack *p, const CatPack *parent,
			const char *snapshot, char *out, size_t n)
{
	char url[256], pat[64];
	int have_deb;

	if (!out || n == 0)
		return -1;
	out[0] = 0;
	if (!p)
		return -1;

	/*
	 * A BASE MAY NAME ITS OWN IMAGE. `debian:trixie-slim` is the one every
	 * application row is a diff over, but it is not the only userland worth
	 * carrying: an `image` row points a base at something else, which is
	 * how a 3 MB alpine rootfs costs one line.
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

	/*
	 * A ROW WITH NO PACKAGES GETS NO `RUN`, AND THAT IS WHAT MAKES A
	 * NON-DEBIAN BASE POSSIBLE. Everything below the FROM line is apt, so
	 * emitting it against an alpine rootfs fails on `apt-get: not found`
	 * rather than on anything a reader could act on.
	 */
	if (!p->packages || !p->packages[0])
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
	 */
	if (snapshot && strcmp(snapshot, "off")) {
		if (!addf(out, n,
			  "printf '%%s\\n' \\\n"
			  "'Types: deb' \\\n"
			  "'URIs: http://snapshot.debian.org/archive/debian/%s/' \\\n"
			  "'Suites: trixie trixie-updates' \\\n"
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
			  snapshot, snapshot))
			return -1;
	}

	/* A `:i386` package needs the architecture enabling first — the image
	 * is amd64 and apt answers "wine32 has no installation candidate",
	 * naming the package rather than the architecture it is not looking
	 * in. */
	if (strstr(p->packages, ":i386") &&
	    !addf(out, n, "dpkg --add-architecture i386 && "))
		return -1;

	/*
	 * NOT EVERY APPLICATION IS IN DEBIAN. A `deb` row asks its release URL
	 * (a `releases/latest` answer names the newest release), takes the
	 * first asset whose download URL ENDS in its pattern, and lets apt
	 * resolve its dependencies, which is why the fetch is part of the same
	 * RUN. Ending in it, not containing it: a release lists `…amd64.deb`
	 * beside `…amd64.deb.sha256`, and a checksum handed to apt is
	 * "Unsupported file", whichever the API lists first.
	 *
	 * THE ANSWER IS CHECKED BEFORE apt SEES IT. /bin/sh has no pipefail, so
	 * a refused API call (GitHub answers 60 unauthenticated requests an
	 * hour) leaves the pipeline's status 0 and an empty URL; the RUN says
	 * so in a sentence and fails there, and a download that is not a
	 * Debian package fails on dpkg-deb rather than inside apt.
	 */
	have_deb = cat_deb(p->id, url, sizeof(url), pat, sizeof(pat)) == 0;
	if (have_deb) {
		char re[2 * sizeof(pat)];
		size_t o = 0;

		/* The URL and the pattern land inside single quotes, and the
		 * pattern inside a regex too, so a quote in either or anything
		 * but a plain file-name tail is no Containerfile at all. */
		if (strchr(url, '\'') || !pat[0])
			return -1;
		for (const char *c = pat; *c; c++) {
			if (!strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
				    "0123456789._+-", *c) || o + 3 > sizeof(re))
				return -1;
			if (*c == '.')
				re[o++] = '\\';
			re[o++] = *c;
		}
		re[o] = 0;
		if (!addf(out, n,
			  "u=$(curl -fsSL '%s' \\\n"
			  "      | grep -o '\"browser_download_url\": *\"[^\"]*%s\"' \\\n"
			  "      | head -1 | cut -d'\"' -f4) && \\\n"
			  "    { [ -n \"$u\" ] || { echo '%s: no release asset ends "
			  "in %s. The query failed, was refused (GitHub answers "
			  "60 unauthenticated queries an hour) or lists none: "
			  "%s' >&2; exit 1; }; } && \\\n"
			  "    curl -fsSLo /tmp/pack.deb \"$u\" && "
			  "dpkg-deb --info /tmp/pack.deb >/dev/null && \\\n    ",
			  url, re, p->id, pat, url))
			return -1;
	}

	/* ONE RUN, so the image has exactly two layers over its parent — the
	 * ENV is free — and the top one is this row's own diff. */
	if (!addf(out, n,
		  "apt-get -o APT::Update::Error-Mode=any update \\\n"
		  "    && apt-get install -y --no-install-recommends %s%s \\\n"
		  "    && rm -f /tmp/pack.deb && rm -rf /var/lib/apt/lists/*\n",
		  p->packages, have_deb ? " /tmp/pack.deb" : ""))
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
	snprintf(out, n, "%s/build-%s.log", dir, id);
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

static int build_one(const CatPack *p, const CatPack *parent, int dry)
{
	char cf[16384];
	char tag[MAX_LINE], log[MAX_LINE + CAT_ID_MAX + 16];
	KbArgv a = {0};
	int rc;

	if (store_containerfile(p, parent, store_snapshot(), cf, sizeof(cf))
	    != 0) {
		fprintf(stderr, "  %s: the Containerfile does not fit\n", p->id);
		return -1;
	}
	snprintf(tag, sizeof(tag), "%s%s", STORE_IMG_PREFIX, p->id);

	if (dry) {
		printf("--- %s\n%s", tag, cf);
		return 0;
	}
	printf("==> building %s\n", tag);
	fflush(stdout);

	/*
	 * THE BUILD CONTEXT IS AN EMPTY DIRECTORY. Nothing is COPY'd in, and
	 * handing podman a real directory makes it read and hash whatever is
	 * there for nothing.
	 */
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "build");
	kb_argv_add(&a, "-t");
	kb_argv_add(&a, tag);
	kb_argv_add(&a, "-f");
	kb_argv_add(&a, "-");
	kb_argv_add(&a, STORE_EMPTY_CTX);
	kb_argv_end(&a);
	if (kb_proc_verbose)
		return kb_run_feed_tty(&a, cf, strlen(cf));
	build_log_path(p->id, log, sizeof(log));
	rc = kb_run_feed_to_file(&a, cf, strlen(cf), log);
	if (rc < 0) {
		/* -1 is the log, not podman: nothing has run yet, so the build
		 * still runs, on the terminal, rather than failing for want of
		 * a cache directory. */
		fprintf(stderr, "  %s: cannot write the build log %s (%s); "
			"podman prints to the terminal instead\n", p->id, log,
			strerror(errno));
		return kb_run_feed_tty(&a, cf, strlen(cf));
	}
	if (rc != 0)
		build_log_tail(log, 8);
	return rc;
}

/* ── launchers ─────────────────────────────────────────────────────────── */

/*
 * THE PACK WALK CANNOT SEE A STORE BOX. `genlaunchers` with no source asks
 * kdos-packd which packs are installed, and a store-built box is an IMAGE —
 * the daemon has never heard of it, so an application installed here would get
 * no launcher, no shim and no mime entry, and nothing on the desktop could
 * reach it.
 *
 * `--packs-dir` is the shape that fits: one directory per id, each holding
 * the image's `usr/share/applications`, `usr/share/icons/hicolor` and
 * `usr/share/pixmaps`, which is what `podman cp` gives from a built image.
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
	char dir[MAX_LINE + CAT_ID_MAX + 32], src[MAX_LINE], cid[256] = "";
	KbArgv a = {0};
	int rc;

	snprintf(dir, sizeof(dir), "%s/%s/usr/share", root, id);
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

	snprintf(src, sizeof(src), "%s:/usr/share/applications", cid);
	{
		KbArgv c = {0};
		kb_argv_add(&c, "podman");
		kb_argv_add(&c, "cp");
		kb_argv_add(&c, src);
		kb_argv_add(&c, dir);
		kb_argv_end(&c);
		rc = kb_run(&c);
	}
	/* The icons, neither of them required: an image with no hicolor tree
	 * or no pixmaps directory only leaves its launcher without them. */
	{
		static const char *const from[2] = { "/usr/share/icons/hicolor",
						     "/usr/share/pixmaps" };
		char to[sizeof(dir) + 8];

		snprintf(to, sizeof(to), "%s/icons", dir);
		kb_mkdir_p(to);
		for (int i = 0; i < 2; i++) {
			KbArgv c = {0};

			snprintf(src, sizeof(src), "%s:%s", cid, from[i]);
			kb_argv_add(&c, "podman");
			kb_argv_add(&c, "cp");
			kb_argv_add(&c, src);
			kb_argv_add(&c, i ? dir : to);
			kb_argv_end(&c);
			kb_run(&c);
		}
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

		/* An app row, or a box of the Debian lane (`deb.<package>`,
		 * which no row names). A runtime's applications directory is
		 * whatever Debian's libraries dropped there and is not this
		 * desktop's business. */
		if (!strncmp(line, STORE_DEB_PREFIX, sizeof(STORE_DEB_PREFIX) - 1)) {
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
 * THE ESTIMATE IS EVERY ROW STILL TO BUILD. A row's `meta` size is what its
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
		if (!row_built(chain[i]->id))
			need += chain[i]->bytes
				? 2 * chain[i]->bytes + STORE_ROW_SLACK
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

int store_install(const char *id, int dry)
{
	const CatPack *chain[CAT_CHAIN_MAX];
	char nd[8][CAT_ID_MAX];
	KbArgv a = {0};
	int n, nneed;

	n = cat_chain(id, chain);
	if (n < 0) {
		fprintf(stderr, "  %s: no chain — a parent is missing from the "
				"catalogue\n", id);
		return -1;
	}

	/* A data row an application is useless without arrives with it, or the
	 * Start menu offers a launcher onto an empty database. */
	nneed = cat_needs(id, nd, 8);
	for (int i = 0; i < nneed; i++)
		if (!row_built(nd[i]) && store_install(nd[i], dry) != 0)
			fprintf(stderr, "  %s: its data row %s did not build\n",
				id, nd[i]);
	if (!dry && store_room(chain, n, id) != 0)
		return -1;

	for (int i = 0; i < n; i++) {
		if (done_this_run(chain[i]->id))
			continue;
		if (!dry && row_built(chain[i]->id)) {
			printf("    %s%s is already here\n", STORE_IMG_PREFIX,
			       chain[i]->id);
			fflush(stdout);
			continue;
		}
		if (build_one(chain[i], i ? chain[i - 1] : NULL, dry) != 0) {
			fprintf(stderr, "  %s: %s did not build\n", id,
				chain[i]->id);
			return -1;
		}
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
 * is mid-install. A `deb.<P>` box has no catalogue row and is built on the
 * `base` row, so it is asked about as that row's chain: without it, a Debian
 * box would leave the base looking unused.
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
		int n;

		if (!strcmp(line, dropped))
			continue;
		n = cat_chain(strncmp(line, STORE_DEB_PREFIX,
				      sizeof(STORE_DEB_PREFIX) - 1)
				      ? line : "base", chain);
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
 * the catalogue's `base` row with that package installed on top, where <P>
 * is the package with each `+` written `_`: a box name has no `+` and a
 * Debian package name has no `_`, so no two packages share a box. Discover
 * names the box by the same rule (Kdos::boxNameForDebian), and its meter
 * counts the three lines an install prints: the base, the package's image,
 * and the closing `==> deb:<package> installed`.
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

int store_deb_install(const char *spec, int dry)
{
	char pkg[64], box[80];
	const CatPack *chain[CAT_CHAIN_MAX];
	KbArgv a = {0};

	if (deb_name(spec, pkg, sizeof(pkg), box, sizeof(box)) != 0) {
		fprintf(stderr, "kdos-appbox: '%s' is not deb:<a Debian package "
				"name>\n", spec);
		return 1;
	}
	int n = cat_chain("base", chain);
	if (n < 1) {
		fprintf(stderr, "kdos-appbox: the catalogue has no `base` row to "
				"install %s on\n", pkg);
		return 1;
	}
	if (!dry && store_room(chain, n, spec) != 0)
		return 1;
	for (int i = 0; i < n; i++) {
		if (!dry && row_built(chain[i]->id)) {
			printf("    %s%s is already here\n", STORE_IMG_PREFIX,
			       chain[i]->id);
			fflush(stdout);
			continue;
		}
		if (build_one(chain[i], i ? chain[i - 1] : NULL, dry) != 0) {
			fprintf(stderr, "  %s: %s did not build\n", spec,
				chain[i]->id);
			return 1;
		}
	}
	CatPack top;
	memset(&top, 0, sizeof(top));
	kb_strlcpy(top.id, box, sizeof(top.id));
	kb_strlcpy(top.kind, "app", sizeof(top.kind));
	kb_strlcpy(top.parent, chain[n - 1]->id, sizeof(top.parent));
	top.packages = pkg;
	if (build_one(&top, chain[n - 1], dry) != 0) {
		fprintf(stderr, "  %s: %s%s did not build\n", spec,
			STORE_IMG_PREFIX, box);
		return 1;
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

int store_deb_uninstall(const char *spec)
{
	char pkg[64], box[80];
	KbArgv q = {0}, r = {0};
	int rc;

	if (deb_name(spec, pkg, sizeof(pkg), box, sizeof(box)) != 0) {
		fprintf(stderr, "kdos-appbox: '%s' is not deb:<a Debian package "
				"name>\n", spec);
		return 1;
	}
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
		char img[sizeof(box) + sizeof(STORE_IMG_PREFIX)];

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
	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rmi");
	kb_argv_addf(&r, "%s%s", STORE_IMG_PREFIX, box);
	kb_argv_end(&r);
	if (kb_run(&r) == 0)
		printf("    removed %s%s\n", STORE_IMG_PREFIX, box);
	/* A Debian box is built on the base row, so the last box over the
	 * base going says it was kept, as in store_uninstall. */
	{
		const CatPack *base = cat_find("base");

		if (base && !still_wanted("base", box))
			say_kept_base(base);
	}
	store_launchers(0);
	printf("==> %s removed\n", spec);
	return 0;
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
	char req[512], msg[512] = "";
	const char *base;
	int rc;

	staging = kb_path_join(pack_store(), "staging");
	base = kb_basename(file);
	dst = kb_path_join(staging, base);
	free(staging);

	if (kb_copy_file(file, dst) != 0) {
		fprintf(stderr, "  %s: cannot stage it (is kdos-packd "
				"running?)\n", base);
		free(dst);
		return -1;
	}
	if (index)
		snprintf(req, sizeof(req), "install %s %s", base, index);
	else
		snprintf(req, sizeof(req), "install %s", base);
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
 * so each `install` names the index (`PACKAGES.<pid>`, its signature beside
 * it as `PACKAGES.<pid>.sig`). The daemon reads only an index a request
 * names: another import, or a single `kdos-box import`, running meanwhile is
 * judged on its own index or none. Only a signed index is staged — an
 * unsigned one vouches for nothing — and it is taken away when the import
 * ends.
 */
static const char *const index_files[2] = { "PACKAGES", "PACKAGES.sig" };

static void index_name(char *out, size_t n, int sig)
{
	snprintf(out, n, "PACKAGES.%u%s", (unsigned)getpid(), sig ? ".sig" : "");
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

int store_import(const char *archive, const char *const *ids, int n)
{
	char root[MAX_LINE], selp[MAX_LINE + 32], index[64] = "";
	char want[CAT_MAX_PACKS][CAT_ID_MAX];
	char *sel;
	size_t sn = 0;
	KbArgv t = {0};
	int nw = 0, done = 0, failed = 0, skipped = 0, staged_index;

	setvbuf(stdout, NULL, _IOLBF, 0);
	if (!kb_path_exists(archive)) {
		fprintf(stderr, "kdos-appbox: %s is not here\n", archive);
		return 1;
	}
	snprintf(root, sizeof(root), "%s/kdos-import-%u", kb_runtime_dir(),
		 (unsigned)getpid());
	kb_mkdir_p(root);

	kb_argv_add(&t, "tar");
	kb_argv_add(&t, "-xf");
	kb_argv_add(&t, archive);
	kb_argv_add(&t, "-C");
	kb_argv_add(&t, root);
	kb_argv_end(&t);
	if (kb_run(&t) != 0) {
		fprintf(stderr, "kdos-appbox: %s does not unpack\n", archive);
		return 1;
	}

	/* The caller's narrowing, or the whole manifest. */
	if (n > 0) {
		for (int i = 0; i < n && nw < CAT_MAX_PACKS; i++)
			kb_strlcpy(want[nw++], ids[i], CAT_ID_MAX);
	} else {
		snprintf(selp, sizeof(selp), "%s/SELECTION", root);
		sel = kb_read_all(selp, &sn);
		if (!sel) {
			fprintf(stderr, "kdos-appbox: %s has no SELECTION\n",
				archive);
			return 1;
		}
		nw = store_selection_parse(sel, want, CAT_MAX_PACKS);
		free(sel);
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
	{
		KbArgv rm = {0};
		kb_argv_add(&rm, "rm");
		kb_argv_add(&rm, "-rf");
		kb_argv_add(&rm, root);
		kb_argv_end(&rm);
		kb_run(&rm);
	}
	if (skipped)
		printf("==> %d imported, %d already installed, %d failed\n",
		       done, skipped, failed);
	else
		printf("==> %d imported, %d failed\n", done, failed);
	return failed ? 1 : 0;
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
	cat_chk(strstr(buf, "apt-get install -y --no-install-recommends "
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

	/* The deb row's fetch runs before apt, so apt resolves its deps. */
	store_containerfile(cat_find("app.two"), cat_find("rt-extra"),
			    cat_snapshot(), buf, sizeof(buf));
	cat_chk(strstr(buf, "amd64.deb") != NULL, "the deb pattern is used");
	cat_chk(strstr(buf, "/tmp/pack.deb") != NULL, "the deb is handed to apt");
	{
		const char *fetch = strstr(buf, "curl -fsSL");
		const char *apt = strstr(buf, "apt-get -o");
		cat_chk(fetch && apt && fetch < apt, "the deb is fetched before apt");
	}
	/* The asset is the one whose URL ENDS in the pattern, its dot taken
	 * literally, so `….deb.sha256` listed first is never the one fetched;
	 * and an empty answer stops the RUN with a sentence instead of
	 * reaching apt as a missing file. */
	cat_chk(strstr(buf, "[^\"]*amd64\\.deb\"'") != NULL,
		"the deb pattern is anchored at the URL's end");
	cat_chk(strstr(buf, "[ -n \"$u\" ] || { echo 'app.two: no release asset") != NULL &&
		strstr(buf, "exit 1; }") != NULL,
		"an empty API answer fails the RUN by name");
	cat_chk(strstr(buf, "dpkg-deb --info /tmp/pack.deb") != NULL,
		"the download is checked to be a package before apt");
	cat_chk(strstr(buf, "xargs") == NULL,
		"no xargs -r, whose empty input is a success");

	/* ONE RUN, so the image has exactly two layers over its parent. */
	runs = 0;
	for (const char *q = buf; (q = strstr(q, "\nRUN ")); q++)
		runs++;
	cat_chk(runs == 1, "exactly one RUN");

	/* `snapshot = off` emits no pin at all. */
	store_containerfile(cat_find("base"), NULL, "off", buf, sizeof(buf));
	cat_chk(strstr(buf, "snapshot.debian.org") == NULL,
		"snapshot = off emits no pin");
	cat_chk(strstr(buf, "apt-get install") != NULL,
		"snapshot = off still installs");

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

	cat_free();
	printf("store: %s\n", cat_fail ? "FAILED" : "ok");
	return cat_fail ? 1 : 0;
}
