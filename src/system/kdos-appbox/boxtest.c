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
 * kdos-appbox boxes --selftest — the box policy's pure parts, asserted.
 *
 * Everything here decides what a box can reach without starting one: the
 * names, the launcher ids KWin is handed, the bus proxy's policy, the three
 * confinement states and the window rules written into a file that is also
 * KWin's and the user's. No podman, no compositor and no bus: the selftest
 * runs it on a bare host, and testing/selftest.sh drives the launch path
 * itself over a fake engine.
 */

#include "kdos-appbox.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static int has_word(char out[][192], int n, const char *w)
{
	for (int i = 0; i < n; i++)
		if (!strcmp(out[i], w))
			return 1;
	return 0;
}

static int has_prefix(char out[][192], int n, const char *w)
{
	for (int i = 0; i < n; i++)
		if (!strncmp(out[i], w, strlen(w)))
			return 1;
	return 0;
}

static void names(void)
{
	cat_chk(box_name_ok("app.gimp"), "app.gimp is a box name");
	cat_chk(box_name_ok("a-b_c.9"), "letters, digits, dot, dash, underscore");
	cat_chk(!box_name_ok("-x"), "a leading dash is an option, not a name");
	cat_chk(!box_name_ok(".x"), "a leading dot is not a name");
	cat_chk(!box_name_ok("_x"), "a leading underscore is not a container name");
	cat_chk(box_name_ok("9x"), "a leading digit is a name");
	cat_chk(!box_name_ok("a/b"), "a slash is never in a name");
	cat_chk(!box_name_ok(""), "an empty name is no name");
	cat_chk(!box_name_ok("a b"), "a space is never in a name");
	{
		char longname[80];

		memset(longname, 'a', 64);
		longname[64] = '\0';
		cat_chk(!box_name_ok(longname), "64 bytes is past the limit");
	}
}

static void launcher_ids(void)
{
	char id[192];

	launcher_id("app.maxima", "wxmaxima", 0, id, sizeof(id));
	cat_chk(!strcmp(id, "app.maxima"), "a box with one launcher is its own id");
	launcher_id("app.maxima", "wxmaxima", 1, id, sizeof(id));
	cat_chk(!strcmp(id, "app.maxima.wxmaxima"),
		"a box with several gives each <box>.<stem>");
	launcher_id("app.lo", "libreoffice.calc", 1, id, sizeof(id));
	cat_chk(!strcmp(id, "app.lo.libreoffice_calc"),
		"a stem carries no dot, so the box is the id less one component");
	launcher_id("app.x", "-y", 1, id, sizeof(id));
	cat_chk(!strcmp(id, "app.x._y"), "a stem never starts with a dash");
	launcher_id("app.x", "", 1, id, sizeof(id));
	cat_chk(!strcmp(id, "app.x"), "no stem is the box");
}

static void grants(void)
{
	Profile p;

	profile_defaults(&p, "app.t");
	cat_chk(!profile_granted(&p, "window-list"), "a default box is granted nothing");
	profile_set(&p, "grant = layer-shell window-list,secrets\tdpms");
	cat_chk(profile_granted(&p, "layer-shell"), "space-separated grants");
	cat_chk(profile_granted(&p, "window-list"), "and comma-separated");
	cat_chk(profile_granted(&p, "dpms"), "and tab-separated");
	cat_chk(!profile_granted(&p, "window"), "a grant is matched whole");
	cat_chk(!strcmp(p.x11, "yes"), "x11 is yes by default");
	cat_chk(profile_x11(&p) == 1, "a default box is handed the display");
	profile_set(&p, "x11 = false");
	cat_chk(!strcmp(p.x11, "no"), "x11 = false reads as no");
	cat_chk(profile_x11(&p) == 0, "x11 = no hands over no display");
	cat_chk(profile_set(&p, "x11 = maybe") == -2,
		"x11 = maybe is refused");
	cat_chk(!strcmp(p.x11, "no"), "and leaves x11 as it was");
}

/* A value its key does not take is refused (-2), recorded, and changes
 * nothing; it is never read as the key's default. */
