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
 * Making a box: `kdos-box create`, `clone`, `import … as`, the first start
 * with `--wait`, and the packages `kdos-box install` puts in one.
 *
 * ONE MAKER. The three verbs differ in where the profile comes from and in
 * what is copied in afterwards; the checks, the create, what a failure puts
 * back and what a program reading the progress sees are box_make's alone.
 *
 * THE WORK IS A CHILD'S, IN A PROCESS GROUP OF ITS OWN, AND THE PARENT ONLY
 * WAITS. A download is podman's and a create is distrobox's shell, so a
 * create stopped by its own death leaves those running and a half-made box
 * behind them. The parent ends the whole group and then takes away what the
 * child made.
 *
 * WITH --progress=json, STDOUT IS ONE JSON OBJECT A LINE AND NOTHING ELSE.
 * What podman, distrobox and the box's init print goes to stderr as it comes.
 * The last line is always `created`, `ready` or `checked`, or an `error`.
 */

#include "kdos-appbox.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* How long --wait and an install give a box's first setup: a slow mirror
 * takes minutes. KDOS_BOX_SETUP_WAIT (1 to 3600) is another number of
 * seconds. */
#define MAKE_SETUP_WAIT 600

/* A listed image is checked against the free space before it is fetched:
 * unpacked, a distribution's image is about three times its download. */
#define MAKE_UNPACKED 3

typedef struct {
	Profile p;
	int dry, wait;
	char from[64];		/* clone: the box whose writes are copied     */
	char *was;		/* the profile's text before, or NULL         */
	int had_dir, had_home;	/* the box's directories were there before    */
	int had_upper;		/* and a layer in the first of them           */
} Make;

static int make_json;

/* Shared with the child: how far it got. */
static struct make_shared {
	volatile int wrote;	/* the profile is written, and what follows   */
	volatile int made;	/* the container is there                     */
	volatile int ended;	/* the last line has been printed             */
} *shared;

/* ── what a program reading the progress sees ──────────────────────────── */

static void emit(KbBuf *j)
{
	kb_buf_str(j, "}\n");
	fputs(j->p, stdout);
	fflush(stdout);
	kb_buf_free(j);
}

static void stage(const char *name)
{
	KbBuf j = {0};

	if (!make_json)
		return;
	kb_buf_printf(&j, "{\"stage\":\"%s\"", name);
	emit(&j);
}

/* A last line with the box and its lane. */
static void stage_done(const char *name, const Profile *p)
{
	static const char *const LANES[] = { "pack", "store", "distrobox" };
	KbBuf j = {0};

	if (!make_json)
		return;
	kb_buf_printf(&j, "{\"stage\":\"%s\",\"box\":", name);
	json_text(&j, p->name);
	kb_buf_printf(&j, ",\"lane\":\"%s\"", LANES[box_lane(p)]);
	emit(&j);
}

/*
 * A FAILURE IS SAID ONCE ON EACH STREAM: the code and the sentence as the
 * last JSON line, the sentence on stderr, where it is the last line for a
 * caller that reads only that (run_last_line). `kept` is whether a box is
 * there afterwards.
 */
static void __attribute__((format(printf, 3, 4)))
failed(const char *code, int kept, const char *fmt, ...)
{
	char text[2048];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(text, sizeof(text), fmt, ap);
	va_end(ap);
	if (make_json) {
		KbBuf j = {0};

		kb_buf_printf(&j, "{\"error\":\"%s\",\"text\":", code);
		json_text(&j, text);
		kb_buf_printf(&j, ",\"kept\":%s", kept ? "true" : "false");
		emit(&j);
	}
	kb_warn("%s", text);
	if (shared)
		shared->ended = 1;
}

#define REFUSE(code, ...) do { failed(code, 0, __VA_ARGS__); exit(1); } while (0)

/*
 * WHAT A FAILED PULL OR CREATE WAS, read from the engine's own sentence, in
 * the order the questions have to be asked: a full disk ends a download with
 * a write error that also names the registry, and a registry that cannot be
 * reached says nothing about whether the image exists. quay.io answers
 * `unauthorized` and docker.io `access to the resource is denied` for a
 * repository that is not there.
 */
static const char *classify(const char *text)
{
	static const struct {
		const char *code;
		const char *says;
	} T[] = {
		{ "no-space", "no space left on device" },
		{ "no-space", "quota exceeded" },
		{ "offline", "no such host" },
		{ "offline", "network is unreachable" },
		{ "offline", "no route to host" },
		{ "offline", "name resolution" },
		{ "offline", "server misbehaving" },
		{ "offline", "connection refused" },
		{ "offline", "connection reset" },
		{ "offline", "connection timed out" },
		{ "offline", "i/o timeout" },
		{ "offline", "tls handshake timeout" },
		{ "offline", "deadline exceeded" },
		{ "not-found", "manifest unknown" },
		{ "not-found", "name unknown" },
		{ "not-found", "unauthorized" },
		{ "not-found", "resource is denied" },
		{ "not-found", "not found" },
		{ "not-found", "invalid reference format" },
	};

	for (size_t i = 0; i < sizeof(T) / sizeof(*T); i++)
		if (strcasestr(text, T[i].says))
			return T[i].code;
	return "failed";
}

/* ── the image ─────────────────────────────────────────────────────────── */

/*
 * `podman pull` WITH ITS STDERR READ LINE BY LINE, for a program watching:
 * without a terminal podman prints one `Copying blob <digest>` as each layer
 * starts and no byte count, so a layer is the one step there is. Every line
 * goes on to stderr; the last one that says something is kept in `why`.
 */
