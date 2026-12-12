/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos season — the holiday look, on and off
 *
 *   kdos season on [--snow] [--splash]
 *   kdos season off
 *   kdos season status [--json]
 *
 * WHAT IT SWITCHES, AND ONLY WHERE THE VALUE IS KDOS'S: each desktop showing
 * a KDOS-<Title> accent picture (or the theme's default, an empty Image)
 * takes the accent's winter picture, org.kdos.winter.<accent> from
 * kdos-addons, or with --snow the Snowfall wallpaper over that picture; the
 * lock screen's picture, under the same rule; the sound theme, from `kdos`
 * (or none set) to `kdos-winter`; and with --splash the boot splash's motion
 * and the login screen's picture, the machine's half, through kdos-powerd
 * (`kdos-power splash snow`). A wallpaper, sound theme or lock screen the
 * person picked is never touched. Nothing here looks at the date: the
 * switch is a person's, and the December Welcome page only offers it.
 *
 * OFF PUTS BACK WHAT ON FOUND. The KConfig keys are recorded before the
 * first write in $XDG_CONFIG_HOME/kdos/season and written back raw
 * (keyrec.c), so kdeglobals and kscreenlockerrc come back byte for byte; a
 * key the person changed again while the look was on no longer holds what
 * `on` wrote, and is left as they set it. The
 * desktops live in plasmashell's own appletsrc, which plasmashell holds in
 * memory and rewrites, so they are moved through its scripting interface:
 * `on` records each desktop it moved with the Image it had, under
 * [Desktops], and `off` gives each back its plugin and that Image, unless
 * the person has since picked another picture there. A recorded KDOS-*
 * picture comes back as the accent in force, so an accent chosen while the
 * look was on is kept; `kdos theme` moves the winter pictures to the new
 * accent's while it is on (kdt_season_follow).
 *
 * Phosphor mode's CRT splash outranks the snow: with Phosphor mode on,
 * --splash is recorded and the motion stays `phosphor`, and Phosphor mode's
 * own off puts `snow` back while the season holds it (kdt_season_splash).
 *
 * --snow is refused on a software renderer, exit 3, before anything is
 * written (snow_supported); `status --json` says which in "snow_supported",
 * so the Welcome page offers the option only where it can be turned on.
 * ---------------------------------
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kdos-tools.h"

#define SHELL "org.kde.plasmashell"
#define KWIN "org.kde.KWin"
#define WINTER_DIR "/usr/share/wallpapers/org.kdos.winter."
#define SNOWFALL "org.kdos.snowfall"

static const char REFUSE_SESSION[] =
	"the holiday look needs a running Plasma session";
static const char REFUSE_SNOW[] =
	"falling snow needs GPU rendering (this session renders in software)";

static const char *const ORDER[] = { "Settings", "State", "Desktops",
				     "Saved", "Unset", NULL };

#define SOUNDS_GROUP "Sounds"
#define LOCK_FILE "kscreenlockerrc"
#define LOCK_GROUP "Greeter][Wallpaper][org.kde.image][General"

static void st_load(KdtRec *s)
{
	kdt_rec_load(s, "kdos/season", ORDER);
}

static int st_on(KdtRec *s)
{
	return kdt_kcfg_bool(kdt_rec_get(s, "State", "On"), 0);
}

static int st_opt(KdtRec *s, const char *key)
{
	return kdt_kcfg_bool(kdt_rec_get(s, "Settings", key), 0);
}

/* The machine's splash should rest on `snow`: the look is on with --splash.
 * Phosphor mode's off asks, so it puts back snow rather than Modern. */
int kdt_season_splash(void)
{
	KdtRec s = { 0 };
	int on;

	st_load(&s);
	on = st_on(&s) && st_opt(&s, "Splash");
	kdt_rec_free(&s);
	return on;
}

/* The phosphor state file says the mode is on. */
static int phosphor_on(void)
{
	char *p = kdt_cfg_home("kdos/phosphor");
	char *v = kdt_kcfg_get(p, "State", "On");
	int on = kdt_kcfg_bool(v, 0);

	free(v);
	free(p);
	return on;
}

static void winter_url(char *out, size_t n, const char *accent)
{
	snprintf(out, n, "file://" WINTER_DIR "%s/", accent);
}

/* A value the accent switch treats as KDOS's own: a KDOS-<Title> package,
 * with or without file://, or nothing set. */
static int kdos_owned(const char *v)
{
	static const char dir[] = "/usr/share/wallpapers/KDOS-";

	if (!v || !*v)
		return 1;
	if (!strncmp(v, "file://", 7))
		v += 7;
	return !strncmp(v, dir, sizeof(dir) - 1);
}

static int winter_owned(const char *v)
{
	if (!v)
		return 0;
	if (!strncmp(v, "file://", 7))
		v += 7;
	return !strncmp(v, WINTER_DIR, sizeof(WINTER_DIR) - 1);
}

/* ── the machine's half ───────────────────────────────────────────────── */

static void splash(const char *motion)
{
	KbArgv a = { 0 };

	kb_argv_add(&a, "kdos-power");
	kb_argv_add(&a, "splash");
	kb_argv_add(&a, motion);
	kb_argv_end(&a);
	if (kb_run(&a) != 0)
		printf("boot splash and login screen unchanged (kdos-powerd "
		       "did not answer)\n");
}

/* ── the desktops ─────────────────────────────────────────────────────── */

/* The script's reply, `<id>=<Image>` a line, into [Desktops]. */
static void record_desktops(KdtRec *s, const char *reply)
{
	char *copy = kb_strdup(reply ? reply : ""), *save = NULL;

	for (char *l = strtok_r(copy, "\n", &save); l;
	     l = strtok_r(NULL, "\n", &save)) {
		char *eq = strchr(l, '=');

		if (!eq || eq == l)
			continue;
		*eq = '\0';
		if (strspn(l, "0123456789") != strlen(l))
			continue;
		kdt_rec_set(s, "Desktops", l, eq + 1);
	}
	free(copy);
}

static char *shell_eval(KdtBus *b, const char *js, char *err, size_t errn)
{
	err[0] = '\0';
	return kdt_bus_call_s(b, SHELL, "/PlasmaShell", "org.kde.PlasmaShell",
			      "evaluateScript", err, errn, "s", js);
}

/* `rec` is the recorded desktops as a JavaScript object, id to Image. */
static void js_record(KbBuf *js, KdtRec *s)
{
	int first = 1;

	kb_buf_str(js, "const rec = {");
	for (int i = 0; i < s->n; i++) {
		if (strcmp(s->r[i].sec, "Desktops"))
			continue;
		kb_buf_printf(js, "%s", first ? "" : ", ");
		kb_json_str(js, s->r[i].key);
		kb_buf_str(js, ": ");
		kb_json_str(js, s->r[i].val);
		first = 0;
	}
	kb_buf_str(js, "}; ");
}

/* Each desktop on a KDOS picture takes the winter one, or Snowfall over it;
 * the reply names each desktop moved and the Image it had. */
static int desktops_on(KdtBus *b, KdtRec *s, const char *accent, int snow)
{
	KbBuf js = { 0 };
	char url[192], err[256];
	char *out;

	winter_url(url, sizeof(url), accent);
	kb_buf_str(&js, "const season = 'on'; const img = ");
	kb_json_str(&js, url);
	kb_buf_printf(&js, "; const snow = %s; const out = []; "
		"for (const d of desktops()) { "
		"if (d.wallpaperPlugin !== 'org.kde.image') continue; "
		"d.currentConfigGroup = ['Wallpaper', 'org.kde.image', 'General']; "
		"const cur = d.readConfig('Image', ''); "
		"if (cur !== '' && !cur.startsWith('file:///usr/share/wallpapers/KDOS-') && "
		"!cur.startsWith('/usr/share/wallpapers/KDOS-')) continue; "
		"out.push(d.id + '=' + cur); "
		"if (snow) { d.wallpaperPlugin = '" SNOWFALL "'; "
		"d.currentConfigGroup = ['Wallpaper', '" SNOWFALL "', 'General']; } "
		"d.writeConfig('Image', img); } "
		"print(out.join('\\n'));", snow ? "true" : "false");
	out = shell_eval(b, js.p, err, sizeof(err));
	kb_buf_free(&js);
	if (!out)
		return -1;
	record_desktops(s, out);
	free(out);
	return 0;
}

/* Each recorded desktop still on a winter picture, or on Snowfall, gets its
 * plugin and its Image back; a KDOS-* one as the accent in force. */
static int desktops_off(KdtBus *b, KdtRec *s, const char *accent)
{
	const KcolScheme *sc = kcol_find(accent);
	KbBuf js = { 0 };
	char kd[192], err[256];
	char *out;

	snprintf(kd, sizeof(kd), "file:///usr/share/wallpapers/%s/",
		 (sc ? sc : kcol_default())->theme_name);
	kb_buf_str(&js, "const season = 'off'; ");
	js_record(&js, s);
	kb_buf_str(&js, "const kdos = ");
	kb_json_str(&js, kd);
	kb_buf_str(&js, "; for (const d of desktops()) { "
		"const id = String(d.id); if (!(id in rec)) continue; "
		"let prev = rec[id]; "
		"if (prev.indexOf('/usr/share/wallpapers/KDOS-') >= 0) prev = kdos; "
		"const plug = d.wallpaperPlugin; "
		"d.currentConfigGroup = ['Wallpaper', 'org.kde.image', 'General']; "
		"const cur = d.readConfig('Image', ''); "
		"if (plug === 'org.kde.image' && cur.indexOf('" WINTER_DIR "') < 0) continue; "
		"if (plug !== 'org.kde.image' && plug !== '" SNOWFALL "') continue; "
		"if (plug === '" SNOWFALL "') { d.wallpaperPlugin = 'org.kde.image'; "
		"d.currentConfigGroup = ['Wallpaper', 'org.kde.image', 'General']; } "
		"d.writeConfig('Image', prev); }");
	out = shell_eval(b, js.p, err, sizeof(err));
	kb_buf_free(&js);
	if (!out)
		return -1;
	free(out);
	return 0;
}

/*
 * `kdos theme` while the look is on: the recorded desktops still on a winter
 * picture, or on Snowfall over one, move to the new accent's, and so does
 * the lock screen when it shows one. A picture the person chose since is
 * left. Returns 0 when the look is off.
 */
int kdt_season_follow(KdtBus *b, const KcolScheme *sc)
{
	KdtRec s = { 0 };
	KbBuf js = { 0 };
	char url[192], err[256];
	char *out, *lock;
	int rc = 0;

	st_load(&s);
	if (!st_on(&s)) {
		kdt_rec_free(&s);
		return 0;
	}
	winter_url(url, sizeof(url), sc->name);
	lock = kdt_kcfg_cascade(LOCK_FILE, LOCK_GROUP, "Image");
	if (winter_owned(lock) && strcmp(lock, url) &&
	    kdt_kcfg_set(LOCK_FILE, LOCK_GROUP, "Image", url, 1) != 0)
		rc = -1;
	free(lock);
	if (b) {
		kb_buf_str(&js, "const season = 'follow'; ");
		js_record(&js, &s);
		kb_buf_str(&js, "const img = ");
		kb_json_str(&js, url);
		kb_buf_str(&js, "; for (const d of desktops()) { "
			"if (!(String(d.id) in rec)) continue; "
			"const plug = d.wallpaperPlugin; "
			"if (plug !== 'org.kde.image' && plug !== '" SNOWFALL "') continue; "
			"d.currentConfigGroup = ['Wallpaper', plug, 'General']; "
			"const cur = d.readConfig('Image', ''); "
			"if (cur.indexOf('" WINTER_DIR "') >= 0 || "
			"(plug === '" SNOWFALL "' && cur === '')) "
			"d.writeConfig('Image', img); }");
		out = shell_eval(b, js.p, err, sizeof(err));
		kb_buf_free(&js);
		if (!out)
			rc = -1;
		free(out);
	}
	kdt_rec_set(&s, "State", "Accent", sc->name);
	if (kdt_rec_save(&s) != 0)
		rc = -1;
	kdt_rec_free(&s);
	return rc;
}

/* ── the verbs ────────────────────────────────────────────────────────── */

static int usage(void)
{
	fprintf(stderr, "usage: kdos season on [--snow] [--splash]\n"
			"       kdos season off\n"
			"       kdos season status [--json]\n");
	return 2;
}

static KdtBus *session(void)
{
	KdtBus *b = kdt_bus_open(0);

	if (!b || kdt_bus_has_owner(b, SHELL) != 1) {
		kdt_bus_close(b);
		fprintf(stderr, "%s\n", REFUSE_SESSION);
		return NULL;
	}
	return b;
}

/*
 * FALLING SNOW NEEDS GPU RENDERING. On a software renderer Snowfall's
 * particles are a full repaint of the desktop per frame, drawn by the
 * processor in both plasmashell and KWin, for as long as the desktop shows:
 * several cores, against next to none for the still winter picture. KWin's
 * answer for kdos_crt is the test, Phosphor mode's: its supported() is false
 * on llvmpipe. 1 when KWin says the session renders on a GPU, 0 when it says
 * it does not or cannot be asked, -1 when no KWin owns its name.
 */
static int snow_supported(KdtBus *b)
{
	if (!b || kdt_bus_has_owner(b, KWIN) != 1)
		return -1;
	return kdt_bus_call_b(b, KWIN, "/Effects", "org.kde.kwin.Effects",
			      "isEffectSupported", NULL, 0, "s",
			      "kdos_crt") == 1;
}

static int cmd_off(int argc, char **argv);

static int cmd_on(int argc, char **argv)
{
	int snow = 0, spl = 0, rc = 0;
	KdtRec s = { 0 };
	KdtBus *b;
	char accent[32], url[192];
	char *cur;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--snow"))
			snow = 1;
		else if (!strcmp(argv[i], "--splash"))
			spl = 1;
		else
			return usage();
	}
	/* Refused before anything is written or taken off; with no KWin at
	 * all, session() below gives the session's refusal. */
	if (snow) {
		KdtBus *g = kdt_bus_open(0);
		int sup = snow_supported(g);

		kdt_bus_close(g);
		if (sup == 0) {
			fprintf(stderr, "%s\n", REFUSE_SNOW);
			return 3;
		}
	}
	st_load(&s);
	if (st_on(&s)) {
		int same = st_opt(&s, "Snow") == snow &&
			   st_opt(&s, "Splash") == spl;

		kdt_rec_free(&s);
		if (same) {
			printf("the holiday look is already on\n");
			return 0;
		}
		/* Other options: the look comes off and goes on again, so
		 * what is recorded is still what the person had. */
		if ((rc = cmd_off(0, NULL)) != 0)
			return rc;
		st_load(&s);
	}
	if (!(b = session())) {
		kdt_rec_free(&s);
		return 2;
	}
	kb_strlcpy(accent, kdt_current_accent(), sizeof(accent));
	winter_url(url, sizeof(url), accent);

	/* Everything this run may change, recorded before any of it is. */
	kdt_rec_set(&s, "Settings", "Snow", snow ? "true" : "false");
	kdt_rec_set(&s, "Settings", "Splash", spl ? "true" : "false");
	kdt_rec_set(&s, "State", "On", "true");
	kdt_rec_set(&s, "State", "Accent", accent);
	kdt_rec_set(&s, "State", "From", accent);
	kdt_rec_del(&s, "Desktops", NULL);
	kdt_rec_save_key(&s, "kdeglobals", SOUNDS_GROUP, "Theme");
	kdt_rec_save_key(&s, LOCK_FILE, LOCK_GROUP, "Image");
	if (kdt_rec_save(&s) != 0) {
		fprintf(stderr, "kdos season: cannot write the state file: "
				"%s\n", strerror(errno));
		kdt_rec_free(&s);
		kdt_bus_close(b);
		return 1;
	}

	cur = kdt_kcfg_cascade("kdeglobals", SOUNDS_GROUP, "Theme");
	if ((!cur || !*cur || !strcmp(cur, "kdos")) &&
	    kdt_kcfg_set("kdeglobals", SOUNDS_GROUP, "Theme", "kdos-winter",
			 1) != 0)
		rc = 1;
	free(cur);

	cur = kdt_kcfg_cascade(LOCK_FILE, LOCK_GROUP, "Image");
	if (kdos_owned(cur) &&
	    kdt_kcfg_set(LOCK_FILE, LOCK_GROUP, "Image", url, 1) != 0)
		rc = 1;
	free(cur);

	if (desktops_on(b, &s, accent, snow) != 0) {
		fprintf(stderr, "kdos season: plasmashell did not move the "
				"wallpaper\n");
		rc = 1;
	}
	if (kdt_rec_save(&s) != 0)
		rc = 1;

	if (spl && !phosphor_on())
		splash("snow");

	kdt_rec_free(&s);
	kdt_bus_close(b);
	if (rc) {
		fprintf(stderr, "kdos season: not every setting could be "
				"written; `kdos season off` puts back what "
				"was\n");
		return 1;
	}
	printf("the holiday look is on\n");
	return 0;
}