static void values(void)
{
	Profile p;

	profile_defaults(&p, "v");
	cat_chk(profile_set(&p, "network=none") == 0 && p.netnone && p.netns,
		"network=none is set");
	cat_chk(profile_set(&p, "network=maybe") == -2,
		"network=maybe is refused");
	cat_chk(p.netnone && p.netns, "and the network stays none");
	cat_chk(p.nbad == 1 && !strcmp(p.badvalue[0], "network=maybe"),
		"and is recorded as key=value");
	cat_chk(profile_set(&p, "network=no") == -2 && p.netnone,
		"network=no is refused: host or none is a guess");
	cat_chk(profile_set(&p, "network=") == -2, "an empty network is refused");
	cat_chk(profile_set(&p, "network=yes") == 0 && p.netns && !p.netnone,
		"network=yes is private");
	cat_chk(profile_set(&p, "network=shared") == 0 && !p.netns,
		"network=shared is host");
	cat_chk(profile_set(&p, "persistence=forever") == -2 &&
		p.persist == PERSIST_PERSISTENT, "persistence=forever is refused");
	cat_chk(profile_set(&p, "persistence=frozen") == 0 &&
		p.persist == PERSIST_FROZEN, "persistence=frozen is set");
	cat_chk(profile_set(&p, "pids=abc") == -2 && p.pids == 0,
		"pids=abc is refused");
	cat_chk(profile_set(&p, "pids=-1") == -2, "a negative pids is refused");
	cat_chk(profile_set(&p, "pids=512") == 0 && p.pids == 512,
		"pids=512 is set");
	cat_chk(profile_set(&p, "memory=4G") == 0 && !strcmp(p.memory, "4G"),
		"memory=4G is set");
	cat_chk(profile_set(&p, "memory=1.5gb") == 0 && profile_set(&p, "memory=512m") == 0 &&
		profile_set(&p, "memory=6m") == 0 && profile_set(&p, "memory=8388608") == 0,
		"a fractional size, a lowercase unit, the 6 MiB floor and plain bytes are set");
	cat_chk(profile_set(&p, "memory=Unlimited") == 0 && !p.memory[0],
		"memory=Unlimited is stored empty");
	cat_chk(profile_set(&p, "memory=bogus") == -2 && profile_set(&p, "memory=-1") == -2 &&
		profile_set(&p, "memory=4x") == -2 && profile_set(&p, "memory=0") == -2 &&
		profile_set(&p, "memory=2048") == -2 && profile_set(&p, "memory=1.5b") == -2 &&
		profile_set(&p, "memory=5m") == -2 &&
		!p.memory[0], "a size podman cannot read is refused");
	cat_chk(profile_set(&p, "cpus=1.5") == 0 && !strcmp(p.cpus, "1.5"), "cpus=1.5 is set");
	cat_chk(profile_set(&p, "cpus=ALL") == 0 && !p.cpus[0], "cpus=ALL is stored empty");
	cat_chk(profile_set(&p, "cpus=two") == -2 && profile_set(&p, "cpus=0") == -2,
		"a core count that is no number above zero is refused");
	cat_chk(profile_set(&p, "autostop=30m") == 0 && p.autostop_s == 1800,
		"autostop=30m is set");
	cat_chk(profile_set(&p, "autostop=0s") == 0 && p.autostop_s == 0,
		"autostop=0s, as the profile writes it, is set");
	cat_chk(profile_set(&p, "autostop=soon") == -2 &&
		profile_set(&p, "autostop=30x") == -2, "a bad autostop is refused");
	cat_chk(profile_set(&p, "ipc=sometimes") == -2 && !p.ipc,
		"ipc=sometimes is refused");
	cat_chk(profile_set(&p, "ipc=shared") == 0 && profile_set(&p, "home=private") == 0
		&& p.privhome, "the sharing words are set");
	cat_chk(profile_set(&p, "gpu=shared") == 0 && p.gpu, "gpu=shared is yes");
	cat_chk(profile_set(&p, "export=always") == -2 && !p.autoexport,
		"export=always is refused");
	cat_chk(profile_set(&p, "accent=anything") == 0,
		"a free-text key takes any value");
	cat_chk(profile_set(&p, "accent=none") == 0 &&
		!strcmp(p.accent, "session"),
		"accent=none, the word printed, is stored as session");
	cat_chk(!strcmp(accent_shown(p.accent), "none"),
		"accent=none prints back as none");
	cat_chk(accent_known("none"), "accent none is a known accent");
	cat_chk(profile_set(&p, "colour=red") == -1, "an unknown key is -1");
	cat_chk(!strcmp(profile_value_rule("network"), "host, private or none"),
		"network's rule names its three values");
}

static void lanes(void)
{
	Profile p;

	profile_defaults(&p, "b");
	cat_chk(box_lane(&p) == BOX_LANE_PACK, "a box with no base is a pack box");
	profile_set(&p, "base=pack:app.x");
	cat_chk(box_lane(&p) == BOX_LANE_PACK, "base=pack: is the pack lane");
	profile_set(&p, "base=image:kdos/app.x");
	cat_chk(box_lane(&p) == BOX_LANE_STORE, "base=image:kdos/ is the store lane");
	profile_set(&p, "base=image:docker.io/library/debian:trixie");
	cat_chk(box_lane(&p) == BOX_LANE_DISTROBOX,
		"anybody else's image is distrobox's");
	cat_chk(profile_x11(&p) == 1, "and is handed the display");
}