static int pull_watched(const char *ref, char *why, size_t n)
{
	KbArgv a = {0};
	int fd[2], st, layers = 0;
	char *line = NULL;
	size_t cap = 0;
	pid_t pid;
	FILE *f;

	why[0] = '\0';
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "pull");
	kb_argv_add(&a, ref);
	kb_argv_end(&a);
	if (pipe(fd) != 0 || (pid = fork()) < 0)
		return kb_run(&a);
	if (pid == 0) {
		int null = open("/dev/null", O_RDWR);

		if (null >= 0) {
			dup2(null, STDIN_FILENO);
			dup2(null, STDOUT_FILENO);
		}
		dup2(fd[1], STDERR_FILENO);
		close(fd[0]);
		close(fd[1]);
		kb_child_reset_signals();
		execvp(a.v[0], (char *const *)a.v);
		_exit(127);
	}
	close(fd[1]);
	f = fdopen(fd[0], "r");
	while (f && getline(&line, &cap, f) >= 0) {
		line[strcspn(line, "\r\n")] = '\0';
		fprintf(stderr, "%s\n", line);
		if (!strncmp(line, "Copying blob ", 13)) {
			KbBuf j = {0};

			kb_buf_printf(&j, "{\"stage\":\"pull\",\"layer\":%d",
				      ++layers);
			emit(&j);
		} else if (*line) {
			kb_strlcpy(why, !strncmp(line, "Error: ", 7) ? line + 7
								    : line, n);
		}
	}
	free(line);
	if (f)
		fclose(f);
	while (waitpid(pid, &st, 0) < 0)
		if (errno != EINTR)
			return -1;
	return WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
}

/* The listed distribution `ref` names, or 0 bytes for any other image. */
static unsigned long long listed_bytes(const char *ref)
{
	BoxBase *b = kb_calloc(64, sizeof(*b));
	int n = box_bases_load(b, 64);
	unsigned long long bytes = 0;

	for (int i = 0; i < n && !bytes; i++)
		if (!strcmp(b[i].ref, ref))
			bytes = b[i].bytes;
	free(b);
	return bytes;
}

/*
 * `image:` IS AN ONLINE OPERATION AND SAYS SO BEFORE IT DOES ANYTHING. It
 * fetches unsigned content from somebody else's registry; KDOS_REQUIRE_SIG
 * does not cover it and pretending otherwise would be dishonest. The medium's
 * own bases are the trusted set.
 *
 * AN IMAGE ALREADY IN THE LOCAL STORE IS USED AS IT IS. `podman pull` always
 * asks a registry, even for an image built here: `kdos/<id>` resolves to
 * `localhost/kdos/<id>`, no registry answers at localhost, and every store
 * install would fail at the box after its image had built.
 *
 * 0, or -1 with the failure said.
 */
static int base_pull(const char *ref)
{
	char why[1024];
	KbArgv a = {0};
	int rc;

	if (image_exists(ref))
		return 0;
	stage("pull");
	fprintf(stderr,
		"==> %s is an OCI image: this reaches the network and fetches\n"
		"    content nobody in /etc/kdos/keys has signed. The packs on\n"
		"    your medium are the offline, verifiable alternative.\n", ref);
	if (make_json) {
		if (pull_watched(ref, why, sizeof(why)) == 0)
			return 0;
		failed(classify(why), 0, "could not fetch %s: %s", ref,
		       why[0] ? why : "podman gave no reason");
		return -1;
	}
	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "pull");
	kb_argv_add(&a, ref);
	kb_argv_end(&a);
	rc = kb_run(&a);
	if (rc != 0)
		failed("failed", 0, "could not fetch %s", ref);
	return rc != 0 ? -1 : 0;
}

/* ── the checks ────────────────────────────────────────────────────────── */

/* 1 when kdos-packd has the pack, 0 when not, -1 when it does not answer. */
static int pack_here(const char *id)
{
	char *list = pack_list();
	size_t l = strlen(id);
	int hit = 0;

	if (!list)
		return -1;
	for (char *s = list; s && *s && !hit;) {
		hit = strcspn(s, "\t\n") == l && !strncmp(s, id, l);
		s = strchr(s, '\n');
		if (s)
			s++;
	}
	free(list);
	return hit;
}

/*
 * NOTHING IS WRITTEN UNTIL THE PROFILE IS KNOWN GOOD. A base that names
 * nothing — none at all, `image:` with no reference, `pack:` with no id,
 * `box:` of a box with no pack or image base — or a store base whose image is
 * not in the local store ends the create with one line and leaves every file
 * as it was.
 */