static int cmd_off(int argc, char **argv)
{
	KdtRec s = { 0 };
	KdtBus *b;
	int rc = 0, spl;
	char was[32] = "";
	const char *accent = kdt_current_accent();

	(void)argv;
	if (argc)
		return usage();
	st_load(&s);
	if (!st_on(&s)) {
		printf("the holiday look is already off\n");
		kdt_rec_free(&s);
		return 0;
	}
	spl = st_opt(&s, "Splash");
	if (kdt_rec_get(&s, "State", "From"))
		kb_strlcpy(was, kdt_rec_get(&s, "State", "From"),
			   sizeof(was));

	/* A key the person changed again while the look was on is theirs:
	 * only a value still holding what `on` wrote is put back. */
	{
		char *snd = kdt_kcfg_cascade("kdeglobals", SOUNDS_GROUP, "Theme");
		char *lock = kdt_kcfg_cascade(LOCK_FILE, LOCK_GROUP, "Image");

		if (snd && strcmp(snd, "kdos-winter"))
			kdt_rec_forget(&s, "kdeglobals/" SOUNDS_GROUP "/");
		if (!winter_owned(lock))
			kdt_rec_forget(&s, LOCK_FILE "/");
		free(snd);
		free(lock);
	}
	if (kdt_rec_restore(&s, "", 1) != 0)
		rc = 1;

	/* A lock screen put back on a KDOS picture shows the accent in
	 * force, which is not the one `on` found (From) when it moved
	 * since; Accent is the winter pictures', which follows it. */
	if (strcmp(was, accent)) {
		const KcolScheme *sc = kcol_find(accent);
		char *cur = kdt_kcfg_cascade(LOCK_FILE, LOCK_GROUP, "Image");

		if (sc && cur && *cur && kdos_owned(cur)) {
			char want[192];

			snprintf(want, sizeof(want),
				 "file:///usr/share/wallpapers/%s/",
				 sc->theme_name);
			if (strcmp(cur, want) &&
			    kdt_kcfg_set(LOCK_FILE, LOCK_GROUP, "Image", want,
					 1) != 0)
				rc = 1;
		}
		free(cur);
	}

	b = kdt_bus_open(0);
	if (b && kdt_bus_has_owner(b, SHELL) == 1) {
		if (desktops_off(b, &s, accent) != 0) {
			fprintf(stderr, "kdos season: plasmashell did not put "
					"the wallpaper back\n");
			rc = 1;
		}
	} else {
		printf("the desktops keep the winter wallpaper until "
		       "`kdos season off` runs in a Plasma session\n");
		kdt_bus_close(b);
		b = NULL;
		/* The record stays, so a later off in a session finds it. */
		kdt_rec_set(&s, "State", "On", "true");
		kdt_rec_save(&s);
		kdt_rec_free(&s);
		return 1;
	}
	kdt_bus_close(b);

	if (spl)
		splash(phosphor_on() ? "phosphor" : "modern");

	kdt_rec_del(&s, "State", NULL);
	kdt_rec_del(&s, "Desktops", NULL);
	kdt_rec_del(&s, "Saved", NULL);
	kdt_rec_del(&s, "Unset", NULL);
	if (kdt_rec_save(&s) != 0)
		rc = 1;
	kdt_rec_free(&s);
	if (rc) {
		fprintf(stderr, "kdos season: kwriteconfig6 could not put "
				"every setting back\n");
		return 1;
	}
	printf("the holiday look is off\n");
	return 0;
}