static void policy(void)
{
	char out[PROXY_POLICY_MAX][192], name[96];
	const char *many[16];
	long last;
	int spaced;
	Profile p;
	const char *owns[3] = { "org.gimp.GIMP", "gimp", "9bad.id" };
	int n;

	profile_defaults(&p, "app.gimp");
	n = proxy_policy(&p, owns, 3, 0, out, PROXY_POLICY_MAX);
	cat_chk(n > 0 && !strcmp(out[0], "--filter"), "the proxy filters");
	cat_chk(has_word(out, n, "--talk=org.freedesktop.portal.*"),
		"the portals are reachable");
	cat_chk(has_prefix(out, n, "--call=org.freedesktop.Notifications="),
		"notifications are a scoped call, not talk");
	cat_chk(has_prefix(out, n, "--call=org.kde.StatusNotifierWatcher="),
		"the tray watcher is a scoped call");
	cat_chk(has_word(out, n, "--own=org.mpris.MediaPlayer2.*"),
		"a player may own its MPRIS name");
	cat_chk(has_word(out, n, "--own=org.gimp.GIMP"),
		"the application owns its own reverse-DNS id");
	cat_chk(!has_prefix(out, n, "--own=gimp"),
		"a bare name is no bus name and is not owned");
	cat_chk(!has_prefix(out, n, "--own=9bad"),
		"a component starting with a digit is not owned");
	cat_chk(!has_prefix(out, n, "--talk=org.kde.KWin") &&
		!has_prefix(out, n, "--call=org.kde.KWin") &&
		!has_prefix(out, n, "--see=org.kde.KWin"),
		"KWin (ScreenShot2, Scripting) is hidden");
	cat_chk(!has_prefix(out, n, "--talk=org.kde.plasmashell") &&
		!has_prefix(out, n, "--talk=org.kde.kglobalaccel") &&
		!has_prefix(out, n, "--talk=org.kde.klipper") &&
		!has_prefix(out, n, "--talk=org.kde.krunner") &&
		!has_prefix(out, n, "--talk=org.kde.ksmserver") &&
		!has_prefix(out, n, "--talk=org.freedesktop.systemd1"),
		"the shell, the shortcuts, the clipboard and the session are hidden");
	cat_chk(!has_word(out, n, "--talk=org.a11y.Bus"),
		"no accessibility bus without assistive technology");
	cat_chk(!has_word(out, n, "--talk=org.freedesktop.secrets"),
		"no password store without the grant");
	n = proxy_policy(&p, owns, 0, 1, out, PROXY_POLICY_MAX);
	cat_chk(has_word(out, n, "--talk=org.a11y.Bus"),
		"the accessibility bus when assistive technology is in use");
	profile_set(&p, "grant=secrets");
	n = proxy_policy(&p, owns, 0, 0, out, PROXY_POLICY_MAX);
	cat_chk(has_word(out, n, "--talk=org.freedesktop.secrets"),
		"the secrets grant opens the password store");
	profile_set(&p, "grant=session-bus window-list fake-input");
	n = proxy_policy(&p, owns, 0, 0, out, PROXY_POLICY_MAX);
	cat_chk(n > 0 && !strcmp(out[0], "--filter") &&
		!has_prefix(out, n, "--talk=org.kde.KWin"),
		"no grant takes the filter off the bus");

	/* The tray names: every tray pid of the box and every icon of each,
	 * in Chromium's spelling and KDE's, and only for a box whose
	 * applications start at those pids. */
	profile_defaults(&p, "app.gimp");
	last = box_tray_pid("app.gimp", BOX_TRAY_PIDS - 1);
	spaced = 1;
	for (int i = 1; i < BOX_TRAY_PIDS; i++)
		spaced &= box_tray_pid("app.gimp", i) -
			  box_tray_pid("app.gimp", i - 1) == BOX_TRAY_STRIDE;
	cat_chk(box_tray_pid("app.gimp", 0) >= 1024 && last < 32768 &&
		box_tray_pid("app.gimp", 0) == box_tray_pid("app.gimp", 0) &&
		box_tray_pid("app.inkscape", 0) != box_tray_pid("app.gimp", 0),
		"a box's tray pids are its name's, under 32768, and another box's differ");
	cat_chk(spaced, "a box's tray pids are a stride apart, not neighbours an application's threads would fill");
	cat_chk(profile_private_pids(&p),
		"a pack box has a PID namespace of its own by default");
	n = proxy_policy(&p, owns, 3, 0, out, PROXY_POLICY_MAX);
	snprintf(name, sizeof(name),
		 "--own=org.freedesktop.StatusNotifierItem-%ld-1",
		 box_tray_pid("app.gimp", 0));
	cat_chk(has_word(out, n, name),
		"the first tray pid's first icon may be owned, in the spelling Chromium registers");
	snprintf(name, sizeof(name), "--own=org.kde.StatusNotifierItem-%ld-%d",
		 last, BOX_TRAY_ITEMS);
	cat_chk(has_word(out, n, name), "so may the last pid's last icon, in KDE's spelling");
	snprintf(name, sizeof(name), "--own=org.kde.StatusNotifierItem-%ld-1",
		 box_tray_pid("app.gimp", 0) + 1);
	cat_chk(!has_word(out, n, name) &&
		!has_prefix(out, n, "--own=org.kde.StatusNotifierItem-*"),
		"no pid but the tray pids, and no pattern the proxy would refuse");
	for (int i = 0; i < 16; i++)
		many[i] = "org.example.Application";
	profile_set(&p, "grant=secrets");
	n = proxy_policy(&p, many, 16, 1, out, PROXY_POLICY_MAX);
	snprintf(name, sizeof(name),
		 "--own=org.freedesktop.StatusNotifierItem-%ld-%d",
		 last, BOX_TRAY_ITEMS);
	cat_chk(n < PROXY_POLICY_MAX && has_word(out, n, name),
		"sixteen launchers, the accessibility bus and the secrets grant leave room for every tray name");
	profile_set(&p, "processes=shared");
	n = proxy_policy(&p, owns, 3, 0, out, PROXY_POLICY_MAX);
	cat_chk(!profile_private_pids(&p) &&
		!has_prefix(out, n, "--own=org.kde.StatusNotifierItem-"),
		"a box sharing the host's PID namespace owns no tray name");
	profile_defaults(&p, "dev");
	profile_set(&p, "base=image:docker.io/library/debian:trixie");
	cat_chk(!profile_private_pids(&p),
		"a development box shares the host's PID namespace by default");
	profile_defaults(&p, "app.gimp");
	profile_set(&p, "base=image:kdos/app.gimp");
	cat_chk(profile_private_pids(&p),
		"a store box has a PID namespace of its own by default");
}

static void states(void)
{
	BoxBoundary b;

	memset(&b, 0, sizeof(b));
	cat_chk(boundary_state(&b) == CONF_UNCONFINED, "no tag is unconfined");
	b.tagged = 1;
	cat_chk(boundary_state(&b) == CONF_TAGGED,
		"a tag over the session's runtime directory is tagged");
	b.private_rundir = 1;
	b.bus = 1;
	cat_chk(boundary_state(&b) == CONF_CONFINED,
		"tag, private directory and filtered bus is confined");
	b.x11 = 1;
	cat_chk(boundary_state(&b) == CONF_TAGGED,
		"a reachable X11 display makes it tagged");
	b.x11 = 0;
	b.bus = 0;
	cat_chk(boundary_state(&b) == CONF_TAGGED, "no filtered bus makes it tagged");
	cat_chk(!strcmp(confinement_name(CONF_CONFINED), "confined") &&
		!strcmp(confinement_name(CONF_TAGGED), "tagged") &&
		!strcmp(confinement_name(CONF_UNCONFINED), "unconfined"),
		"the three words the Boxes page reads");
}