static void make_check(Make *m)
{
	Profile *p = &m->p;
	const char *box = p->name;

	/*
	 * `box:<src>` RESOLVES TO <src>'S OWN BASE, IN PLACE. Clone another
	 * box's LOWER stack, not its upper: a clone starts from the same
	 * software with an empty workspace, which is what somebody asking for
	 * one means. `kdos-box clone` copies the upper as well and is the other
	 * verb. The resolved base is what is saved and what the lanes below
	 * take; saving `box:` would resolve it again for ever.
	 */
	if (!strncmp(p->base, "box:", 4)) {
		Profile src;

		if (!box_name_ok(p->base + 4))
			REFUSE("base", "box:<name> — " BOX_NAME_RULE);
		profile_load(&src, p->base + 4);
		if ((strncmp(src.base, "pack:", 5) || !src.base[5]) &&
		    (strncmp(src.base, "image:", 6) || !src.base[6]))
			REFUSE("base", "%s has no pack or image base to clone — "
			       "nothing was written", p->base + 4);
		kb_strlcpy(p->base, src.base, sizeof(p->base));
	}
	if (!strcmp(p->base, "pack:") || !strcmp(p->base, "image:"))
		REFUSE("base", "%s: base=%s names no %s — nothing was written",
		       box, p->base,
		       p->base[0] == 'p' ? "pack id" : "image reference");
	if (strncmp(p->base, "pack:", 5) && strncmp(p->base, "image:", 6))
		REFUSE("base", "%s: a box is made of something — base=pack:<id>, "
		       "base=image:<ref> or base=box:<name>", box);
	if (strpbrk(p->base, " \t"))
		REFUSE("base", "%s: base=%s is not one word — nothing was "
		       "written", box, p->base);
	/* podman would take it for an option of its own. */
	if (!strncmp(p->base, "image:-", 7))
		REFUSE("base", "%s: base=%s is no image reference — nothing was "
		       "written", box, p->base);
	/*
	 * A STORE IMAGE NEVER COMES FROM A REGISTRY. `kdos/<id>` is built on
	 * this machine by `kdos app install`, so when it is not in the local
	 * store a pull can only fail, after saying it reaches the network; the
	 * one way to the box is the install, which builds the image and makes
	 * the application's own box with the profile it finds. A box of any
	 * other name is created afterwards, by this verb, from the image the
	 * install built, so its refusal sends the create back round, not on to
	 * a box the install never makes.
	 */
	if (box_lane(p) == BOX_LANE_STORE) {
		const char *id = p->base + 6 + sizeof(STORE_IMG_PREFIX) - 1;
		char spec[MAX_LINE];
		KbArgv a = {0};
		int rc;

		kb_argv_add(&a, "podman");
		kb_argv_add(&a, "image");
		kb_argv_add(&a, "exists");
		kb_argv_add(&a, p->base + 6);
		kb_argv_end(&a);
		rc = kb_run(&a);
		/* A Debian package's box is `deb.<package>` with each `+` of
		 * the package written `_`; it is installed as `deb:<package>`.
		 * No Debian package name holds `_`, so the mapping reverses. */
		if (!strncmp(id, "deb.", 4)) {
			snprintf(spec, sizeof(spec), "deb:%s", id + 4);
			for (char *c = spec; *c; c++)
				if (*c == '_')
					*c = '+';
		} else {
			kb_strlcpy(spec, id, sizeof(spec));
		}
		/* An AppImage's image is made from its file and no command names
		 * that. */
		if (rc == 1 && !strncmp(id, STORE_APPIMAGE_PREFIX,
					sizeof(STORE_APPIMAGE_PREFIX) - 1))
			REFUSE("store-image", "%s: its AppImage is not installed "
			       "— open the file again to install it — nothing "
			       "was written", box);
		/* `image exists` answers 1 for an absent image; anything else
		 * is podman failing, which says nothing about the install. */
		if (rc == 1 && !strcmp(box, id))
			REFUSE("store-image", "%s: its application is not "
			       "installed — `kdos app install %s` builds its "
			       "image and makes the box — nothing was written",
			       box, spec);
		if (rc == 1)
			REFUSE("store-image", "%s: its image kdos/%s is not "
			       "installed — `kdos app install %s` builds it, "
			       "then this create can run — nothing was written",
			       box, id, spec);
		if (rc != 0)
			REFUSE("failed", "%s: podman could not look for %s in the "
			       "local store (exit %d) — nothing was written",
			       box, p->base + 6, rc);
	}
	/*
	 * A LISTED IMAGE THAT CANNOT FIT IS REFUSED BEFORE IT IS FETCHED.
	 * podman unpacks a layer as it arrives, so a full disk shows only
	 * after the download, and every other program of the user's has met it
	 * by then. An image of no known size is fetched unchecked.
	 */
	if (box_lane(p) == BOX_LANE_DISTROBOX && !image_exists(p->base + 6)) {
		unsigned long long bytes = listed_bytes(p->base + 6), have;
		char store[MAX_LINE];

		podman_storage_dir(store, sizeof(store));
		have = fs_free_bytes(store);
		if (bytes && have && have < bytes * MAKE_UNPACKED)
			REFUSE("no-space", "%s: %s needs about %s and %s is "
			       "free in %s — nothing was written", box,
			       p->base + 6, kb_human_size(bytes * MAKE_UNPACKED),
			       kb_human_size(have), store);
	}
}

/* `--dry-run`: the checks a create makes, and the one a pack box meets at its
 * compose, with nothing written and no network reached. */
static int make_dry(Make *m)
{
	Profile *p = &m->p;
	int pull = box_lane(p) == BOX_LANE_DISTROBOX &&
		   !image_exists(p->base + 6);
	unsigned long long bytes = pull ? listed_bytes(p->base + 6) : 0;
	static const char *const LANES[] = { "pack", "store", "distrobox" };
	KbBuf j = {0};

	if (box_lane(p) == BOX_LANE_PACK) {
		int here = pack_here(p->base + 5);

		if (here < 0)
			REFUSE("packd", "kdos-packd is not running");
		if (!here)
			REFUSE("not-found", "there is no pack named %s",
			       p->base + 5);
	}
	if (!make_json) {
		printf("%s can be created from %s%s%s%s\n", p->name, p->base,
		       pull ? " — it is fetched first" : "",
		       bytes ? ", " : "", bytes ? kb_human_size(bytes) : "");
		return 0;
	}
	kb_buf_str(&j, "{\"stage\":\"checked\",\"box\":");
	json_text(&j, p->name);
	kb_buf_printf(&j, ",\"lane\":\"%s\",\"base\":", LANES[box_lane(p)]);
	json_text(&j, p->base);
	kb_buf_printf(&j, ",\"pull\":%s,\"bytes\":%llu", pull ? "true" : "false",
		      bytes);
	emit(&j);
	return 0;
}

/* ── the first start ───────────────────────────────────────────────────── */

static int setup_seconds(void)
{
	const char *env = getenv("KDOS_BOX_SETUP_WAIT");
	char *end;
	long v;

	if (!env || !*env)
		return MAKE_SETUP_WAIT;
	v = strtol(env, &end, 10);
	return !*end && v >= 1 && v <= 3600 ? (int)v : MAKE_SETUP_WAIT;
}

static char setup_said[512];

/* A line of the box's init. distrobox-init names each of its steps
 * `distrobox: <step>...`; what else it prints goes on to stderr for a
 * program watching, and the steps alone for a person. Its shell's trace, a
 * `+` in front of each command, is a thousand lines with the root password
 * it sets and clears among them, and is for nobody. */