static int cmd_status(int argc, char **argv)
{
	int json = 0, on, snow, spl, n = 0;
	KdtRec s = { 0 };
	const char *accent;

	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "--json"))
			json = 1;
		else
			return usage();
	}
	st_load(&s);
	on = st_on(&s);
	snow = st_opt(&s, "Snow");
	spl = st_opt(&s, "Splash");
	accent = kdt_rec_get(&s, "State", "Accent");
	for (int i = 0; i < s.n; i++)
		n += !strcmp(s.r[i].sec, "Desktops");
	if (json) {
		KbBuf o = { 0 };
		KdtBus *g = kdt_bus_open(0);
		int sup = snow_supported(g);

		kdt_bus_close(g);
		kb_buf_printf(&o, "{\"on\": %s, \"snow\": %s, \"splash\": %s, "
				  "\"desktops\": %d, \"accent\": ",
			      on ? "true" : "false", snow ? "true" : "false",
			      spl ? "true" : "false", on ? n : 0);
		if (on && accent)
			kb_json_str(&o, accent);
		else
			kb_buf_str(&o, "null");
		kb_buf_printf(&o, ", \"snow_supported\": %s}\n",
			      sup < 0 ? "null" : sup ? "true" : "false");
		fwrite(o.p, 1, o.n, stdout);
		kb_buf_free(&o);
	} else {
		printf("holiday look: %s\n", on ? "on" : "off");
		if (on) {
			printf("snowfall: %s\n", snow ? "on" : "off");
			printf("boot splash and login screen: %s\n",
			       spl ? "on" : "off");
			printf("desktops moved: %d\n", n);
		}
	}
	kdt_rec_free(&s);
	return 0;
}

int kdt_season_main(int argc, char **argv)
{
	const char *verb = argc > 0 ? argv[0] : "status";

	if (!strcmp(verb, "on"))
		return cmd_on(argc - 1, argv + 1);
	if (!strcmp(verb, "off"))
		return cmd_off(argc - 1, argv + 1);
	if (!strcmp(verb, "status"))
		return cmd_status(argc > 0 ? argc - 1 : 0, argv + 1);
	if (!strcmp(verb, "-h") || !strcmp(verb, "--help")) {
		usage();
		return 0;
	}
	return usage();
}