static void rules(void)
{
	const char *tmp = getenv("TMPDIR");
	char dir[512], path[600];
	const char *boxes[2] = { "app.x", "app.y" };
	const char *accents[2] = { "amber", "" };
	size_t len = 0;
	char *text;
	char scheme[64];

	rules_scheme("amber", scheme, sizeof(scheme));
	cat_chk(!strcmp(scheme, "KDOSAmber"), "amber's title bar is KDOSAmber");
	rules_scheme("session", scheme, sizeof(scheme));
	cat_chk(!strcmp(scheme, "KDOSBox"), "no accent is the neutral KDOSBox");

	snprintf(dir, sizeof(dir), "%s/kdos-boxtest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch directory for the rules file");
		return;
	}
	snprintf(path, sizeof(path), "%s/kwinrulesrc", dir);
	kb_write_file(path,
		      "[$Version]\nupdate_info=kwinrules.upd:replace-placement-string-to-enum\n\n"
		      "[General]\nOrder=mine,kdos-box-gone\n\n"
		      "[mine]\nDescription=Konsole on the left\nwmclass=org.kde.konsole\n"
		      "wmclassmatch=1\n\n"
		      "[kdos-box-gone]\nDescription=KDOS box gone\ndecocolor=KDOSIce\n");
	cat_chk(rules_write(path, boxes, accents, 2) == 2, "two rules written");
	text = kb_read_all(path, &len);
	cat_chk(text && strstr(text, "[mine]\nDescription=Konsole on the left"),
		"the user's own rule is kept as it was");
	cat_chk(text && strstr(text, "[$Version]\nupdate_info="),
		"KWin's own metadata group is kept");
	cat_chk(text && !strstr(text, "kdos-box-gone"),
		"a rule for a box that is gone is dropped, from the order too");
	cat_chk(text && strstr(text, "Order=mine,kdos-box-app.x,kdos-box-app.y\n"),
		"the user's rules first, the boxes' after them");
	cat_chk(text && strstr(text, "[kdos-box-app.x]\nDescription=KDOS box app.x\n"
			       "decocolor=KDOSAmber\ndecocolorrule=2\n"),
		"the accent's scheme, forced");
	cat_chk(text && strstr(text, "wmclass=^app\\\\.x(\\\\.[^.]+)?$\n"
			       "wmclasscomplete=false\nwmclassmatch=3\n"),
		"the class is the box or the box and one launcher stem, dots escaped");
	cat_chk(text && strstr(text, "[kdos-box-app.y]\nDescription=KDOS box app.y\n"
			       "decocolor=KDOSBox\n"),
		"a box with no accent wears the neutral scheme");
	free(text);

	/* Run again: the same file, not a second copy of every rule. */
	cat_chk(rules_write(path, boxes, accents, 2) == 2, "written again");
	text = kb_read_all(path, &len);
	{
		int count = 0;

		for (const char *c = text; c && (c = strstr(c, "[kdos-box-app.x]")); c++)
			count++;
		cat_chk(count == 1, "a rewrite replaces the rule, it does not add one");
	}
	free(text);

	/* The legacy list KWin migrates from deletes every group it does not
	 * name, so it is kept in step where it is still there. */
	kb_write_file(path, "[General]\ncount=1\nrules=mine\n\n[mine]\nDescription=x\n");
	rules_write(path, boxes, accents, 1);
	text = kb_read_all(path, &len);
	cat_chk(text && strstr(text, "rules=mine,kdos-box-app.x\n"),
		"a legacy rules= list names the box's rule too");
	free(text);

	/* No boxes and no file: nothing is written at all. */
	unlink(path);
	cat_chk(rules_write(path, boxes, accents, 0) == 0 && !kb_path_exists(path),
		"no boxes and no file writes no file");
	kb_rmtree(dir);
}

static void digests(void)
{
	Profile a, b;
	char da[PROFILE_DIGEST_MAX], db[PROFILE_DIGEST_MAX], keys[256];
	int n;

	profile_defaults(&a, "d");
	profile_set(&a, "base=image:docker.io/library/alpine:latest");
	b = a;
	profile_set(&b, "x11=no");
	profile_set(&b, "grant=secrets");
	profile_set(&b, "autostop=30m");
	profile_set(&b, "accent=amber");
	profile_set(&b, "wayland=no");
	profile_set(&b, "audio=no");
	profile_set(&b, "render=software");
	profile_set(&b, "image=other");
	profile_create_digest(&a, da, sizeof(da));
	profile_create_digest(&b, db, sizeof(db));
	cat_chk(!strcmp(da, db),
		"keys a launch reads are not in the create-time digest");
	cat_chk(profile_digest_diff(da, db, keys, sizeof(keys)) == 0 && !keys[0],
		"and no key is named as changed");
	cat_chk(strspn(da, "v0123456789abcdef.") == strlen(da) &&
		strlen(da) == 3 + 8 * 13,
		"the digest is one plain word, 8 hex digits a key");
	profile_set(&b, "network=none");
	profile_set(&b, "memory=2G");
	profile_create_digest(&b, db, sizeof(db));
	n = profile_digest_diff(da, db, keys, sizeof(keys));
	cat_chk(n == 2 && !strcmp(keys, "network, memory"),
		"a create-time change names exactly the keys that differ");
	n = profile_digest_diff("v0.x", db, keys, sizeof(keys));
	cat_chk(n == 13, "a digest of another version counts every key");
}

static void foreground(void)
{
	int fd[2];

	cat_chk(pipe(fd) == 0, "a pipe for the foreground check");
	cat_chk(!tty_foreground(fd[0]), "a pipe is no foreground terminal");
	close(fd[0]);
	close(fd[1]);
}

/* A profile remove kept, of a box with no container, gets no window rule;
 * a live profile and an exported launcher's box do. No podman is on the
 * PATH here, so no box has a container. */