static void setup_line(const char *text)
{
	static const char step[] = "distrobox: ";
	char say[256];
	size_t l;

	if (strncmp(text, step, sizeof(step) - 1)) {
		if (make_json && *text && *text != '+' &&
		    strcmp(text, "container_setup_done"))
			fprintf(stderr, "%s\n", text);
		if (!strncmp(text, "Error: ", 7))
			kb_strlcpy(setup_said, text + 7, sizeof(setup_said));
		return;
	}
	kb_strlcpy(say, text + sizeof(step) - 1, sizeof(say));
	l = strlen(say);
	while (l && say[l - 1] == '.')
		say[--l] = '\0';
	if (make_json) {
		KbBuf j = {0};

		kb_buf_str(&j, "{\"stage\":\"setup\",\"step\":");
		json_text(&j, say);
		emit(&j);
	}
	fprintf(stderr, "    %s\n", say);
}

/*
 * WHETHER THE FIRST SETUP OF A DISTROBOX GOT ITS PACKAGES. distrobox-init
 * installs sudo with the rest of what it needs, and announces a finished
 * setup even when that install failed for want of a network; a box without
 * sudo is therefore a box whose setup never finished. 1 when it has it, 0
 * when the box answered that it does not, -1 when it could not be asked.
 */
static int setup_whole(const char *box)
{
	KbArgv a = {0};
	char out[64] = "";

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "exec");
	kb_argv_add(&a, box);
	kb_argv_add(&a, "sh");
	kb_argv_add(&a, "-c");
	kb_argv_add(&a, "if command -v sudo >/dev/null; then echo found; "
			"else echo none; fi");
	kb_argv_end(&a);
	kb_run_capture(&a, out, sizeof(out));
	return !strcmp(out, "found") ? 1 : !strcmp(out, "none") ? 0 : -1;
}

/*
 * START THE BOX AND WAIT FOR ITS SETUP. What goes wrong here leaves the box:
 * it is made, and its setup runs again at its next start, so `kdos-box start
 * <box> --wait` is the second try. 0 or BOX_EXIT_UNSET.
 */
static int make_ready(const Profile *p)
{
	const char *box = p->name;
	int secs = setup_seconds(), rc;

	stage("setup");
	if (!box_setup_done(box))
		fprintf(stderr, "==> Setting up %s; the first time can take a "
				"few minutes\n", box);
	setup_said[0] = '\0';
	if (pack_box_start(box) != 0) {
		failed("setup-failed", 1, "%s did not start: %s", box,
		       pack_box_error());
		return BOX_EXIT_UNSET;
	}
	rc = box_setup_watch(box, secs, setup_line);
	if (rc == -1) {
		failed("setup-timeout", 1, "%s did not finish setting up in %d "
		       "s — its init's output is in `podman logs %s`", box,
		       secs, box);
		return BOX_EXIT_UNSET;
	}
	if (rc != 0) {
		failed("setup-failed", 1, "%s stopped before it was ready%s%s — "
		       "its init's output is in `podman logs %s`", box,
		       setup_said[0] ? ": " : "", setup_said, box);
		return BOX_EXIT_UNSET;
	}
	if (box_lane(p) == BOX_LANE_DISTROBOX && setup_whole(box) == 0) {
		failed("setup-failed", 1, "the box %s did not finish its first "
		       "setup: it has no sudo, and the network is needed the "
		       "first time", box);
		return BOX_EXIT_UNSET;
	}
	stage_done("ready", p);
	if (shared)
		shared->ended = 1;
	return 0;
}

/* ── the create ────────────────────────────────────────────────────────── */

/* The profile as a create found it: deleted when the create wrote it, its
 * old text back when one was there (a profile `remove` kept). */
static void profile_restore(const char *box, const char *was)
{
	char *pp = profile_path(box);

	if (was)
		kb_write_file_atomic(pp, was);
	else
		unlink(pp);
	free(pp);
}

/* The container itself, by the profile's lane. 0, or a status with the
 * failure said. */
static int make_container(Make *m)
{
	Profile *p = &m->p;
	char merged[MAX_LINE];
	int rc;

	/* The box's private runtime directory is a volume source of every
	 * create below but distrobox's, and podman refuses a missing one. */
	if (box_lane(p) != BOX_LANE_DISTROBOX && rundir_prepare(p) != 0) {
		failed("failed", 0, "%s: its private runtime directory could "
		       "not be made", p->name);
		return 1;
	}
	if (!strncmp(p->base, "pack:", 5)) {
		stage("create");
		rc = pack_compose(p->name, p->base + 5, merged, sizeof(merged));
		if (rc < 0) {
			failed("packd", 0, "kdos-packd is not running");
			return 1;
		}
		if (rc != 0) {
			failed(pack_here(p->base + 5) == 0 ? "not-found"
							   : classify(merged),
			       0, "%s", merged);
			return 1;
		}
		rc = pack_box_create(p, merged, NULL, 0, 0);
		if (rc == 0)
			return 0;
		pack_decompose(p->name);
		/*
		 * A CREATE THAT FAILS MUST SAY SO. pack_box_create prints
		 * podman's last line, and there are runs where podman prints
		 * nothing at all — a bare exit 125 reads as nothing. The one
		 * cause this program can name for itself is the live session:
		 * an overlay upper cannot sit on overlayfs, which is what
		 * $HOME is on a booted ISO, and it is the same reading `kdos
		 * doctor` already reports. Anything else is podman's to
		 * explain and this says which exit status it gave.
		 */
		if (fs_is_overlay(kb_home_dir()))
			failed("live-session", 0, "%s: $HOME is on overlayfs (a "
			       "live session), so a box's overlay upper has "
			       "nowhere to go — a persistent box needs an "
			       "installed system", p->name);
		else
			failed(classify(pack_box_error()), 0, "%s: podman could "
			       "not create the box (exit %d)", p->name, rc);
		return rc;
	}
	if (base_pull(p->base + 6) != 0)
		return 1;
	stage("create");
	kb_strlcpy(p->image, p->base + 6, sizeof(p->image));
	/* An image this machine built for the store is made the way a pack box
	 * is, with its own runtime directory; anybody else's image is
	 * distrobox's, whose init expects the session's. */
	rc = box_lane(p) == BOX_LANE_STORE ? pack_box_create(p, NULL, NULL, 0, 0)
					   : box_create(p);
	/* podman's or distrobox's own sentence is on stderr already; for a
	 * program it is the error's text. */
	if (rc != 0 && make_json)
		failed(classify(pack_box_error()), 0, "%s was not created: %s",
		       p->name, pack_box_error());
	return rc;
}