static void rules_kept(void)
{
	const char *tmp = getenv("TMPDIR");
	char dir[512], apps[600], pdir[600], f[700];
	char *home = kb_strdup(getenv("HOME") ? getenv("HOME") : "");
	char *path = kb_strdup(getenv("PATH") ? getenv("PATH") : "");
	char (*boxes)[64] = kb_calloc(8, 64);
	char (*accents)[16] = kb_calloc(8, 16);
	int n, live = 0, gone = 0, exp = 0;

	snprintf(dir, sizeof(dir), "%s/kdos-boxtest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch home for the rules");
		return;
	}
	snprintf(apps, sizeof(apps), "%s/.local/share/applications", dir);
	snprintf(pdir, sizeof(pdir), "%s/.config/kdos/boxes", dir);
	kb_mkdir_p(apps);
	kb_mkdir_p(pdir);
	snprintf(f, sizeof(f), "%s/live.conf", pdir);
	kb_write_file(f, "base=image:x\naccent=amber\n");
	snprintf(f, sizeof(f), "%s/gone.conf", pdir);
	kb_write_file(f, BOX_KEPT_MARK "base=image:x\n");
	snprintf(f, sizeof(f), "%s/exp.sh.desktop", apps);
	kb_write_file(f, "[Desktop Entry]\nType=Application\nName=sh\n"
			 "Exec=sh\nX-KDOS-Box=exp\nX-KDOS-Export=true\n");
	setenv("HOME", dir, 1);
	setenv("PATH", dir, 1);
	n = box_rules_collect(apps, pdir, boxes, accents, 8);
	for (int i = 0; i < n; i++) {
		live += !strcmp(boxes[i], "live") && !strcmp(accents[i], "amber");
		gone += !strcmp(boxes[i], "gone");
		exp += !strcmp(boxes[i], "exp");
	}
	setenv("HOME", home, 1);
	setenv("PATH", path, 1);
	cat_chk(live == 1, "a profile's box gets its rule, with its accent");
	cat_chk(exp == 1, "an exported launcher's box gets its rule");
	cat_chk(gone == 0, "a kept profile with no container gets none");
	kb_rmtree(dir);
	free(boxes);
	free(accents);
	free(home);
	free(path);
}

static void put_cmdline(const char *proc, const char *pid, const char *args,
			size_t n)
{
	char p[700];
	FILE *f;

	snprintf(p, sizeof(p), "%s/%s", proc, pid);
	kb_mkdir_p(p);
	snprintf(p, sizeof(p), "%s/%s/cmdline", proc, pid);
	if ((f = fopen(p, "w"))) {
		fwrite(args, 1, n, f);
		fclose(f);
	}
}

static int put_socket(const char *path)
{
	struct sockaddr_un sa = { .sun_family = AF_UNIX };
	int fd = socket(AF_UNIX, SOCK_STREAM, 0), rc;

	if (fd < 0 || strlen(path) >= sizeof(sa.sun_path))
		return -1;
	memcpy(sa.sun_path, path, strlen(path) + 1);
	rc = bind(fd, (struct sockaddr *)&sa, sizeof(sa));
	close(fd);
	return rc;
}

#define CMDLINE(s) s, sizeof(s)

/* The session's display comes from its KWin's command line, never from the
 * first socket in /tmp/.X11-unix: kwin_wayland_wrapper's init display sits
 * there beside the real one, owned by the same user. */
static void x11_display(void)
{
	const char *tmp = getenv("TMPDIR");
	char dir[512], proc[600], none[600], x11[] = "/tmp/kx11-XXXXXX";
	char s[700], disp[64], auth[256];
	uid_t me = getuid();

	/* The sockets go in a short directory under /tmp whatever TMPDIR is:
	 * a deep TMPDIR passes sun_path's 108 bytes and no socket binds. */
	snprintf(dir, sizeof(dir), "%s/kdos-x11test-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir) || !mkdtemp(x11)) {
		cat_chk(0, "a scratch tree for the display");
		return;
	}
	snprintf(proc, sizeof(proc), "%s/proc", dir);
	snprintf(none, sizeof(none), "%s/none", dir);
	kb_mkdir_p(none);
	put_cmdline(proc, "100", CMDLINE("/usr/bin/kwin_wayland_wrapper\0"
					 "--xwayland"));
	put_cmdline(proc, "200", CMDLINE("/usr/bin/kwin_wayland\0--socket\0"
					 "wayland-9\0--xwayland-display=:5\0"
					 "--xwayland-xauthority\0/x/a5"));
	put_cmdline(proc, "300", CMDLINE("/usr/bin/kwin_wayland\0"
					 "--wayland-fd\0" "7\0--socket\0"
					 "wayland-1\0--xwayland-display\0:0\0"
					 "--xwayland-init-display\0:1\0"
					 "--xwayland-xauthority\0/x/a0\0"
					 "--xwayland"));
	put_cmdline(proc, "self", CMDLINE("/usr/bin/kwin_wayland\0"
					  "--xwayland-display\0:8"));
	/* Created X3, X1, X5: the lowest is neither the first nor the last
	 * readdir returns, so taking either end fails the fallback case. */
	snprintf(s, sizeof(s), "%s/X3", x11);
	cat_chk(put_socket(s) == 0, "a second display's socket");
	snprintf(s, sizeof(s), "%s/X1", x11);
	cat_chk(put_socket(s) == 0, "the init display's socket");
	snprintf(s, sizeof(s), "%s/X5", x11);
	cat_chk(put_socket(s) == 0, "a third display's socket");
	snprintf(s, sizeof(s), "%s/X0", x11);
	kb_write_file(s, "");

	cat_chk(x11_session_find(proc, x11, me, "wayland-1", disp, sizeof(disp),
				 auth, sizeof(auth)) == 0 &&
		!strcmp(disp, ":0") && !strcmp(auth, "/x/a0"),
		"the KWin serving this session's socket gives its display "
		"and cookie, not its init display");
	cat_chk(x11_session_find(proc, x11, me, "/run/user/1000/wayland-1",
				 disp, sizeof(disp), auth, sizeof(auth)) == 0 &&
		!strcmp(disp, ":0"),
		"WAYLAND_DISPLAY given as a path names the same KWin");
	cat_chk(x11_session_find(proc, x11, me, NULL, disp, sizeof(disp),
				 auth, sizeof(auth)) == 0 &&
		!strcmp(disp, ":5") && !strcmp(auth, "/x/a5"),
		"with no socket to match, the lowest-pid KWin, its "
		"--opt=value form read");
	cat_chk(x11_session_find(proc, x11, me + 1, "wayland-1", disp,
				 sizeof(disp), auth, sizeof(auth)) != 0,
		"another user's KWin and sockets give no display");
	cat_chk(x11_session_find(none, x11, me, "wayland-1", disp, sizeof(disp),
				 auth, sizeof(auth)) == 0 &&
		!strcmp(disp, ":1") && !auth[0],
		"with no KWin, the lowest-numbered socket of the user's and "
		"no cookie; a file is no socket");
	cat_chk(x11_session_find(none, none, me, NULL, disp, sizeof(disp),
				 auth, sizeof(auth)) != 0 && !disp[0],
		"with neither, no display");
	kb_rmtree(x11);
	kb_rmtree(dir);
}

/*
 * A start may move this login's process into a box's scope only when the user
 * can write the cgroup.procs of their nearest common ancestor. The tree here
 * has the login's /c4 writable and no cgroup.procs at the root, which is what
 * a root-owned one is to the user (and to root, whom a missing file refuses
 * too), so the answer depends on the ancestor alone.
 */
static void cgroup_moves(void)
{
	const char *tmp = getenv("TMPDIR");
	const char *scope = "/c4/delegated/app-kdos-app.x-1.scope";
	char dir[512], path[600];

	snprintf(dir, sizeof(dir), "%s/kdos-cgtest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch cgroup tree");
		return;
	}
	snprintf(path, sizeof(path), "%s/c4/delegated", dir);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s/c4/cgroup.procs", dir);
	kb_write_file(path, "");
	cat_chk(box_cgroup_movable(dir, "/c4/session", scope),
		"the login that made the scope starts the box in it");
	cat_chk(!box_cgroup_movable(dir, "/c3/session", scope),
		"another login shares only the root with the scope");
	cat_chk(!box_cgroup_movable(dir, "/c40/session", scope),
		"a login whose name begins with the scope's is another login");
	cat_chk(box_cgroup_movable(dir, "/c4", scope),
		"the session cgroup itself is the scope's ancestor");
	cat_chk(!box_cgroup_movable(dir, "/", scope),
		"a process at the root moves only by the root's cgroup.procs");
	snprintf(path, sizeof(path), "%s/c4/cgroup.procs", dir);
	unlink(path);
	cat_chk(!box_cgroup_movable(dir, "/c4/session", scope),
		"a login whose cgroup.procs the user cannot write is refused");
	snprintf(path, sizeof(path), "%s/c4/delegated", dir);
	rmdir(path);
	snprintf(path, sizeof(path), "%s/c4", dir);
	rmdir(path);
	rmdir(dir);
}

/*
 * What a stopped pack box's start does with its scope. Another login's scope
 * is given up only where this login can hold one or the box has no limit to
 * keep it from starting, and a box with no scope gets one back the first time
 * a login that can hold one starts it.
 */
static void scope_verdicts(void)
{
	cat_chk(box_scope_verdict(0, 1, 0, 1) == 0,
		"a scope this login can start in is kept");
	cat_chk(box_scope_verdict(1, 1, 0, 1) == 1,
		"a scope whose login ended is made again");
	cat_chk(box_scope_verdict(2, 1, 1, 1) == 2,
		"another login's scope is made again under this login's");
	cat_chk(box_scope_verdict(2, 1, 0, 0) == 2,
		"another login's scope, no limit: made again under podman's");
	cat_chk(box_scope_verdict(2, 1, 0, 1) == -1,
		"another login's scope, limits, no scope here: refused, kept");
	cat_chk(box_scope_verdict(0, 0, 1, 0) == 3,
		"a box with no scope gets one in a login that can hold one");
	cat_chk(box_scope_verdict(0, 0, 0, 1) == 0,
		"a box with no scope is kept where no login could hold one");
	cat_chk(box_scope_verdict(0, -1, 1, 1) == 0,
		"a box podman cannot inspect is left to podman");
}

/*
 * A removed box's scope goes with its container when nothing is left in it:
 * the empty child cgroups first, deepest first, then the scope. A scope that
 * still holds a process is left whole, a scope already gone is no failure,
 * and a path that is not one of this program's scopes is never touched. The
 * tree here holds directories only, which is what an emptied cgroup is to
 * rmdir.
 */
static void scope_reaped(void)
{
	const char *tmp = getenv("TMPDIR");
	const char *scope = "/c4/delegated/app-kdos-app.x-1.scope";
	char dir[512], path[700];

	snprintf(dir, sizeof(dir), "%s/kdos-cgtest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch cgroup tree");
		return;
	}
	snprintf(path, sizeof(path), "%s%s/kdos-dbus-proxy", dir, scope);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s%s/libpod-e42f/container", dir, scope);
	kb_mkdir_p(path);
	cat_chk(box_scope_reap(dir, scope, 0) == 0,
		"an empty scope is removed");
	snprintf(path, sizeof(path), "%s%s", dir, scope);
	cat_chk(!kb_path_exists(path), "the scope and its children are gone");
	snprintf(path, sizeof(path), "%s/c4/delegated", dir);
	cat_chk(kb_is_dir(path), "the login's delegated subtree stays");
	cat_chk(box_scope_reap(dir, scope, 0) == 0,
		"a scope already gone is no failure");

	snprintf(path, sizeof(path), "%s%s/kdos-dbus-proxy", dir, scope);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s%s/cgroup.events", dir, scope);
	kb_write_file(path, "populated 1\nfrozen 0\n");
	cat_chk(box_scope_reap(dir, scope, 0) != 0,
		"a scope that holds a process is refused");
	snprintf(path, sizeof(path), "%s%s/kdos-dbus-proxy", dir, scope);
	cat_chk(kb_is_dir(path), "nothing of a populated scope is removed");
	snprintf(path, sizeof(path), "%s%s/cgroup.events", dir, scope);
	unlink(path);

	cat_chk(box_scope_reap(dir, "/c4/delegated", 0) != 0,
		"a cgroup that is not a box's scope is refused");
	cat_chk(box_scope_reap(dir,
			       "/c4/delegated/app-kdos-app.x-1.scope/../..",
			       0) != 0,
		"a scope path that climbs out is refused");
	cat_chk(box_scope_reap(dir,
			       "/c4/delegated/app-kdos-app.x-1.scope/libpod-1",
			       0) != 0,
		"a cgroup inside a scope is not taken for the scope");
	cat_chk(box_scope_reap(dir, "/c4/app-kdos-app.x-1.scope", 0) != 0,
		"a scope outside delegated is refused");
	snprintf(path, sizeof(path), "%s/c4/delegated", dir);
	cat_chk(kb_is_dir(path), "a refused path removes nothing");
	snprintf(path, sizeof(path), "%s%s", dir, scope);
	cat_chk(kb_is_dir(path), "a refused path leaves the scope");
	kb_rmtree(dir);
}