/*
 * A CLONE COPIES THE WORK AS WELL AS THE SOFTWARE; that is the difference
 * between `clone` and `create base=box:<name>`. The copy is made in the box's
 * user namespace, as a snapshot's is, into a new box whose stack is released
 * first, so no overlay reads its upper while it is written. Only a pack box
 * has an upper: any other keeps its writes in its container, and its clone
 * says that they stayed behind. A copy that fails is a failed clone, its
 * partial upper removed: the new box would otherwise start with part of the
 * work and nothing to say which part.
 */
static int make_copy(Make *m)
{
	char from[MAX_LINE], to[MAX_LINE], req[256], msg[512];
	char *bd = box_dir(m->from), *nd = box_dir(m->p.name);

	snprintf(from, sizeof(from), "%s/upper", bd);
	snprintf(to, sizeof(to), "%s/upper", nd);
	free(bd);
	free(nd);
	if (!kb_is_dir(from))
		return 0;
	stage("copy");
	if (!strncmp(m->p.base, "pack:", 5)) {
		snprintf(req, sizeof(req), "decompose %s", m->p.name);
		if (packd_ask(req, msg, sizeof(msg)) == 1 &&
		    !strstr(msg, "is not composed")) {
			failed("failed", 1, "%s's root is mounted and could not "
			       "be released, so %s's work was not copied into "
			       "it: %s", m->p.name, m->from, msg);
			return 1;
		}
	}
	if (kb_mkdir_p(to) == 0 && userns_tree("cp", from, to) == 0)
		return 0;
	if (box_tree_remove(to) != 0)
		failed("failed", 1, "could not copy %s's work into %s, and the "
		       "partial copy %s could not be removed", m->from,
		       m->p.name, to);
	else
		failed("failed", 1, "could not copy %s's work; %s was created "
		       "with an empty writable layer", m->from, m->p.name);
	return 1;
}

/* Everything a create does, in the child. */
static int make_work(Make *m)
{
	Profile *p = &m->p;
	const char *box = p->name;
	int rc;

	if (box_exists(box)) {
		failed("exists", 1, "%s already exists", box);
		return 1;
	}
	make_check(m);
	if (m->dry)
		return make_dry(m);

	shared->wrote = 1;
	profile_save(p);
	rc = make_container(m);
	/* The parent takes away what this wrote (box_make). */
	if (rc != 0)
		return rc;
	shared->made = 1;
	box_rules_refresh();
	if (m->from[0] && make_copy(m) != 0)
		return 1;

	stage_done("created", p);
	if (!make_json) {
		/* The line that enters a box is this program's, printed here
		 * for every lane; box_create drops distrobox's own "To enter,
		 * run:" and the `distrobox enter` under it. */
		printf("%s created — enter it with: kdos-box enter %s\n", box,
		       box);
		profile_print(p);
		fflush(stdout);
	}
	if (m->from[0] && !make_json) {
		if (box_lane(p) != BOX_LANE_PACK)
			printf("%s: its software and settings are cloned; what "
			       "%s installed or changed inside itself is in its "
			       "container and was not copied\n", box, m->from);
		if (p->privhome)
			printf("%s: its private home starts empty\n", box);
	}
	if (!m->wait)
		shared->ended = 1;
	return m->wait ? make_ready(p) : 0;
}

/*
 * WHAT A FAILED OR CANCELLED CREATE MADE, TAKEN AWAY AGAIN. The container goes
 * only when it carries this run's BOX_MAKE_LABEL: one under the same name that
 * somebody else made in the meantime is theirs, and so is the stack under it.
 * The box's directories go only when they were not there before; in one that
 * was, the layer goes when it was not, or the name's next box would start on
 * part of a copy. An image that was fetched whole stays: the next try would
 * fetch it again.
 */
static void make_undo(Make *m)
{
	const char *box = m->p.name;
	KbArgv a = {0};
	char label[64] = "", scope[1024], msg[512];
	int held;

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "inspect");
	kb_argv_add(&a, "--type");
	kb_argv_add(&a, "container");
	kb_argv_add(&a, "--format");
	kb_argv_add(&a, "{{index .Config.Labels \"" BOX_MAKE_LABEL "\"}}");
	kb_argv_add(&a, box);
	kb_argv_end(&a);
	kb_proc_verbose = 0;
	kb_run_capture(&a, label, sizeof(label));
	label[strcspn(label, "\r\n")] = '\0';
	if (!strcmp(label, box_make_token)) {
		KbArgv r = {0};
		int scoped = box_cgroup_scope(box, scope, sizeof(scope)) == 1;

		box_stop_many(&box, 1, 3);
		kb_argv_add(&r, "podman");
		kb_argv_add(&r, "rm");
		kb_argv_add(&r, "-f");
		kb_argv_add(&r, box);
		kb_argv_end(&r);
		if (kb_run(&r) != 0)
			kb_warn("%s could not be removed again — `kdos-box "
				"remove %s --force --purge` does it", box, box);
		if (scoped)
			box_scope_reap("/sys/fs/cgroup", scope,
				       BOX_SCOPE_WAIT_MS);
	} else if (box_exists(box)) {
		return;
	}
	held = box_stack_release(box, msg, sizeof(msg)) != 0;
	if (held) {
		kb_warn("%s's root could not be released, so its writable layer "
			"is kept: %s", box, msg);
	} else if (!m->had_dir) {
		char *d = box_dir(box);

		box_tree_remove(d);
		free(d);
	} else if (!m->had_upper) {
		static const char *const PARTS[] = { "upper", "work" };
		char *d = box_dir(box);

		for (int i = 0; i < 2; i++) {
			char *part = kb_path_join(d, PARTS[i]);

			box_tree_remove(part);
			free(part);
		}
		free(d);
	}
	if (!held && !m->had_home) {
		char *d = profile_home(box);

		box_tree_remove(d);
		free(d);
	}
	profile_restore(box, m->was);
	box_rules_refresh();
}