/*
 * The bus proxy's own scope: named so the portal reads the box out of it and
 * the resource readers, which take `app-kdos-`, do not; made for the proxy,
 * and not left behind when the proxy cannot be moved; reaped like a box's.
 */
static void bus_scope(void)
{
	const char *tmp = getenv("TMPDIR");
	const char *scope = "/c4/delegated/app-kdosbus-app.x-7.scope";
	char dir[512], path[700], buf[64], name[256];

	box_scope_name("kdosbus", "my-box", 42, name, sizeof(name));
	cat_chk(!strcmp(name, "app-kdosbus-my\\x2dbox-42.scope"),
		"the bus scope's name escapes the box's dashes");
	cat_chk(strncmp(name, "app-kdos-", 9) != 0,
		"a bus scope is not read as the box's own resource use");

	snprintf(dir, sizeof(dir), "%s/kdos-bstest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch cgroup tree");
		return;
	}
	cat_chk(box_bus_scope_enter(dir, scope, 77) != 0,
		"a proxy whose scope cannot be made stays where it is");
	snprintf(path, sizeof(path), "%s/c4/delegated", dir);
	kb_mkdir_p(path);
	cat_chk(box_bus_scope_enter(dir, scope, 77) == 0,
		"the proxy is put in a scope of its own");
	snprintf(path, sizeof(path), "%s%s/cgroup.procs", dir, scope);
	cat_chk(kb_read_file(path, buf, sizeof(buf)) > 0 && atoi(buf) == 77,
		"the scope holds the proxy's pid");
	unlink(path);

	/* A killed keeper's, another box's, and one that is in use. */
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-5.scope", dir);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-y-5.scope", dir);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-6.scope", dir);
	kb_mkdir_p(path);
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-6.scope/cgroup.events", dir);
	kb_write_file(path, "populated 1\nfrozen 0\n");
	box_bus_scope_sweep(dir, "app.x", scope);
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-5.scope", dir);
	cat_chk(!kb_path_exists(path), "a killed keeper's empty scope is swept");
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-y-5.scope", dir);
	cat_chk(kb_is_dir(path), "another box's scope is not");
	snprintf(path, sizeof(path), "%s/c4/delegated/app-kdosbus-app.x-6.scope", dir);
	cat_chk(kb_is_dir(path), "nor one that holds a process");
	snprintf(path, sizeof(path), "%s%s", dir, scope);
	cat_chk(kb_is_dir(path), "nor the keeper's own");

	cat_chk(box_scope_reap(dir, scope, 0) == 0 && !kb_path_exists(path),
		"the bus scope is removed at the keeper's end");
	cat_chk(box_scope_reap(dir, "/c4/delegated/app-kdosx-app.x-1.scope", 0) != 0,
		"no other application's scope is ever taken");
	kb_rmtree(dir);
}

/*
 * A box's file types, over a host that has its own. What a package may bring is
 * a type the host does not define, by a file name the host gives to nothing.
 */
static int mime_has(const KbBuf *b, const char *s)
{
	return b->n && strstr(b->p, s) != NULL;
}

static int mime_run(const MimeHost *h, const char *body, KbBuf *out)
{
	KbBuf x = {0};
	int n;

	kb_buf_free(out);
	memset(out, 0, sizeof(*out));
	kb_buf_printf(&x, "<?xml version=\"1.0\"?>\n<mime-info xmlns=\"u\">%s"
			  "</mime-info>\n", body);
	n = mimepkg_filter(h, x.p, x.n, out);
	kb_buf_free(&x);
	return n;
}

#define T(type, in) "<mime-type type=\"" type "\">" in "</mime-type>"