/* The terminal's foreground to `pgrp`, when this program has it to give:
 * podman asks there which registry a short name means, and a background
 * group that reads a terminal is stopped. */
static void hand_terminal(pid_t pgrp)
{
	void (*old)(int) = signal(SIGTTOU, SIG_IGN);

	tcsetpgrp(STDIN_FILENO, pgrp);
	signal(SIGTTOU, old);
}

/* The child's whole group ended: SIGTERM, ten seconds, SIGKILL. This process
 * takes in what the child leaves behind, so that none of it is a zombie that
 * still counts as a member. */
static void end_group(pid_t pid)
{
	prctl(PR_SET_CHILD_SUBREAPER, 1);
	kill(-pid, SIGTERM);
	kill(-pid, SIGCONT);
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; i < (pass ? 20 : 100); i++) {
			while (waitpid(-1, NULL, WNOHANG) > 0)
				;
			if (kill(-pid, 0) != 0)
				return;
			usleep(100000);
		}
		kill(-pid, SIGKILL);
	}
}

/*
 * THE SIGNALS ARE TAKEN BY sigwaitinfo, BLOCKED, so none is lost between a
 * look at a flag and the wait that follows it. One this program was started
 * with ignored (a shell's background job ignores SIGINT, `nohup` SIGHUP)
 * stays ignored. Typed at the terminal a Ctrl-C reaches the child's group,
 * which has the foreground, and the child's death by it is the same cancel.
 */
static int box_make(Make *m)
{
	static const int SIGS[] = { SIGTERM, SIGINT, SIGHUP };
	sigset_t set, old;
	unsigned char rnd[16];
	char *d;
	int tty, st = 0, got = 0;
	pid_t pid;

	/* podman's stderr reaches the person from the first podman call on: a
	 * create is a person asking for a box once, and when podman refuses,
	 * its sentence is the whole diagnosis. `pack_box_ensure`, which is what
	 * a launch calls, is left quiet. */
	kb_proc_verbose = 1;
	if (make_json)
		signal(SIGPIPE, SIG_IGN);

	d = profile_path(m->p.name);
	m->was = kb_read_whole(d, NULL);
	free(d);
	d = box_dir(m->p.name);
	m->had_dir = kb_path_exists(d);
	{
		char *up = kb_path_join(d, "upper");

		m->had_upper = kb_path_exists(up);
		free(up);
	}
	free(d);
	d = profile_home(m->p.name);
	m->had_home = kb_path_exists(d);
	free(d);
	if (getrandom(rnd, sizeof(rnd), 0) != (ssize_t)sizeof(rnd))
		kb_die("no random number for the box's label: %s",
		       strerror(errno));
	for (size_t i = 0; i < sizeof(rnd); i++)
		snprintf(box_make_token + 2 * i, 3, "%02x", rnd[i]);
	shared = mmap(NULL, sizeof(*shared), PROT_READ | PROT_WRITE,
		      MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (shared == MAP_FAILED)
		kb_die("mmap: %s", strerror(errno));

	sigemptyset(&set);
	sigaddset(&set, SIGCHLD);
	for (size_t i = 0; i < sizeof(SIGS) / sizeof(*SIGS); i++) {
		struct sigaction sa;

		if (sigaction(SIGS[i], NULL, &sa) == 0 &&
		    sa.sa_handler != SIG_IGN)
			sigaddset(&set, SIGS[i]);
	}
	signal(SIGCHLD, SIG_DFL);
	sigprocmask(SIG_BLOCK, &set, &old);
	tty = tty_foreground(STDIN_FILENO);
	fflush(stdout);
	fflush(stderr);
	pid = fork();
	if (pid < 0)
		kb_die("fork: %s", strerror(errno));
	if (pid == 0) {
		setpgid(0, 0);
		if (tty)
			hand_terminal(getpid());
		sigprocmask(SIG_SETMASK, &old, NULL);
		exit(make_work(m));
	}
	setpgid(pid, pid);
	if (tty)
		hand_terminal(pid);

	for (;;) {
		int s = sigwaitinfo(&set, NULL);

		if (s < 0)
			continue;
		if (s != SIGCHLD) {
			got = s;
			break;
		}
		if (waitpid(pid, &st, WNOHANG | WUNTRACED) != pid)
			continue;
		if (WIFSTOPPED(st)) {
			/* Ctrl-Z: this program stops as well, or the shell
			 * would wait for it for ever. */
			if (tty)
				hand_terminal(getpgrp());
			raise(SIGSTOP);
			if (tty)
				hand_terminal(pid);
			kill(-pid, SIGCONT);
			continue;
		}
		break;
	}
	if (tty)
		hand_terminal(getpgrp());
	if (!got && WIFEXITED(st)) {
		if (shared->wrote && !shared->made)
			make_undo(m);
		free(m->was);
		return WEXITSTATUS(st);
	}
	/* Also when the child died by itself: what it ran is in its group and
	 * outlives it. */
	end_group(pid);
	if (!got)
		got = WTERMSIG(st);
	/* The last line was said as the signal came, and what it says holds: a
	 * box that is there stays, and a failed create leaves nothing. */
	if (shared->ended) {
		if (shared->wrote && !shared->made)
			make_undo(m);
		free(m->was);
		return 128 + got;
	}
	if (shared->wrote)
		make_undo(m);
	free(m->was);
	if (got == SIGTERM || got == SIGINT || got == SIGHUP)
		failed("cancelled", 0, "%s was not created: it was cancelled",
		       m->p.name);
	else
		failed("failed", 0, "%s was not created: %s", m->p.name,
		       strsignal(got));
	return 128 + got;
}

/* ── the command lines ─────────────────────────────────────────────────── */

/* The options a create takes wherever they stand, and every other word a
 * key=value read into the profile. `nobase` refuses a base: the verb's own
 * operand is what the box is made of. */
static void make_words(Make *m, int argc, char **argv, int nobase)
{
	char why[1024];

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--dry-run"))
			m->dry = 1;
		else if (!strcmp(argv[i], "--wait"))
			m->wait = 1;
		else if (!strcmp(argv[i], "--progress=json"))
			make_json = 1;
	}
	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--dry-run") || !strcmp(argv[i], "--wait") ||
		    !strcmp(argv[i], "--progress=json"))
			continue;
		if (nobase && !strncmp(argv[i], "base", 4) &&
		    argv[i][4 + strspn(argv[i] + 4, " \t")] == '=')
			REFUSE("base", "'%s': the box is made of what it is "
			       "cloned or imported from — nothing was written",
			       argv[i]);
		if (profile_word(&m->p, argv[i], why, sizeof(why)) != 0)
			REFUSE("value", "%s", why);
	}
}

static int asks_json(int argc, char **argv)
{
	for (int i = 0; i < argc; i++)
		if (!strcmp(argv[i], "--progress=json"))
			return 1;
	return 0;
}

int cmd_box_create(int argc, char **argv)
{
	Make *m = kb_calloc(1, sizeof(*m));
	int rc;

	if (argc < 1 || argv[0][0] == '-') {
		fprintf(stderr, "usage: kdos-box create <name> [--dry-run] "
				"[--wait] [--progress=json] [key=value ...]\n");
		return 2;
	}
	make_json = asks_json(argc, argv);
	if (!box_name_ok(argv[0]))
		REFUSE("name", BOX_NAME_RULE);
	profile_load(&m->p, argv[0]);
	make_words(m, argc - 1, argv + 1, 0);
	rc = box_make(m);
	free(m);
	return rc;
}

int box_make_over(const char *name, const char *base, int argc, char **argv)
{
	Make *m = kb_calloc(1, sizeof(*m));
	int rc;

	make_json = asks_json(argc, argv);
	profile_load(&m->p, name);
	kb_strlcpy(m->p.base, base, sizeof(m->p.base));
	make_words(m, argc, argv, 1);
	rc = box_make(m);
	free(m);
	return rc;
}

/*
 * WHAT A REMOVED BOX OF THE CLONE'S NAME LEFT, or NULL: its profile, whose
 * settings the source's would replace; its layer, which would be mixed with
 * the copy; and its private home, which the clone would take for its own. A
 * distrobox's private home is the directory itself, another lane's the `home`
 * in it.
 */
static char *clone_leftover(const Profile *p)
{
	char *conf = profile_path(p->name), *d, *in;

	if (kb_path_exists(conf))
		return conf;
	free(conf);
	d = box_dir(p->name);
	in = kb_path_join(d, "upper");
	free(d);
	if (box_lane(p) == BOX_LANE_PACK && kb_path_exists(in))
		return in;
	free(in);
	if (!p->privhome)
		return NULL;
	d = profile_home(p->name);
	if (box_lane(p) != BOX_LANE_DISTROBOX) {
		in = kb_path_join(d, "home");
		free(d);
		d = in;
	}
	if (kb_path_exists(d)) {
		char **names = kb_listdir(d, NULL);
		int any = names && *names;

		kb_strv_free(names);
		if (any)
			return d;
	}
	free(d);
	return NULL;
}

/*
 * `kdos-box clone <src> <dst>`: EVERY KEY OF THE SOURCE'S PROFILE, its base
 * and its limits with its network and its home, and then what the command
 * line says: a clone that kept the base alone would reach everything its
 * source was told not to. The title stays behind, since two boxes with one
 * title cannot be told apart. A word of the source's file this program
 * refused or did not know is not carried over.
 */
int cmd_box_clone(int argc, char **argv)
{
	Make *m;
	const char *src, *dst;
	char *left;
	int has, rc;

	if (argc < 2 || argv[0][0] == '-' || argv[1][0] == '-') {
		fprintf(stderr, "usage: kdos-box clone <src> <dst> [--dry-run] "
				"[--wait] [--progress=json] [key=value ...]\n");
		return 2;
	}
	src = argv[0];
	dst = argv[1];
	make_json = asks_json(argc, argv);
	if (!box_name_ok(src) || !box_name_ok(dst))
		REFUSE("name", BOX_NAME_RULE);
	m = kb_calloc(1, sizeof(*m));
	has = profile_load(&m->p, src);
	if (!has && !box_exists(src))
		REFUSE("not-found", "there is no box named %s", src);
	if (!m->p.base[0])
		REFUSE("base", "%s has no pack or image base to clone", src);
	kb_strlcpy(m->p.name, dst, sizeof(m->p.name));
	kb_strlcpy(m->from, src, sizeof(m->from));
	m->p.title[0] = '\0';
	m->p.nunknown = m->p.nbad = 0;
	make_words(m, argc - 2, argv + 2, 1);
	if ((left = clone_leftover(&m->p)) && !box_exists(dst)) {
		failed("exists", 1, "%s is a removed box's — `kdos-box remove "
		       "%s --purge --data` deletes what it left — nothing was "
		       "written", left, dst);
		exit(1);
	}
	free(left);
	rc = box_make(m);
	if (rc == 0 && !make_json && !m->dry)
		printf("%s cloned to %s\n", src, dst);
	free(m);
	return rc;
}