static void mime_packages(void)
{
	static const char *const bad[] = {
		T("a/b", "<glob pattern='*.q'/>") "<mime-type>",
		"<mime-type type=\"application/x-q\"><glob pattern=\"*.q\"/>",
		"<mime-type type=application/x-q></mime-type>",
		"<mime-type type=\"application/x-q\"><glob pattern=\"*.q\"></mime-type>",
		"<mime-type type=\"application/x-q",
		"<![CDATA[x]]>",
		"</mime-info><mime-info>",
		"<a><a><a><a><a><a><a><a><a><a><a><a><a><a><a><a><a>",
		NULL
	};
	static const char *const wide[] = { "*", "*.*", "*q", "*.[qr]", "*.",
					    "README", "*.q?", "*.a/b", NULL };
	const char *tmp = getenv("TMPDIR");
	char dir[512], path[700];
	KbBuf o = {0};
	MimeHost *h;

	snprintf(dir, sizeof(dir), "%s/kdos-mimetest-XXXXXX",
		 tmp && *tmp ? tmp : "/tmp");
	if (!mkdtemp(dir)) {
		cat_chk(0, "a scratch MIME directory");
		return;
	}
	cat_chk(mimehost_load(dir) == NULL, "a host with no tables is no host");
	snprintf(path, sizeof(path), "%s/types", dir);
	kb_write_file(path, "application/pdf\ntext/plain\n");
	snprintf(path, sizeof(path), "%s/globs2", dir);
	kb_write_file(path, "# made by hand\n50:application/pdf:*.pdf\n"
			    "50:text/plain:*.txt\n50:text/x-c++src:*.C:cs\n");
	snprintf(path, sizeof(path), "%s/aliases", dir);
	kb_write_file(path, "application/acrobat application/pdf\n");
	h = mimehost_load(dir);
	cat_chk(h != NULL, "the host's tables are read");

	cat_chk(mime_run(h, T("application/vnd.scribus",
			      "<comment>Scribus &amp; co</comment>"
			      "<comment xml:lang=\"de\">Scribus-Datei</comment>"
			      "<sub-class-of type=\"application/xml\"/>"
			      "<generic-icon name=\"x-office-document\"/>"
			      "<magic priority=\"90\"><match type=\"string\" value=\"%PDF\" offset=\"0\"/></magic>"
			      "<glob weight=\"100\" pattern=\"*.sla\"/>"
			      "<glob pattern=\"*.SLA\"/>"
			      "<glob pattern=\"*.sla.gz\"/>"), &o) == 1 &&
		mime_has(&o, "<mime-type type=\"application/vnd.scribus\">") &&
		mime_has(&o, "<comment>Scribus &amp; co</comment>") &&
		mime_has(&o, "<comment xml:lang=\"de\">Scribus-Datei</comment>") &&
		mime_has(&o, "<sub-class-of type=\"application/xml\"/>") &&
		mime_has(&o, "<generic-icon name=\"x-office-document\"/>") &&
		mime_has(&o, "<glob pattern=\"*.sla\"/>") &&
		mime_has(&o, "<glob pattern=\"*.sla.gz\"/>"),
		"a type of the application's own passes, with its names and parents");
	cat_chk(!mime_has(&o, "magic") && !mime_has(&o, "weight") &&
		!mime_has(&o, "*.SLA"),
		"its byte rules, its weight and a second spelling do not");
	{
		KbBuf again = {0};

		cat_chk(mimepkg_filter(h, o.p, o.n, &again) == 1 &&
			again.n == o.n && !memcmp(again.p, o.p, o.n),
			"what is written reads back as itself");
		kb_buf_free(&again);
	}
	cat_chk(mime_run(h, T("text/plain", "<glob pattern=\"*.q\"/>"), &o) == 0 &&
		mime_run(h, T("Application/PDF", "<glob pattern=\"*.q\"/>"), &o) == 0 &&
		mime_run(h, T("application/acrobat", "<glob pattern=\"*.q\"/>"), &o) == 0 &&
		!o.n, "a type the host defines, or has an alias for, is refused");
	cat_chk(mime_run(h, T("application/x-q", "<glob pattern=\"*.PDF\"/>"
			      "<glob pattern=\"*.c\"/>"), &o) == 0,
		"a pattern the host gives to a type of its own is refused");
	cat_chk(mime_run(h, T("application/x-q", "<glob pattern=\"*.txt\"/>"
			      "<glob pattern=\"*.q\"/>"), &o) == 1 &&
		!mime_has(&o, "*.txt") && mime_has(&o, "*.q"),
		"and the type keeps the patterns that are its own");
	for (int i = 0; wide[i]; i++) {
		char b[128];

		snprintf(b, sizeof(b), "<mime-type type=\"application/x-q\">"
			 "<glob pattern=\"%s\"/></mime-type>", wide[i]);
		cat_chk(mime_run(h, b, &o) == 0, wide[i]);
	}
	cat_chk(mime_run(h, T("x-scheme-handler/https", "<glob pattern=\"*.q\"/>")
			    T("inode/directory", "<glob pattern=\"*.r\"/>")
			    T("application/x q", "<glob pattern=\"*.s\"/>"), &o) == 0,
		"what is not a file's type is refused");
	cat_chk(mime_run(h, T("application/x-q", "<comment>a&nbsp;b</comment>"
			      "<comment>\xff</comment><comment>a<i/>b</comment>"
			      "<comment>a]]>b</comment>"
			      "<comment xml:lang=\"&quot;\">x</comment>"
			      "<glob pattern=\"*.q\"/>"), &o) == 1 &&
		!mime_has(&o, "<comment"),
		"a comment a parser would not take back is left out");
	for (int i = 0; bad[i]; i++)
		cat_chk(mime_run(h, bad[i], &o) == -1 && !o.n, bad[i]);
	cat_chk(mimepkg_filter(h, "<html></html>", 13, &o) == -1 &&
		mimepkg_filter(h, "", 0, &o) == -1 &&
		mimepkg_filter(h, "<!DOCTYPE m [<!ENTITY a \"b\">]><mime-info/>",
			       44, &o) == -1,
		"another document, an empty one, and one that defines entities");
	/* Every prefix of a good package is refused, and none reads past its
	 * end: each is handed over in a buffer of exactly its length. */
	{
		const char *good = "<mime-info xmlns='u'>" T("application/x-q",
			"<comment xml:lang=\"de\">Q &amp; A</comment>"
			"<glob pattern=\"*.q\"/>") "</mime-info>";
		int refused = 1;

		for (size_t n = 1; n < strlen(good); n++) {
			char *cut = kb_calloc(1, n);

			memcpy(cut, good, n);
			refused &= mimepkg_filter(h, cut, n, &o) == -1;
			free(cut);
		}
		cat_chk(refused && !o.n &&
			mimepkg_filter(h, good, strlen(good), &o) == 1,
			"a package cut short anywhere gives nothing");
	}
	kb_buf_free(&o);
	mimehost_free(h);
	kb_rmtree(dir);
}
#undef T

int boxes_selftest(void)
{
	cat_fail = 0;
	names();
	launcher_ids();
	grants();
	values();
	lanes();
	policy();
	states();
	rules();
	digests();
	foreground();
	rules_kept();
	x11_display();
	cgroup_moves();
	scope_verdicts();
	scope_reaped();
	bus_scope();
	mime_packages();
	if (cat_fail) {
		fprintf(stderr, "boxes --selftest: %d failure(s)\n", cat_fail);
		return 1;
	}
	printf("boxes --selftest: ok\n");
	return 0;
}