int cmd_box_start(int argc, char **argv)
{
	const char *box = NULL;
	Profile p;
	int wait = 0, bad = 0;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--wait"))
			wait = 1;
		else if (!strcmp(argv[i], "--progress=json"))
			make_json = 1;
		else if (!box && argv[i][0] != '-')
			box = argv[i];
		else
			bad = 1;
	}
	if (!box || bad || (make_json && !wait)) {
		fprintf(stderr, "usage: kdos-box start <name> [--wait "
				"[--progress=json]]\n");
		return 2;
	}
	if (!box_name_ok(box))
		REFUSE("name", BOX_NAME_RULE);
	if (!box_exists(box)) {
		if (make_json)
			REFUSE("not-found", "%s is not created", box);
		die_not_created(box);
	}
	if (!wait)
		return pack_box_start(box);
	if (make_json)
		signal(SIGPIPE, SIG_IGN);
	kb_proc_verbose = 1;
	profile_load(&p, box);
	return make_ready(&p);
}

/* ── install ───────────────────────────────────────────────────────────── */

/*
 * THE ONE SCRIPT AN INSTALL RUNS IN A BOX, as the box's root. Its text is
 * fixed and the packages are its positional parameters, after a `--` every
 * one of these managers reads as the end of its options: a name spliced into
 * the text would run as root whatever it said.
 *
 * It names the manager on stderr before the first manager command: a first
 * install in a new box starts with minutes of index downloads. apt-get, never
 * apt, which warns on every call that it has no stable interface; with
 * DEBIAN_FRONTEND=noninteractive, since nobody can answer a package's
 * question, and with names read as names: left alone, apt-get takes one it
 * does not find for a regular expression, and `gnome.mine` installs every
 * package it matches. pacman upgrades what is there as it installs (-Syu): a package
 * of a fresh index over older libraries is the one state Arch does not
 * support. 69 is BOX_EXIT_NO_MANAGER.
 */
static const char INSTALL_SH[] =
	"say() {\n"
	"  echo \"==> Running $1 inside the box (a few minutes the first time)\" >&2\n"
	"}\n"
	"if command -v apt-get >/dev/null; then\n"
	"  say apt-get\n"
	"  export DEBIAN_FRONTEND=noninteractive\n"
	"  apt-get update && apt-get install -y "
	"-o APT::Cmd::Pattern-Only=true -- \"$@\"\n"
	"elif command -v dnf >/dev/null; then\n"
	"  say dnf\n"
	"  dnf install -y -- \"$@\"\n"
	"elif command -v pacman >/dev/null; then\n"
	"  say pacman\n"
	"  pacman -Syu --noconfirm --needed -- \"$@\"\n"
	"elif command -v zypper >/dev/null; then\n"
	"  say zypper\n"
	"  zypper --non-interactive install -- \"$@\"\n"
	"elif command -v apk >/dev/null; then\n"
	"  say apk\n"
	"  apk add -U -- \"$@\"\n"
	"else\n"
	"  exit 69\n"
	"fi\n";

/* A package's name, with a version or an architecture after it: what a
 * manager reads as a name. A path would install a file of the box's, a `-` at
 * the end is apt-get's word for a removal, and one in front an option. */
static int package_ok(const char *s)
{
	size_t l = strlen(s);

	if (!l || l > 200 || !isalnum((unsigned char)s[0]) || s[l - 1] == '-')
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && !strchr("+._:@=~-", *s))
			return 0;
	return 1;
}

int cmd_box_install(int argc, char **argv)
{
	Profile p;
	KbArgv a = {0};
	const char *box;
	int rc, lane;

	if (argc < 2) {
		fprintf(stderr, "usage: kdos-box install <name> <package> ...\n");
		return 2;
	}
	box = argv[0];
	if (!box_name_ok(box))
		kb_die(BOX_NAME_RULE);
	if (argc > KB_MAX_ARGV - 24)
		kb_die("too many packages for one install");
	for (int i = 1; i < argc; i++)
		if (!package_ok(argv[i]))
			kb_die("'%s' is no package name — nothing was installed",
			       argv[i]);
	if (!box_exists(box)) {
		if (!box_known(box))
			kb_die("there is no box named %s", box);
		die_not_created(box);
	}
	profile_load(&p, box);
	lane = box_lane(&p);
	kb_proc_verbose = 1;
	if (pack_box_start(box) != 0)
		kb_die("could not start %s", box);
	if (!box_setup_done(box)) {
		fprintf(stderr, "==> Setting up %s; the first time can take a "
				"few minutes\n", box);
		rc = box_setup_watch(box, setup_seconds(), setup_line);
		if (rc != 0) {
			kb_warn("%s did not finish setting up — its init's "
				"output is in `podman logs %s`", box, box);
			return BOX_EXIT_UNSET;
		}
	}
	/* A box with no profile is somebody's own distrobox, and its base says
	 * nothing of its lane. */
	if ((lane == BOX_LANE_DISTROBOX || !p.base[0]) && setup_whole(box) == 0) {
		kb_warn("the box %s did not finish its first setup: it has no "
			"sudo, and the network is needed the first time", box);
		return BOX_EXIT_UNSET;
	}
	if (lane == BOX_LANE_STORE)
		kb_warn("%s is a store application's box: what is installed in "
			"it goes when the application is updated or removed",
			box);
	else if (lane == BOX_LANE_PACK && p.base[0] &&
		 p.persist != PERSIST_PERSISTENT)
		kb_warn("%s is %s: what is installed in it goes when it stops",
			box, persist_name(p.persist));

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "exec");
	kb_argv_add(&a, "--user");
	kb_argv_add(&a, "root:root");
	kb_argv_add(&a, "--workdir");
	kb_argv_add(&a, "/");
	kb_argv_add(&a, "--env=HOME=/root");
	kb_argv_add(&a, box);
	kb_argv_add(&a, "sh");
	kb_argv_add(&a, "-c");
	kb_argv_add(&a, INSTALL_SH);
	kb_argv_add(&a, "sh");
	for (int i = 1; i < argc; i++)
		kb_argv_add(&a, argv[i]);
	kb_argv_end(&a);
	fflush(stdout);
	rc = kb_run_tty(&a);
	if (rc == BOX_EXIT_NO_MANAGER)
		kb_warn("%s has none of apt-get, dnf, pacman, zypper or apk",
			box);
	else if (rc != 0)
		kb_warn("the install in %s failed (exit %d)", box, rc);
	return rc;
}
