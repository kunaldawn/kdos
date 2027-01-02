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
 * Generate everything the host needs to present a box's apps as its own.
 *
 *   kdos-appbox genlaunchers --packs <fs-root>
 *       every installed app pack, into the root tree under <fs-root>
 *   kdos-appbox genlaunchers --packs --user
 *       every installed app pack and every store box, into the user tree —
 *       what `kdos app install` regenerates
 *   kdos-appbox genlaunchers --packs-dir <dir> <fs-root>
 *       the build's form: one extracted pack per subdirectory of <dir>
 *   kdos-appbox genlaunchers <desktop-dir> <fs-root>
 *       one applications directory, with no pack field in the table
 *
 * Seven outputs, and dropping any one of them breaks something visible:
 *
 *   etc/skel/.local/share/applications/<launcher-id>.desktop
 *       the launcher, named with the LAUNCHER ID — `<box>` for a box with one
 *       launcher, `<box>.<stem>` for each of a box with several — and never
 *       upstream's own desktop-file id. KWin replaces every tagged window's
 *       app_id with the launcher id kdos-boxsock tagged its socket with, and
 *       sets resourceClass and desktopFileName from it, so the Task Manager,
 *       KWin's rules and the window's icon all look for a desktop entry of
 *       exactly that name; under upstream's id every boxed window would show a
 *       generic icon beside a pin that never lights. It also keeps a boxed
 *       copy and a host copy of one program apart, which the Start menu and
 *       "Open with" need.
 *   etc/skel/.local/share/icons/hicolor/<size>/apps/<launcher-id>.<ext>
 *       the application's icon, copied out of its pack under the launcher's
 *       name: the pack's /usr/share/icons is inside the box and nothing on the
 *       host reads it, so an `Icon=` naming upstream's icon finds nothing.
 *   etc/skel/.local/share/applications/mimeinfo.cache
 *       the mime -> desktop-id index. Written here because this directory
 *       is not /usr/share/applications, whose cache kpkg's trigger writes,
 *       and no package install touches it; without the cache the MimeType
 *       lines are never consulted, so no alien app appears in any "Open
 *       with" dialog and none can be a default handler.
 *   usr/share/kdos/alien-apps
 *       name -> in-box command line, its pack and its launcher id, read by
 *       the launch path.
 *   usr/local/bin/<name> -> kdos-appbox
 *       one symlink per app, so every alien app is also a normal command in
 *       $PATH. kdos-appbox dispatches on its own basename, the way busybox
 *       does, which keeps the alien-app path free of any shell.
 *   ~/.local/share/mime/packages/kdos-<box>-<package>.xml (the user's run)
 *       the file types the box's own packages define, so the host can name a
 *       `.sla` and offer the boxed application for it (mimepkg.c).
 *   etc/skel/.config/kwinrulesrc, groups kdos-box-<box>
 *       one window rule per box, the title bar in the box's colour (rules.c).
 *
 * The user's tree is followed by kbuildsycoca6, so KService — the Start menu,
 * KRunner, the Task Manager — sees the new launchers before this returns.
 */

#include "kdos-appbox.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "kxdg.h"

/*
 * Shim names that must never be created in /usr/local/bin. /usr/local/bin is
 * ahead of /usr/bin on PATH, so a shim carrying a host tool's name shadows the
 * native program and dispatches to a box instead. git, gnuplot and mpv are
 * native ports that a pack's desktop entry could also name, which is why they
 * are here beside the shell and system tools; any other name a host program
 * already answers to in /usr/bin is refused the same way when the shims are
 * written (host_has()).
 */
static const char *RESERVED[] = {
	"sh", "bash", "env", "ls", "cp", "mv", "rm", "cat", "sed", "awk", "grep",
	"find", "tar", "gzip", "python3", "perl", "make", "gcc", "kdos",
	"git", "gnuplot", "mpv", "konsole",
	"kdos-appbox", "kdos-box", "xdg-open", "kdos-banner",
	"kdos-shot", "kdos-fetch-app", "kdos-fetch-static", "kdos-getty",
	"rec", "play", "sox", "soxi",
	"kinstall", "kpkg", "kpkgadd",
	"kpkgbuild", "kpkgdel", "kpkgdepends", "ksvc", "service", NULL
};

/*
 * ROOTLESS-INERT. These need raw block devices, and a box is rootless podman:
 * gparted cannot open /dev/sda, gsmartcontrol cannot issue an ATA passthrough
 * and Disks cannot mount anything. They ship in the image because Debian's
 * segment carries them, and a launcher that opens a window saying "no
 * permission" is worse than no launcher — it teaches somebody that the machine
 * is broken rather than that they wanted the host tool. The answer is the
 * native recovery set (testdisk, ddrescue, partclone, parted), which runs as
 * root because it is not in a box at all.
 */
static const char *SKIP_ROOTLESS_INERT[] = {
	"gparted", "gsmartcontrol", "org.gnome.DiskUtility", "org.gnome.Disks",
	"gnome-disks", "testdisk", "org.gnome.baobab-root", "timeshift-gtk", NULL
};

/*
 * THE SESSION'S OWN, AND UNREACHABLE FROM A BOX. Spectacle captures through
 * KWin's ScreenShot2 interface on the session bus, which a box's bus proxy
 * hides on purpose — that interface answers any caller with the whole screen
 * — so a boxed copy opens on an error. The host's Spectacle is installed and
 * is the screenshot tool.
 */
static const char *SKIP_HOST_ONLY[] = {
	"org.kde.spectacle", NULL
};

static const char *SKIP_BASENAMES[] = {
	"xfce4-about", "libfm-pref-apps", "lxshortcut", "pcmanfm-desktop-pref",
	"org.xfce.mousepad-settings", "libreoffice-xsltfilter",
	"org.gnome.gThumb.Import", "org.remmina.Remmina-file", "remmina-gnome",
	"assistant", "designer", "linguist",
	"bleachbit-root", "breezestyleconfig", "kcm_breezedecoration",
	"ktelnetservice6", "org.kde.kded6", "org.kde.kiod6", "org.kde.kwalletd6",
	"com.visualstudio.CodeOSS.UrlHandler", "gnome-disk-image-mounter",
	"gnome-disk-image-writer",
	"python3.13", "calibre-lrfviewer", "com.github.FontManager.FontViewer",
	"org.kicad.eeschema", "org.kicad.gerbview", "org.kicad.pcbnew",
	/* A DEPENDENCY'S ENTRY IS NOT THE PACK'S APPLICATION. Every entry in
	 * the flattened image is read, so what a dependency drops into
	 * /usr/share/applications reaches the menu under the pack that pulled
	 * it in: xterm's two under Grace and GRASS, tkcon's under DS9. Beside
	 * those, a second entry for one program: ParaView's plain `paraview`
	 * beside its reverse-DNS one, and ZynAddSubFX's ALSA, OSS and
	 * multi-channel variants beside the JACK one a box reaches the host's
	 * PipeWire through. */
	"debian-xterm", "debian-uxterm", "tkcon-console", "paraview",
	"zynaddsubfx-alsa", "zynaddsubfx-oss", "zynaddsubfx-jack-multi", NULL
};

/* `in.lsp_plug.` is one entry per LSP plugin, 185 of them, each a JACK host
 * for one effect; the plugins are used from a host program, and a Start menu
 * holding all of them buries every other application. */
static const char *SKIP_PREFIXES[] = {
	"krita_", "carla", "org.kicad.bitmap2component",
	"org.kicad.pcbcalculator", "cups", "display-im", "mediainfo-gui",
	"in.lsp_plug.", NULL
};

/* Short names for upstream ids: the shim on $PATH and the alien-apps table's
 * key, which `kdos app`, the shims and the docs all spell this way. A row is
 * matched against the entry's desktop id and, failing that, against the
 * program its Exec runs, so `codium` is `vscodium` whatever the desktop file
 * is called: VSCodium's own is com.visualstudio.CodeOSS, a name upstream
 * changes without notice and the `deb` row follows the newest release. */
static const char *RENAME[][2] = {
	{ "firefox-esr", "firefox" },
	{ "org.xfce.mousepad", "mousepad" },
	{ "org.gnome.SimpleScan", "simple-scan" },
	{ "org.pwmt.zathura", "zathura" },
	{ "transmission-gtk", "transmission" },
	{ "org.musicbrainz.Picard", "picard" },
	{ "com.github.xournalpp.xournalpp", "xournalpp" },
	{ "com.github.maoschanz.drawing", "drawing" },
	{ "com.github.johnfactotum.Foliate", "foliate" },
	{ "com.obsproject.Studio", "obs" },
	{ "org.gnome.gThumb", "gthumb" },
	{ "org.gnome.Meld", "meld" },
	{ "im.dino.Dino", "dino" },
	{ "io.github.Hexchat", "hexchat" },
	{ "org.remmina.Remmina", "remmina" },
	{ "org.wireshark.Wireshark", "wireshark" },
	{ "org.inkscape.Inkscape", "inkscape" },
	{ "org.kde.krita", "krita" },
	{ "org.darktable.darktable", "darktable" },
	{ "org.freecad.FreeCAD", "freecad" },
	{ "org.keepassxc.KeePassXC", "keepassxc" },
	{ "org.kicad.kicad", "kicad" },
	{ "org.octave.Octave", "octave" },
	{ "org.shotcut.Shotcut", "shotcut" },
	{ "org.stellarium.Stellarium", "stellarium" },
	{ "org.musescore.MuseScore", "musescore" },
	{ "org.zim_wiki.Zim", "zim" },
	{ "fr.handbrake.ghb", "handbrake" },
	{ "org.gnome.baobab", "baobab" },
	{ "org.gnome.DiskUtility", "disks" },
	{ "org.gnome.DejaDup", "dejadup" },
	{ "libreoffice-startcenter", "libreoffice" },
	{ "sol", "aisleriot" },
	{ "supertux2", "supertux" },
	{ "net.minetest.minetest", "luanti" },
	{ "com.libretro.RetroArch", "retroarch" },
	{ "io.mgba.mGBA", "mgba" },
	{ "org.wesnoth.Wesnoth-1.18", "wesnoth" },
	{ "io.github.wxmaxima_developers.wxMaxima", "wxmaxima" },
	{ "io.github.xiaoyifang.goldendict_ng", "goldendict" },
	{ "com.github.wwmm.easyeffects", "easyeffects" },
	{ "org.hydrogenmusic.Hydrogen", "hydrogen" },
	{ "com.github.jeromerobert.pdfarranger", "pdfarranger" },
	{ "com.github.FontManager.FontManager", "font-manager" },
	{ "org.gnome.GHex", "ghex" },
	{ "org.zealdocs.zeal", "zeal" },
	{ "org.bleachbit.BleachBit", "bleachbit" },
	{ "org.fontforge.FontForge", "fontforge" },
	{ "org.kde.kdenlive", "kdenlive" },
	{ "org.scummvm.scummvm", "scummvm" },
	{ "org.gnome.Chess", "gnome-chess" },
	{ "org.gnome.Mines", "gnome-mines" },
	{ "org.gnome.Sudoku", "gnome-sudoku" },
	{ "org.gnome.Quadrapassel", "quadrapassel" },
	{ "calibre-gui", "calibre" },
	{ "calibre-ebook-edit", "calibre-editor" },
	{ "calibre-ebook-viewer", "calibre-viewer" },
	{ "PrusaSlicer", "prusa-slicer" },
	{ "PrusaGcodeviewer", "prusa-gcodeviewer" },
	{ "codium", "vscodium" },
	{ NULL, NULL }
};

/*
 * Extra argv a program on a browser engine needs inside a box, appended after
 * the upstream Exec and before its field code. KEYED ON THE PROGRAM the Exec
 * runs, never on the desktop id: the program is the thing that needs the
 * flags, and a renamed desktop file would otherwise ship a launcher that does
 * not start. Which programs those are is the image's engine record
 * (STORE_ENGINES), written as the image was built.
 *
 * NO SANDBOX FLAG. Chromium takes its namespace sandbox whenever its user
 * may create user namespaces, which a rootless box allows, and then never
 * runs its setuid helper; `--disable-setuid-sandbox` would change nothing
 * but put Chromium's "unsupported command-line flag" bar over every browser
 * window, and `--no-sandbox` would turn the sandbox off.
 *
 *   --ozone-platform-hint=auto  an Electron older than 38 does not pick
 *                               Wayland otherwise
 *   --disable-gpu-compositing   without it an Electron renderer in a box dies
 *                               with "create_immed failed and produced an
 *                               invalid wl_buffer" -> "launch-failed, code
 *                               1002". --disable-gpu also fixes it but turns
 *                               off GPU rasterisation too; this is the smaller
 *                               hammer
 *   --password-store=gnome-libsecret
 *                               under Plasma Chromium picks KWallet's own D-Bus
 *                               API, which a box's bus does not carry, and
 *                               keeps logins unencrypted ("encryption is not
 *                               available on your keyring kwallet"); the Secret
 *                               Service it names instead is what the `secrets`
 *                               grant hands a box
 *
 * A catalogue `args <id> <program> <flags…>` row REPLACES them for that
 * program: an application that parses its own command line refuses a flag
 * it does not know, and Joplin stops at its first unknown one with "Unknown
 * flag: <flag>" in a window that maps like a working one.
 * Such a row names every flag the program needs in a box.
 */
static const char ENGINE_CHROMIUM[] = "--password-store=gnome-libsecret";
static const char ENGINE_ELECTRON[] = "--ozone-platform-hint=auto "
	"--disable-gpu-compositing --password-store=gnome-libsecret";

/* The engine record of the image under `root`: its text, or NULL. */
static char *engines_of(const char *root)
{
	char path[1200];

	snprintf(path, sizeof(path), "%s%s", root, STORE_ENGINES);
	return kb_read_all(path, NULL);
}

/* `chromium` or `electron` for `program` in an engine record, else NULL. */
static const char *engine_kind(const char *rec, const char *program)
{
	size_t pl = strlen(program);

	for (const char *l = rec; l && *l; ) {
		const char *sp = strchr(l, ' '), *nl = strchr(l, '\n');
		size_t ll = nl ? (size_t)(nl - l) : strlen(l);

		if (sp && sp < l + ll && (size_t)(l + ll - sp - 1) == pl &&
		    !strncmp(sp + 1, program, pl))
			return !strncmp(l, "electron ", 9) ? ENGINE_ELECTRON
			     : !strncmp(l, "chromium ", 9) ? ENGINE_CHROMIUM
			     : NULL;
		l = nl ? nl + 1 : NULL;
	}
	return NULL;
}

/* Whether the space-separated `list` holds the word `w`. */
static int has_word(const char *list, const char *w, size_t wl)
{
	for (const char *p = list; *p; ) {
		size_t n = strcspn(p, " ");

		if (n == wl && !strncmp(p, w, wl))
			return 1;
		p += n;
		p += strspn(p, " ");
	}
	return 0;
}

/* The flags `program` of pack `pack` gets: the catalogue's `args` row when
 * there is one, else the engine's. "" when it gets none. */
void launch_extra(const char *pack, const char *program, const char *engines,
		  char *out, size_t n)
{
	const char *eng = engines ? engine_kind(engines, program) : NULL;

	out[0] = 0;
	if (cat_count() && cat_find(pack) &&
	    cat_args(pack, program, out, n) == 0)
		return;
	for (const char *p = eng; p && *p; ) {
		size_t wl = strcspn(p, " "), used = strlen(out);

		if (!has_word(out, p, wl) && used + wl + 2 < n) {
			if (used)
				out[used++] = ' ';
			memcpy(out + used, p, wl);
			out[used + wl] = 0;
		}
		p += wl;
		p += strspn(p, " ");
	}
}

/*
 * Environment assignments in an upstream Exec that force X11. KDOS is
 * Wayland-only, so these are a guaranteed silent failure: debian ships
 * audacity as `env GDK_BACKEND=x11 audacity`, and with no X server GTK exits
 * before printing anything at all. Measured: audacity runs fine on Wayland
 * once the prefix is dropped.
 */
/*
 * Alien software whose interface is a COMMAND and not a launcher.
 *
 * wine is the case that forced this: what a person wants from it is
 * `wine setup.exe` at a prompt, and Debian's own entries for it are
 * NoDisplay=true, which parse_dir writes no launcher for — so without this
 * table the box would contain wine and the host would have no way to reach
 * it. These get
 * an alien-apps row and a /usr/local/bin shim, and deliberately NOT a .desktop:
 * a launcher for `wine` with no arguments opens nothing.
 *
 * Only emitted when the image actually carries the binary: a shim written for
 * a binary an image does not have is a command that dies on "not found".
 */
static const char *COMMANDS[] = {
	"wine", "winecfg", "winetricks", NULL
};

/*
 * Alien software that IS an application and ships no desktop entry at all, so
 * `parse_dir` has nothing to read and the box would hold a program the host
 * cannot reach from a menu.
 *
 * surf is the case that forced it: Debian's package is the binary, a web
 * extension and a man page, because upstream ships no entry and a browser with
 * no launcher claims no scheme — which on a machine whose only other answer is
 * a text browser means installing it changes nothing about what opens a link.
 *
 * WRITTEN HERE AND NOT SHIPPED IN THE PACK. An entry in the image would be an
 * entry apt could replace, and the `Exec` has to name `kdos-appbox run`, which
 * only this side knows how to spell.
 *
 * Only emitted where the image actually carries the binary, the same rule
 * COMMANDS keeps. A STORE BOX HAS NO usr/bin TO PROBE — only its desktop
 * entries and icons are copied out of the image — so there `pkg`, the Debian
 * package that installs the binary, stands in for it: the entry is written
 * for a catalogue row that names that package itself (add_catalogue_entries).
 */
static const struct {
	const char *bin;
	const char *pkg;
	const char *name;
	const char *generic;
	const char *cats;
	const char *mime;
	const char *keywords;
	const char *icon;
	const char *exec;
} ENTRIES[] = {
	{ "surf", "surf", "Surf", "Web Browser", "Network;WebBrowser;",
	  "text/html;application/xhtml+xml;x-scheme-handler/http;"
	  "x-scheme-handler/https;",
	  "web;browser;http;suckless;surf;", "gtk-network", "surf %u" },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL }
};

/*
 * THE X11 CLASS OF A BOXED PROGRAM THAT HAS NO WAYLAND PATH. A Wayland window
 * is matched to its launcher by the id kdos-boxsock tags its socket with; an
 * Xwayland window carries no tag, and the Task Manager matches it by its
 * WM_CLASS against the entry's StartupWMClass. Java and Tk programs name their
 * own class and their entries do not say it, so without a row here the window
 * shows a generic icon beside a pin that never lights. An upstream entry that
 * carries StartupWMClass is believed; a row here wins over it. Keyed on the
 * shim name, the class measured from the running window.
 */
static const char *WMCLASS[][2] = {
	{ "imagej", "ij-ImageJ" },
	{ "jmol", "org-openscience-jmol-app-jmolpanel-JmolPanel" },
	{ "pymol", "PyMOL" },
	{ "surf", "Surf" },
	{ NULL, NULL }
};

static const char *X11_FORCING[] = {
	"GDK_BACKEND=x11", "CLUTTER_BACKEND=x11", "QT_QPA_PLATFORM=xcb",
	"SDL_VIDEODRIVER=x11", "MOZ_ENABLE_WAYLAND=0",
	"ELECTRON_OZONE_PLATFORM_HINT=x11", NULL
};

static int in_list(const char *const *list, const char *s)
{
	for (int i = 0; list[i]; i++)
		if (!strcmp(list[i], s))
			return 1;
	return 0;
}

static const char *lookup(const char *table[][2], const char *key)
{
	for (int i = 0; table[i][0]; i++)
		if (!strcmp(table[i][0], key))
			return table[i][1];
	return NULL;
}

/* ──────────────────────────────────────────────────────────────────────── */

/* A jump-list action: one `[Desktop Action <id>]` group of upstream's entry.
 * `names` is its translated Name lines, ready to write, or NULL. */
#define ACTIONS_MAX 12
typedef struct {
	char id[64];
	char name[160];
	char icon[160];
	char exec[1024];
	char *names;
} LauncherAction;

typedef struct {
	char id[96];
	char base[128];
	char name[160];
	char exec[1024];
	char icon[160];
	char cats[512];
	char mime[2048];
	char keywords[512];
	char generic[160];
	char wmclass[128];	/* the X11 class its window has, "" if unknown */
	char pack[96];		/* the pack that provides it, or "" for an image */
	char lid[128];		/* its launcher id, "" until assign_ids()       */
	char root[1024];	/* the pack's root, where its icons are         */
	int cmdonly;		/* a command, not an application: no launcher */
	int terminal;		/* upstream's Terminal=true: it draws in one */
	char notify[8];		/* upstream's StartupNotify, "" when absent */
	int single;		/* it says it has one main window */
	char *names;		/* translated Name and GenericName lines    */
	LauncherAction *act;
	int nact;
} Launcher;

/*
 * THE TABLE GROWS, because a fixed one silently loses applications. The pack
 * lane parses each pack's OWN desktop entries, so the count is entries, not
 * packs (LibreOffice alone carries eight), and a fixed ceiling drops the tail:
 * no error, an exit status of 0, and a Start menu missing whatever sorted
 * last. It is on the heap so the dispatcher, which is
 * this same binary and runs on every launch, carries no fixed cost for a
 * table only `genlaunchers` fills.
 */
static Launcher *apps;
static int napps, appcap;

static Launcher *app_new(void)
{
	if (napps == appcap) {
		int cap = appcap ? appcap * 2 : 128;
		Launcher *grown = kb_calloc((size_t)cap, sizeof(*grown));
		if (apps) {
			memcpy(grown, apps, (size_t)napps * sizeof(*grown));
			free(apps);
		}
		apps = grown;
		appcap = cap;
	}
	memset(&apps[napps], 0, sizeof(apps[napps]));
	return &apps[napps++];
}

static void apps_clear(void)
{
	for (int i = 0; i < napps; i++) {
		for (int k = 0; k < apps[i].nact; k++)
			free(apps[i].act[k].names);
		free(apps[i].act);
		free(apps[i].names);
	}
	napps = 0;
}

/* Stamped onto every launcher parsed while it is set. The pack lane walks one
 * mounted pack at a time, and this is what ties a shim to the box it should
 * launch in — the third field of the alien-apps table — and an icon to the
 * root it is copied out of. */
static char cur_pack[96];

/*
 * The image root, from the desktop directory it was pointed at: the caller
 * passes <image>/usr/share/applications, so three components up is the root —
 * "" for the host's own /usr/share/applications. -1, and "", when the path is
 * too short to have one.
 */
static int root_of(const char *srcdir, char *root, size_t n)
{
	kb_strlcpy(root, srcdir, n);
	for (int up = 0; up < 3; up++) {
		char *slash = strrchr(root, '/');
		if (!slash) {
			root[0] = 0;
			return -1;
		}
		*slash = 0;
	}
	return 0;
}

/* A field code is a `%` and one letter and nothing else. The four that name
 * the file or URL the user picked are kept; the rest (%i, %c, %k …) are
 * dropped, because nothing fills them in here. */
static int ends_with(const char *s, const char *suffix);
static int drop_field_code(const char *w)
{
	if (w[0] != '%' || !isalpha((unsigned char)w[1]) || w[2])
		return 0;
	return !(w[1] == 'U' || w[1] == 'F' || w[1] == 'f' || w[1] == 'u');
}

/*
 * QUOTE-AWARE, and it has to be. An Exec value is not a whitespace-separated
 * list: debian ships `Exec="/usr/bin/gsmartcontrol-root"` and
 * `Exec=sh -c "wesnoth-1.18 >/dev/null 2>&1"`, and a `strtok(" ")` turns the
 * first into a path that begins with a quote and the second into five words.
 * Both were in the shipped table and both looked, from the launcher, exactly
 * like an application that does not start.
 *
 * The split keeps field codes verbatim (`nfiles < 0`) because this REWRITES an
 * Exec line rather than running one — the placeholders have to survive into
 * the file — and the join re-quotes every word through kxdg_exec_quote, which
 * quotes anything Plasma's KIO would otherwise hand to `/bin/sh -c`. The entry
 * comes from a box, so a word left bare here is a command the box runs on the
 * host. Returns 0, or -1 when the line holds no word or a word did not fit, so
 * what is in `out` is not the whole command.
 */
static int clean_exec(const char *in, char *out, size_t cap)
{
	const char *words[128];
	char store[2048];
	int nw = kxdg_exec_split(in, NULL, -1, store, sizeof(store), words,
				 128);
	int keep_n = 0, lost = nw <= 0;

	for (int i = 0; i < nw; i++)
		if (!drop_field_code(words[i]))
			words[keep_n++] = words[i];
	nw = keep_n;

	if (nw && !strcmp(words[0], "env")) {
		const char *keep[128];
		int nk = 0;
		keep[nk++] = words[0];
		int i = 1;
		while (i < nw && strchr(words[i], '=')) {
			if (!in_list(X11_FORCING, words[i]))
				keep[nk++] = words[i];
			i++;
		}
		if (nk == 1)		/* nothing left to set */
			nk = 0;
		for (int j = i; j < nw && nk < 128; j++)
			keep[nk++] = words[j];
		memcpy(words, keep, (size_t)nk * sizeof(*keep));
		nw = nk;
	}

	out[0] = 0;
	size_t used = 0;
	for (int i = 0; i < nw; i++) {
		char q[1024];
		if (kxdg_exec_quote(words[i], q, sizeof(q)) != 0) {
			lost = 1;
			continue;
		}
		size_t n = strlen(q);
		if (used + n + 2 >= cap) {
			lost = 1;
			break;
		}
		if (used)
			out[used++] = ' ';
		memcpy(out + used, q, n);
		used += n;
		out[used] = 0;
	}
	return lost || !used ? -1 : 0;
}

/*
 * THE COMMAND A LAUNCHER RUNS IN THE BOX, from an upstream Exec line: cleaned,
 * with the arguments the catalogue or the box's engine record gives its
 * program. The same for the entry and for each of its actions, because a
 * `New Window` started without the flags the window was started with fails
 * where the launcher works. Returns clean_exec's verdict.
 */
static int box_exec(const char *ex, const char *engines, char *out, size_t cap)
{
	char key[128], cleaned[1024], extra[512] = "";
	int rc = clean_exec(ex, cleaned, sizeof(cleaned)), w = -1;

	app_exec_key(ex, key, sizeof(key));
	if (key[0])
		launch_extra(cur_pack, key, engines, extra, sizeof(extra));
	/* A line the extra argv would push past the field is kept without it: a
	 * cut one loses its field code, or ends inside a flag. */
	if (extra[0]) {
		char *pct = NULL;

		/* The extra argv has to land BEFORE the field code, or it is
		 * read as another filename, and before a `--` that ends the
		 * options, or it is read as an operand: Discord's entry runs
		 * `/usr/bin/discord --url -- %u`. */
		for (char *p = strchr(cleaned, ' '); p && !pct;
		     p = strchr(p + 1, ' '))
			if (p[1] == '%' || (p[1] == '-' && p[2] == '-' &&
					    (p[3] == ' ' || !p[3])))
				pct = p + 1;
		if (!pct)
			w = snprintf(out, cap, "%s %s", cleaned, extra);
		else
			w = snprintf(out, cap, "%.*s%s %s",
				     (int)(pct - cleaned), cleaned, extra, pct);
	}
	if (w < 0 || (size_t)w >= cap)
		kb_strlcpy(out, cleaned, cap);
	return rc;
}

/*
 * A DESKTOP ID FROM A BOX IS A FILE NAME, AND A FILE NAME HOLDS ANY BYTE BUT
 * `/` AND NUL. Written into an entry, a line break in one starts a key of the
 * box's choosing, and an `Exec=` among them runs on the host, outside the box.
 */
int desktop_id_ok(const char *id)
{
	for (const unsigned char *p = (const unsigned char *)id; *p; p++)
		if (*p < 0x20 || *p == 0x7f)
			return 0;
	return 1;
}

/* What the launcher of the entry that runs `program` runs in its box, out of
 * the image copied to `root`: box_exec over its Exec line and that image's own
 * engine record. -1 for no such entry or none with a whole command. */
int launcher_command(const char *root, const char *program, char *out,
		     size_t n, char *id, size_t in, int *terminal)
{
	char *dir = kb_path_join(root, "usr/share/applications");
	char **files = kb_listdir(dir, NULL);
	char *engines = engines_of(root);
	int rc = -1;

	for (char **f = files; f && *f && rc != 0; f++) {
		char key[128], *path;
		KxdgEntry e;

		if (!ends_with(*f, ".desktop"))
			continue;
		path = kb_path_join(dir, *f);
		if (kxdg_load(&e, path, "Desktop Entry") == 0) {
			const char *ex = kxdg_get(&e, "Exec", "");

			app_exec_key(ex, key, sizeof(key));
			if (!strcmp(key, program)) {
				rc = box_exec(ex, engines, out, n);
				*terminal = kxdg_bool(&e, "Terminal", 0);
				snprintf(id, in, "%.*s",
					 (int)(strlen(*f) - 8), *f);
			}
			kxdg_free(&e);
		}
		free(path);
	}
	free(engines);
	kb_strv_free(files);
	free(dir);
	return rc;
}

/*
 * A KEY'S TRANSLATIONS, as the lines to write: `Name[pt_BR]=...`. kxdg_load
 * folds keys to lower case and KConfig matches a locale by its exact case, so
 * the territory goes back to capitals. ONLY A LOCALE'S CHARACTERS ARE WRITTEN
 * BETWEEN THE BRACKETS: KConfig reads `Name[$e]` as a value to expand, and
 * runs the `$(command)` in it, on the host.
 */
#define LOCALES_MAX 200

static void locale_lines(const KxdgEntry *e, const char *stem, KbBuf *b)
{
	size_t sl = strlen(stem);
	int n = 0;

	for (int i = 0; i < e->n && n < LOCALES_MAX; i++) {
		const char *k = e->v[i].key, *c;
		char loc[24];
		size_t l = 0;
		int terr = 0;

		if (strncasecmp(k, stem, sl) || k[sl] != '[')
			continue;
		for (c = k + sl + 1; *c && *c != ']' && l + 1 < sizeof(loc); c++) {
			if (!isalnum((unsigned char)*c) && *c != '_' && *c != '@')
				break;
			if (*c == '_' || *c == '@')
				terr = *c == '_';
			loc[l++] = terr ? (char)toupper((unsigned char)*c) : *c;
		}
		loc[l] = '\0';
		if (l < 2 || strcmp(c, "]") || !e->v[i].val[0] ||
		    strlen(e->v[i].val) > 256)
			continue;
		kb_buf_printf(b, "%s[%s]=%s\n", stem, loc, e->v[i].val);
		n++;
	}
}

/* The buffer's text, the caller's to free, or NULL for an empty one. */
static char *buf_take(KbBuf *b)
{
	char *s = b->n ? kb_strdup(b->p) : NULL;

	kb_buf_free(b);
	return s;
}

/*
 * THE JUMP LIST. Each action `Actions=` names whose group has a Name and an
 * Exec that parses whole is kept, in the entry's order, up to ACTIONS_MAX. One
 * that has not is dropped alone: an action starts by D-Bus activation when it
 * has no Exec, and a box's bus name is not the host's to activate. The id is
 * held to the specification's characters because it is written into a group
 * header.
 */
static void read_actions(Launcher *a, const KxdgEntry *e, const char *path,
			 const char *engines)
{
	char *list = kb_strdup(kxdg_get(e, "Actions", "")), *save = NULL;

	for (char *id = strtok_r(list, ";", &save); id && a->nact < ACTIONS_MAX;
	     id = strtok_r(NULL, ";", &save)) {
		char group[96];
		LauncherAction act = {0};
		KxdgEntry g;
		KbBuf names = {0};
		int dup = 0;

		if (!*id || strlen(id) >= sizeof(act.id) ||
		    strspn(id, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstu"
			       "vwxyz0123456789_-") != strlen(id))
			continue;
		for (int k = 0; k < a->nact && !dup; k++)
			dup = !strcmp(a->act[k].id, id);
		if (dup)
			continue;
		snprintf(group, sizeof(group), "Desktop Action %s", id);
		if (kxdg_load(&g, path, group) != 0)
			continue;
		kb_strlcpy(act.id, id, sizeof(act.id));
		kb_strlcpy(act.name, kxdg_get(&g, "Name", ""), sizeof(act.name));
		kb_strlcpy(act.icon, kxdg_get(&g, "Icon", ""), sizeof(act.icon));
		if (act.name[0] && box_exec(kxdg_get(&g, "Exec", ""), engines,
					    act.exec, sizeof(act.exec)) == 0) {
			locale_lines(&g, "Name", &names);
			act.names = buf_take(&names);
			if (!a->act)
				a->act = kb_calloc(ACTIONS_MAX, sizeof(act));
			a->act[a->nact++] = act;
		}
		kxdg_free(&g);
	}
	free(list);
}

static int ends_with(const char *s, const char *suffix)
{
	size_t n = strlen(s), m = strlen(suffix);
	return n >= m && !strcmp(s + n - m, suffix);
}

static int starts_with_any(const char *const *list, const char *s)
{
	for (int i = 0; list[i]; i++)
		if (!strncmp(s, list[i], strlen(list[i])))
			return 1;
	return 0;
}

/* `Categories=` is `;`-separated tokens; a token is matched whole —
 * `X-GNOME-NetworkSettings` contains the word Settings and is not the category,
 * and a substring test would drop Remmina's launcher for it. */
static int has_category(const char *cats, const char *want)
{
	size_t wl = strlen(want);
	for (const char *p = cats; p && *p; ) {
		const char *e = strchr(p, ';');
		size_t l = e ? (size_t)(e - p) : strlen(p);
		if (l == wl && !strncmp(p, want, wl))
			return 1;
		if (!e)
			break;
		p = e + 1;
	}
	return 0;
}

/*
 * A HIDDEN ENTRY'S FILE TYPES GO TO THE VISIBLE LAUNCHER RUNNING ITS PROGRAM.
 * Debian splits an application's entries by package: zathura's own entry is
 * the launcher and claims no type, and each plugin package (zathura-pdf-poppler,
 * -djvu, -cb) ships a NoDisplay entry with the same `Exec=zathura %U` and the
 * MimeType. Dropping a hidden entry whole leaves the application claiming
 * nothing, never offered for a PDF and never a default handler. A hidden entry
 * still gets no launcher and no shim of its own, and one whose program no
 * visible launcher of the same directory runs lends its types to nothing.
 */
typedef struct {
	char key[128];
	char mime[1024];
} HiddenMime;

static void mime_append(char *dst, size_t cap, const char *add)
{
	char copy[1024], *save = NULL;

	kb_strlcpy(copy, add, sizeof(copy));
	for (char *t = strtok_r(copy, ";", &save); t;
	     t = strtok_r(NULL, ";", &save)) {
		size_t tl = strlen(t), have = strlen(dst);
		int dup = 0;

		for (const char *p = dst; *p && !dup; ) {
			const char *e = strchr(p, ';');
			size_t l = e ? (size_t)(e - p) : strlen(p);

			dup = l == tl && !strncmp(p, t, tl);
			p = e ? e + 1 : p + l;
		}
		if (dup || !tl || have + tl + 2 > cap)
			continue;
		if (have && dst[have - 1] != ';')
			dst[have++] = ';';
		memcpy(dst + have, t, tl);
		dst[have + tl] = ';';
		dst[have + tl + 1] = '\0';
	}
}

static void parse_dir(const char *srcdir)
{
	char **files = kb_listdir(srcdir, NULL);
	char root[1024];
	HiddenMime hidden[32];
	int nhidden = 0, first = napps;

	if (!files)
		kb_die("cannot read %s", srcdir);
	root_of(srcdir, root, sizeof(root));
	char *engines = engines_of(root);

	for (char **f = files; *f; f++) {
		if (!ends_with(*f, ".desktop"))
			continue;

		char base[128];
		size_t blen = strlen(*f) - 8;
		if (blen >= sizeof(base))
			continue;
		memcpy(base, *f, blen);
		base[blen] = 0;
		if (!desktop_id_ok(base))
			continue;

		/* These lists are about Debian's entries. An AppImage's box
		 * has one entry, under a name its author chose: it is always
		 * taken, and its shim is the box's own name, which hides no
		 * command of the host's. */
		int ours = strncmp(cur_pack, STORE_APPIMAGE_PREFIX,
				   sizeof(STORE_APPIMAGE_PREFIX) - 1) != 0;

		if (ours && (in_list(SKIP_BASENAMES, base) ||
			     in_list(SKIP_ROOTLESS_INERT, base) ||
			     in_list(SKIP_HOST_ONLY, base) ||
			     starts_with_any(SKIP_PREFIXES, base)))
			continue;

		char *path = kb_path_join(srcdir, *f);
		KxdgEntry e;
		if (kxdg_load(&e, path, "Desktop Entry") != 0) {
			free(path);
			continue;
		}

		const char *type = kxdg_get(&e, "Type", "Application");
		const char *name = kxdg_get(&e, "Name", NULL);
		const char *ex = kxdg_get(&e, "Exec", "");
		const char *cats = kxdg_get(&e, "Categories", "");

		if (kxdg_bool(&e, "NoDisplay", 0) && !strcmp(type, "Application") &&
		    *ex && *kxdg_get(&e, "MimeType", "") && nhidden < 32) {
			app_exec_key(ex, hidden[nhidden].key,
				     sizeof(hidden[0].key));
			kb_strlcpy(hidden[nhidden].mime,
				   kxdg_get(&e, "MimeType", ""),
				   sizeof(hidden[0].mime));
			if (hidden[nhidden].key[0])
				nhidden++;
		}
		if (kxdg_bool(&e, "NoDisplay", 0) || strcmp(type, "Application") ||
		    !name || !*ex ||
		    /* A Settings-only entry belongs to the box's own desktop,
		     * not to ours; one that is also System is a real tool. */
		    (has_category(cats, "Settings") && !has_category(cats, "System"))) {
			free(path);
			kxdg_free(&e);
			continue;
		}

		Launcher *a = app_new();

		kb_strlcpy(a->pack, cur_pack, sizeof(a->pack));
		kb_strlcpy(a->base, base, sizeof(a->base));
		/*
		 * THE SHIM IS NAMED AFTER THE PROGRAM, not after the desktop
		 * id. `org.kde.rkward.desktop` runs `rkward`, and `rkward` is
		 * what a person types and what Debian put in /usr/bin — a shim
		 * called `org.kde.rkward` is one nobody finds, and the whole
		 * KDE segment is reverse-DNS. RENAME still wins where upstream's
		 * program name is not the one people know (firefox-esr →
		 * firefox); a program name that is reserved, empty or odd falls
		 * back to the lowercased id, which is unique by construction.
		 */
		char key[128];
		app_exec_key(ex, key, sizeof(key));
		const char *ren = ours ? lookup(RENAME, base) : cur_pack;
		if (!ren && key[0])
			ren = lookup(RENAME, key);
		if (ren) {
			kb_strlcpy(a->id, ren, sizeof(a->id));
		} else if (key[0] && !in_list(RESERVED, key) &&
			   strspn(key, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				       "abcdefghijklmnopqrstuvwxyz0123456789._+-")
			   == strlen(key)) {
			kb_strlcpy(a->id, key, sizeof(a->id));
		} else {
			kb_strlcpy(a->id, base, sizeof(a->id));
			for (char *p = a->id; *p; p++)
				*p = (char)tolower((unsigned char)*p);
		}

		kb_strlcpy(a->name, name, sizeof(a->name));
		kb_strlcpy(a->cats, cats, sizeof(a->cats));
		kb_strlcpy(a->icon, kxdg_get(&e, "Icon", ""), sizeof(a->icon));
		kb_strlcpy(a->mime, kxdg_get(&e, "MimeType", ""), sizeof(a->mime));
		kb_strlcpy(a->keywords, kxdg_get(&e, "Keywords", ""),
			   sizeof(a->keywords));
		kb_strlcpy(a->generic, kxdg_get(&e, "GenericName", ""),
			   sizeof(a->generic));
		kb_strlcpy(a->wmclass, kxdg_get(&e, "StartupWMClass", ""),
			   sizeof(a->wmclass));
		kb_strlcpy(a->root, root, sizeof(a->root));
		/* R, octave-cli and the like say `Terminal=true`, and the Start
		 * menu runs such an entry in Konsole. Written as false, the
		 * program was started with a pipe for stdin, and R answers that
		 * with "you must specify --save" and exits. */
		a->terminal = kxdg_bool(&e, "Terminal", 0);

		kb_strlcpy(a->notify, kxdg_get(&e, "StartupNotify", ""),
			   sizeof(a->notify));
		a->single = kxdg_bool(&e, "SingleMainWindow", 0) ||
			    kxdg_bool(&e, "X-GNOME-SingleWindow", 0);
		box_exec(ex, engines, a->exec, sizeof(a->exec));
		{
			KbBuf names = {0};

			locale_lines(&e, "Name", &names);
			/* The specification has no translation of a key the
			 * entry does not have. */
			if (*kxdg_get(&e, "GenericName", ""))
				locale_lines(&e, "GenericName", &names);
			a->names = buf_take(&names);
		}
		read_actions(a, &e, path, engines);

		free(path);
		kxdg_free(&e);
	}
	kb_strv_free(files);
	free(engines);

	for (int h = 0; h < nhidden; h++)
		for (int i = first; i < napps; i++) {
			char key[128];

			app_exec_key(apps[i].exec, key, sizeof(key));
			if (!strcmp(key, hidden[h].key))
				mime_append(apps[i].mime, sizeof(apps[i].mime),
					    hidden[h].mime);
		}
}

static void add_entry(int i, const char *pack, const char *root)
{
	Launcher *a = app_new();

	kb_strlcpy(a->pack, pack, sizeof(a->pack));
	kb_strlcpy(a->id, ENTRIES[i].bin, sizeof(a->id));
	kb_strlcpy(a->base, ENTRIES[i].bin, sizeof(a->base));
	kb_strlcpy(a->name, ENTRIES[i].name, sizeof(a->name));
	kb_strlcpy(a->generic, ENTRIES[i].generic, sizeof(a->generic));
	kb_strlcpy(a->cats, ENTRIES[i].cats, sizeof(a->cats));
	kb_strlcpy(a->mime, ENTRIES[i].mime, sizeof(a->mime));
	kb_strlcpy(a->keywords, ENTRIES[i].keywords, sizeof(a->keywords));
	kb_strlcpy(a->exec, ENTRIES[i].exec, sizeof(a->exec));
	kb_strlcpy(a->icon, ENTRIES[i].icon, sizeof(a->icon));
	kb_strlcpy(a->root, root, sizeof(a->root));
}

static void add_commands(const char *srcdir)
{
	char root[1024];

	if (root_of(srcdir, root, sizeof(root)) != 0)
		return;

	for (int i = 0; COMMANDS[i]; i++) {
		char probe[1200];
		snprintf(probe, sizeof(probe), "%s/usr/bin/%s", root, COMMANDS[i]);
		if (!kb_path_exists(probe))
			continue;
		Launcher *a = app_new();
		a->cmdonly = 1;
		kb_strlcpy(a->pack, cur_pack, sizeof(a->pack));
		kb_strlcpy(a->id, COMMANDS[i], sizeof(a->id));
		kb_strlcpy(a->base, COMMANDS[i], sizeof(a->base));
		kb_strlcpy(a->name, COMMANDS[i], sizeof(a->name));
		kb_strlcpy(a->exec, COMMANDS[i], sizeof(a->exec));
	}

	for (int i = 0; ENTRIES[i].bin; i++) {
		char probe[1200];

		snprintf(probe, sizeof(probe), "%s/usr/bin/%s", root,
			 ENTRIES[i].bin);
		if (kb_path_exists(probe))
			add_entry(i, cur_pack, root);
	}
}

/* ──────────────────────────────────────────────────────────────────────── */

/*
 * THE LAUNCHER ID. A box with one launcher is its own launcher; a box whose
 * pack exports several (app.maxima carries maxima and wxmaxima) gives each
 * `<box>.<stem>`, the stem being the shim name with every character an app id
 * component cannot carry turned into `_`. The stem carries no dot, which is
 * what lets a reader find the box from the id: the id itself, or the id less
 * its last component.
 */
void launcher_id(const char *box, const char *stem, int several, char *out,
		 size_t n)
{
	size_t at;

	if (!several || !stem || !*stem) {
		kb_strlcpy(out, box, n);
		return;
	}
	at = (size_t)snprintf(out, n, "%s.", box);
	for (const char *c = stem; *c && at + 1 < n; c++)
		out[at++] = isalnum((unsigned char)*c) || *c == '_' || *c == '-'
			  ? *c : '_';
	if (at < n)
		out[at] = '\0';
	/* A stem that cannot start a component is given one that can. */
	if (out[strlen(box) + 1] == '-')
		out[strlen(box) + 1] = '_';
}

/* Every application of a pack gets its launcher id, once the whole set is
 * read, because whether a pack has several is a fact about the set. Two
 * shims that clean to the same stem keep the first one's id and the second
 * gets its upstream id's stem, so no two launchers share a file name. */
static void assign_ids(void)
{
	for (int i = 0; i < napps; i++) {
		Launcher *a = &apps[i];
		int several = 0;

		if (a->cmdonly || !a->pack[0])
			continue;
		for (int k = 0; k < napps && !several; k++)
			several = k != i && !apps[k].cmdonly &&
				  !strcmp(apps[k].pack, a->pack);
		launcher_id(a->pack, a->id, several, a->lid, sizeof(a->lid));
		for (int k = 0; k < i; k++)
			if (!strcmp(apps[k].lid, a->lid)) {
				launcher_id(a->pack, a->base, 1, a->lid,
					    sizeof(a->lid));
				break;
			}
	}
}

/*
 * THE ICON, COPIED OUT OF THE PACK UNDER THE LAUNCHER'S NAME. An `Icon=` is a
 * theme name looked up in the HOST's icon themes, and the application's own
 * icon is inside its pack, which nothing on the host reads; a boxed launcher
 * naming upstream's icon shows a generic one. Every size and format the pack
 * has in hicolor is copied, then /usr/share/pixmaps as the unthemed fallback
 * KIconLoader also searches, and an absolute `Icon=` path inside the pack is
 * copied as it is.
 *
 * The files written are listed in <data>/kdos/launcher-icons, and that list is
 * what the next run deletes before it writes: the icon directories are shared
 * with every other program that installs one, so nothing is swept by pattern.
 * `kdos-box export` copies a box's icon the same way, from the files it took
 * out of the running box, and deletes exactly the names its launcher id
 * gives them when the launcher goes (launcher_icons_remove).
 */
static const char *const ICON_EXTS[] = { "svg", "svgz", "png", "xpm", NULL };

static int copy_icon(const char *src, const char *dst, KbBuf *manifest,
		     const char *data)
{
	char dir[1024];
	char *slash;

	kb_strlcpy(dir, dst, sizeof(dir));
	slash = strrchr(dir, '/');
	if (slash) {
		*slash = '\0';
		kb_mkdir_p(dir);
	}
	if (kb_copy_file(src, dst) != 0)
		return 0;
	if (manifest)
		kb_buf_printf(manifest, "%s\n", dst + strlen(data) + 1);
	return 1;
}

int launcher_icons_copy(const char *root, const char *icon, const char *lid,
			const char *data, KbBuf *manifest)
{
	char path[2048], dst[4096];
	char **sizes;
	int n = 0;

	if (!icon[0] || !root[0] || !lid[0])
		return 0;
	if (icon[0] == '/') {
		const char *dot = strrchr(icon, '.');

		snprintf(path, sizeof(path), "%s%s", root, icon);
		if (!dot || strchr(dot, '/') || !kb_path_exists(path))
			return 0;
		snprintf(dst, sizeof(dst), "%s/pixmaps/%s%s", data, lid, dot);
		return copy_icon(path, dst, manifest, data);
	}
	if (strchr(icon, '/'))
		return 0;
	snprintf(path, sizeof(path), "%s/usr/share/icons/hicolor", root);
	sizes = kb_listdir(path, NULL);
	for (char **sz = sizes; sz && *sz; sz++) {
		for (int e = 0; ICON_EXTS[e]; e++) {
			char src[4096];

			snprintf(src, sizeof(src), "%s/%s/apps/%s.%s", path, *sz,
				 icon, ICON_EXTS[e]);
			if (!kb_path_exists(src))
				continue;
			snprintf(dst, sizeof(dst), "%s/icons/hicolor/%s/apps/%s.%s",
				 data, *sz, lid, ICON_EXTS[e]);
			n += copy_icon(src, dst, manifest, data);
		}
	}
	kb_strv_free(sizes);
	if (n)
		return n;
	for (int e = 0; ICON_EXTS[e]; e++) {
		char src[4096];

		snprintf(src, sizeof(src), "%s/usr/share/pixmaps/%s.%s", root,
			 icon, ICON_EXTS[e]);
		if (!kb_path_exists(src))
			continue;
		snprintf(dst, sizeof(dst), "%s/pixmaps/%s.%s", data, lid,
			 ICON_EXTS[e]);
		return copy_icon(src, dst, manifest, data);
	}
	return 0;
}

int launcher_icons_remove(const char *lid, const char *data)
{
	char path[2048], f[4096];
	char **sizes;
	int n = 0;

	if (!lid[0] || strchr(lid, '/'))
		return 0;
	snprintf(path, sizeof(path), "%s/icons/hicolor", data);
	sizes = kb_listdir(path, NULL);
	for (char **sz = sizes; sz && *sz; sz++)
		for (int e = 0; ICON_EXTS[e]; e++) {
			snprintf(f, sizeof(f), "%s/%s/apps/%s.%s", path, *sz, lid,
				 ICON_EXTS[e]);
			n += unlink(f) == 0;
		}
	kb_strv_free(sizes);
	for (int e = 0; ICON_EXTS[e]; e++) {
		snprintf(f, sizeof(f), "%s/pixmaps/%s.%s", data, lid,
			 ICON_EXTS[e]);
		n += unlink(f) == 0;
	}
	return n;
}

static int export_icon(const Launcher *a, const char *data, KbBuf *manifest)
{
	return launcher_icons_copy(a->root, a->icon, a->lid, data, manifest);
}

/* The previous run's icons go, by the list it left. */
static void sweep_icons(const char *data)
{
	char list[2048];
	size_t len = 0;
	char *text;

	snprintf(list, sizeof(list), "%s/kdos/launcher-icons", data);
	text = kb_read_all(list, &len);
	for (char *l = text, *nl; l && *l; l = nl) {
		char p[2048];

		nl = strchr(l, '\n');
		if (nl)
			*nl++ = '\0';
		/* A line naming a parent directory is no icon this wrote. */
		if (!*l || strstr(l, "..") || *l == '/')
			continue;
		snprintf(p, sizeof(p), "%s/%s", data, l);
		unlink(p);
	}
	free(text);
	unlink(list);
}

/* The launcher id is what a tagged Wayland window carries as its class; an X11
 * window brings its own, and a known one is what the entry has to name for
 * that window to find it: the measured table's for `cmd`, then upstream's. */
const char *launcher_wmclass(const char *cmd, const char *upstream,
			     const char *lid)
{
	const char *wm = lookup(WMCLASS, cmd);

	return wm ? wm : upstream && *upstream ? upstream : lid;
}

/*
 * THE NAME THE APPLICATION CALLS ITSELF BY. A boxed program's notifications
 * carry its own desktop id in the `desktop-entry` hint, and no entry of that
 * name is on the host: this one is named for the box. Plasma's notification
 * service and its AppStream runner both fall back to an entry whose
 * `X-Flatpak-RenamedFrom` lists the id, which is how a renamed Flatpak is
 * found, so the key gives the notification the launcher's name, icon and
 * settings with no patch. The list is `;`-separated, so an id holding one is
 * left out.
 */
void launcher_renamed_from(KbBuf *b, const char *upstream)
{
	if (upstream && *upstream && !strpbrk(upstream, ";\\"))
		kb_buf_printf(b, "X-Flatpak-RenamedFrom=%s.desktop;\n", upstream);
}

static void write_launchers(const char *dir, const char *data)
{
	KbBuf manifest = {0};

	kb_mkdir_p(dir);

	/* Cleared by MARKER, not by name: a launcher's file name follows its
	 * box and its stem, either of which a pack version can change, and an
	 * orphan launcher is a dead icon in the Start menu. */
	char **old = kb_listdir(dir, NULL);
	for (char **f = old; f && *f; f++) {
		if (!ends_with(*f, ".desktop"))
			continue;
		char *p = kb_path_join(dir, *f);
		size_t n = 0;
		char *d = kb_read_all(p, &n);
		if (d && strstr(d, "X-KDOS-Alien=true"))
			unlink(p);
		free(d);
		free(p);
	}
	kb_strv_free(old);
	sweep_icons(data);

	for (int i = 0; i < napps; i++) {
		Launcher *a = &apps[i];
		if (a->cmdonly)
			continue;
		KbBuf b = {0};
		char lead[256] = "", icon[160];
		const char *leafid = a->lid[0] ? a->lid : a->base;

		/*
		 * THE LAUNCHER CARRIES THE BOX AND ITS OWN ID. `-b <pack>` is
		 * the pack id, and the pack id is what a box profile is filed
		 * under (~/.config/kdos/boxes/<pack>.conf) — so `run` skips the
		 * exec→pack table entirely and a reader takes a guest's policy
		 * key straight off the argv instead of reversing the box layout
		 * out of an absolute Exec. `-l` is the launcher id its windows
		 * take, which is this file's own name. A row with no pack keeps
		 * the bare verb, and both sides fall back to the program's own
		 * name.
		 */
		if (a->pack[0])
			snprintf(lead, sizeof(lead), "-b %s -l %s ", a->pack,
				 a->lid);
		kb_strlcpy(icon, a->icon, sizeof(icon));
		if (export_icon(a, data, &manifest))
			kb_strlcpy(icon, a->lid, sizeof(icon));
		kb_buf_printf(&b,
			      "[Desktop Entry]\n"
			      "Type=Application\n"
			      "Name=%s\n"
			      "Comment=%s%s%s\n"
			      "Exec=kdos-appbox %srun %s\n"
			      "Icon=%s\n"
			      "Terminal=%s\n"
			      "Categories=%s\n",
			      a->name, a->generic[0] ? a->generic : a->name,
			      a->pack[0] ? " — in the box " : " — boxed",
			      a->pack,
			      lead, a->exec, icon,
			      a->terminal ? "true" : "false", a->cats);
		if (a->generic[0])
			kb_buf_printf(&b, "GenericName=%s\n", a->generic);
		if (a->names)
			kb_buf_str(&b, a->names);
		if (a->mime[0])
			kb_buf_printf(&b, "MimeType=%s\n", a->mime);
		/* "box" is a word a person can search the Start menu by, and
		 * it is how the boxed copy of a program the host also carries
		 * is told from the native one in KRunner. */
		kb_buf_printf(&b, "Keywords=%s%sbox;\n", a->keywords,
			      a->keywords[0] && !ends_with(a->keywords, ";")
			      ? ";" : "");
		kb_buf_printf(&b, "StartupWMClass=%s\n",
			      launcher_wmclass(a->id, a->wmclass, leafid));
		if (!strcasecmp(a->notify, "true") ||
		    !strcasecmp(a->notify, "false"))
			kb_buf_printf(&b, "StartupNotify=%s\n",
				      strcasecmp(a->notify, "true") ? "false"
								    : "true");
		if (a->single)
			kb_buf_str(&b, "SingleMainWindow=true\n");
		if (a->pack[0]) {
			kb_buf_printf(&b, "X-KDOS-Box=%s\nX-KDOS-Upstream=%s\n",
				      a->pack, a->base);
			launcher_renamed_from(&b, a->base);
		}
		kb_buf_str(&b, "X-KDOS-Alien=true\n");
		if (a->nact) {
			kb_buf_str(&b, "Actions=");
			for (int k = 0; k < a->nact; k++)
				kb_buf_printf(&b, "%s;", a->act[k].id);
			kb_buf_str(&b, "\n");
		}
		/* After every key of the entry's own: a key below a group's
		 * header is that group's. */
		for (int k = 0; k < a->nact; k++) {
			const LauncherAction *t = &a->act[k];

			kb_buf_printf(&b, "\n[Desktop Action %s]\nName=%s\n%s"
					  "Exec=kdos-appbox %srun %s\n", t->id,
				      t->name, t->names ? t->names : "", lead,
				      t->exec);
			/* The application's own icon is exported under the
			 * launcher's name; any other is a theme name. */
			if (t->icon[0] && !strcmp(t->icon, a->icon))
				kb_buf_printf(&b, "Icon=%s\n", icon);
			else if (t->icon[0] && !strchr(t->icon, '/'))
				kb_buf_printf(&b, "Icon=%s\n", t->icon);
		}

		char leaf[160];
		snprintf(leaf, sizeof(leaf), "%s.desktop", leafid);
		char *p = kb_path_join(dir, leaf);
		kb_write_all(p, b.p, b.n);
		free(p);
		kb_buf_free(&b);
	}
	if (manifest.n) {
		char list[2048];

		snprintf(list, sizeof(list), "%s/kdos", data);
		kb_mkdir_p(list);
		snprintf(list, sizeof(list), "%s/kdos/launcher-icons", data);
		kb_write_all(list, manifest.p, manifest.n);
	}
	kb_buf_free(&manifest);
}

/* mime -> the desktop ids that handle it, sorted by type. */
typedef struct {
	char mime[192];
	char ids[1024];
} MimeRow;

static int cmp_mime(const void *a, const void *b)
{
	return strcmp(((const MimeRow *)a)->mime, ((const MimeRow *)b)->mime);
}

static int mime_rows_add(MimeRow *rows, int nrows, int max, const char *list,
			 const char *leaf)
{
	char *copy = kb_strdup(list), *save = NULL;

	for (char *m = strtok_r(copy, ";", &save); m;
	     m = strtok_r(NULL, ";", &save)) {
		size_t n, used;
		int at = -1;

		while (*m == ' ' || *m == '\t')
			m++;
		n = strlen(m);
		while (n && (m[n - 1] == ' ' || m[n - 1] == '\t'))
			m[--n] = 0;
		/* The type is the cache's key: one holding `=` or opening a
		 * group would be read as another line. */
		if (!n || n >= sizeof(rows[0].mime) || *m == '[' || *m == '#' ||
		    strchr(m, '='))
			continue;
		for (int r = 0; r < nrows && at < 0; r++)
			if (!strcmp(rows[r].mime, m))
				at = r;
		if (at < 0) {
			if (nrows >= max)
				continue;
			at = nrows++;
			kb_strlcpy(rows[at].mime, m, sizeof(rows[0].mime));
			rows[at].ids[0] = 0;
		}
		used = strlen(rows[at].ids);
		/* A name that would be cut names no file. */
		if (used + strlen(leaf) + 2 > sizeof(rows[0].ids))
			continue;
		snprintf(rows[at].ids + used, sizeof(rows[0].ids) - used,
			 "%s%s", used ? ";" : "", leaf);
	}
	free(copy);
	return nrows;
}

/*
 * THE CACHE IS THE DIRECTORY'S INDEX, written whole from the entries that are
 * in it, so the launchers `kdos-box export` wrote are in it beside the
 * generated ones whichever of the two wrote it last. An exported entry comes
 * after every other in its type's row: whatever takes this row's first handler
 * takes an exported program only when no other entry of the directory claims
 * the type.
 */
static int write_mimeinfo(const char *dir)
{
	enum { ROWS = 4096 };
	MimeRow *rows = kb_calloc(ROWS, sizeof(*rows));
	char **names = kb_listdir(dir, NULL), *p;
	KbBuf b = {0};
	int nrows = 0;

	for (int exported = 0; exported < 2; exported++)
		for (char **f = names; f && *f; f++) {
			KxdgEntry e;

			if (!ends_with(*f, ".desktop"))
				continue;
			p = kb_path_join(dir, *f);
			if (kxdg_load(&e, p, "Desktop Entry") == 0) {
				if (kxdg_bool(&e, "X-KDOS-Export", 0) == exported &&
				    !kxdg_bool(&e, "Hidden", 0))
					nrows = mime_rows_add(rows, nrows, ROWS,
						kxdg_get(&e, "MimeType", ""), *f);
				kxdg_free(&e);
			}
			free(p);
		}
	kb_strv_free(names);

	qsort(rows, (size_t)nrows, sizeof(rows[0]), cmp_mime);

	kb_buf_str(&b, "[MIME Cache]\n");
	for (int r = 0; r < nrows; r++)
		kb_buf_printf(&b, "%s=%s;\n", rows[r].mime, rows[r].ids);

	p = kb_path_join(dir, "mimeinfo.cache");
	kb_write_all(p, b.p, b.n);
	free(p);
	kb_buf_free(&b);
	free(rows);
	return nrows;
}

/*
 * A NAME THE HOST ALREADY ANSWERS TO. Every Gear application is native here
 * and a pack may carry the same one, so a shim named after it would sit ahead
 * of /usr/bin on PATH and send the native program's name into a box. The host
 * program keeps its name; the boxed copy is still its launcher, and still
 * `<name>@<box>` through `kdos-box export`.
 */
static int host_has(const char *fsroot, const char *name)
{
	char p[1024];

	snprintf(p, sizeof(p), "%s/usr/bin/%s", fsroot && strcmp(fsroot, "/")
		 ? fsroot : "", name);
	return kb_path_exists(p);
}

static int write_shims(const char *share, const char *bindir,
		       const char *fsroot)
{
	kb_mkdir_p(share);

	KbBuf t = {0};
	/* The third field is the pack and the fourth the launcher id, and both
	 * are OPTIONAL: a row with no pack is two fields and a command with no
	 * launcher of its own three, and every reader splits at the tabs it
	 * needs rather than counting them. */
	kb_buf_str(&t, "# name\tcommand[\tpack[\tlauncher]] — GENERATED by "
		       "kdos-appbox genlaunchers\n");
	for (int i = 0; i < napps; i++) {
		if (apps[i].pack[0] && apps[i].lid[0])
			kb_buf_printf(&t, "%s\t%s\t%s\t%s\n", apps[i].id,
				      apps[i].exec, apps[i].pack, apps[i].lid);
		else if (apps[i].pack[0])
			kb_buf_printf(&t, "%s\t%s\t%s\n", apps[i].id,
				      apps[i].exec, apps[i].pack);
		else
			kb_buf_printf(&t, "%s\t%s\n", apps[i].id, apps[i].exec);
	}
	char *table = kb_path_join(share, "alien-apps");
	/* A WRITE THAT FAILED MUST NOT REPORT A LAUNCHER SET. Every output
	 * here is under /usr, so a run as anyone but root writes nothing at
	 * all — and printing "11 launchers, 188 mime types, 0 shims" and
	 * exiting 0 reads as the pack lane having taken over when the shipped
	 * table is still whoever wrote it last. */
	if (kb_write_all(table, t.p, t.n) != 0)
		kb_die("cannot write %s: %s", table, strerror(errno));
	free(table);
	kb_buf_free(&t);

	kb_mkdir_p(bindir);

	/*
	 * Every shim goes and is written again, whatever it points at: a shim
	 * naming a dispatcher under any other name is a dead command, and the
	 * name is not guaranteed for ever. A RELATIVE link target is the
	 * marker for one this program wrote.
	 *
	 * RESERVED IS CONSULTED HERE AS WELL AS AT CREATE TIME, and that is
	 * what keeps `kdos-box` alive: it is the box manager's name on this
	 * same binary, installed by the recipe as a relative symlink, so a
	 * sweep going by the marker alone deletes the front door to every box
	 * on the machine — leaving `kdos-box: command not found` on a system
	 * where nothing is missing but a link.
	 */
	char **old = kb_listdir(bindir, NULL);
	for (char **f = old; f && *f; f++) {
		char *p = kb_path_join(bindir, *f);
		char target[256];
		/* A name with '@' is a `kdos-box export` shim, <cmd>@<box>: it
		 * names the same dispatcher, but a catalogue id never holds '@'
		 * and nothing here writes it again, so sweeping it would lose
		 * every exported command at the next store install. The export
		 * and the box's removal own it. */
		ssize_t n = (!in_list(RESERVED, *f) && !strchr(*f, '@') &&
			     kb_is_link(p))
			  ? readlink(p, target, sizeof(target) - 1) : -1;
		if (n > 0) {
			target[n] = 0;
			/* ours: a relative `kdos-appbox` (the root tree) or the
			 * absolute dispatcher path (the user tree) */
			if (target[0] != '/' ||
			    !strcmp(target, "/usr/local/bin/kdos-appbox"))
				unlink(p);
		}
		free(p);
	}
	kb_strv_free(old);

	int n = 0;
	for (int i = 0; i < napps; i++) {
		if (in_list(RESERVED, apps[i].id)) {
			kb_warn("shim %s: reserved name, skipped", apps[i].id);
			continue;
		}
		if (host_has(fsroot, apps[i].id)) {
			kb_warn("shim %s: the host has /usr/bin/%s, skipped",
				apps[i].id, apps[i].id);
			continue;
		}
		char *p = kb_path_join(bindir, apps[i].id);
		/* ABSOLUTE in the user's tree: `~/.local/bin/gimp -> kdos-appbox`
		 * resolves nothing, since the dispatcher is not beside it. The
		 * root tree's shims stay relative — that is the marker for one
		 * this program wrote, and there the dispatcher IS beside them. */
		const char *tgt = bindir[0] == '/' && strstr(bindir, "/.local/")
				? "/usr/local/bin/kdos-appbox" : "kdos-appbox";
		if (symlink(tgt, p) == 0)
			n++;
		else if (errno != EEXIST)
			kb_warn("shim %s: %s", apps[i].id, strerror(errno));
		free(p);
	}
	return n;
}

/*
 * THE PACK LANE'S SOURCE IS THE PACKS THEMSELVES. A pack carries its own
 * /usr/share/applications — it is the application's own filesystem — so the
 * parse above is reused whole rather than reimplemented against the metadata
 * blob. What the metadata is for is a pack that is NOT installed: the store
 * lists it from `name`, `category`, `mime` and `command` without anything
 * being mounted.
 *
 * Each pack is mounted through kdos-packd, which is also the only thing that
 * can mount one, and the mount stays: the box that runs the application is
 * about to need it.
 */
static int genlaunchers_packs(void)
{
	char *list = pack_list();
	char *line, *save;
	int packs = 0;

	if (!list) {
		kb_warn("kdos-packd is not answering — no packs to read");
		return -1;
	}
	for (line = strtok_r(list, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save)) {
		char id[96], kind[32], req[256], mnt[1024], dir[1152];
		char *f[6] = {0};
		int nf = 0;
		char *tok, *s2 = NULL;

		for (tok = strtok_r(line, "\t", &s2); tok && nf < 6;
		     tok = strtok_r(NULL, "\t", &s2))
			f[nf++] = tok;
		if (nf < 3)
			continue;
		kb_strlcpy(id, f[0], sizeof(id));
		kb_strlcpy(kind, f[2], sizeof(kind));
		/* Only an app pack carries launchers. A runtime's
		 * /usr/share/applications is whatever Debian's libraries
		 * dropped there and is not this desktop's business. */
		if (strcmp(kind, "app"))
			continue;
		/* AND ONLY AN INSTALLED ONE. The list carries every pack on the
		 * medium as `available`, and mounting each to read its entries
		 * makes it installed — so a regeneration that read them all
		 * would mount every available pack, and `kdos app remove` could
		 * never take a launcher away because the regeneration that
		 * follows would put the pack straight back. The fourth field is
		 * the state. */
		if (nf < 4 || (strcmp(f[3], "installed") && strcmp(f[3], "mounted")))
			continue;

		snprintf(req, sizeof(req), "mount %s", id);
		if (packd_ask(req, mnt, sizeof(mnt)) != 0) {
			kb_warn("%s: %s", id, mnt[0] ? mnt : "cannot mount");
			continue;
		}
		snprintf(dir, sizeof(dir), "%s/usr/share/applications", mnt);
		if (!kb_is_dir(dir))
			continue;
		kb_strlcpy(cur_pack, id, sizeof(cur_pack));
		parse_dir(dir);
		add_commands(dir);
		cur_pack[0] = 0;
		mimepkg_collect(mnt, id);
		packs++;
	}
	free(list);
	return packs;
}

/*
 * A STORE BOX'S COMMANDS ARE THE CATALOGUE'S `cmd` ROWS. Only its desktop
 * entries are copied out of the image, so there is no usr/bin to probe, and a
 * command-only application — a solver, a converter — would otherwise reach
 * the host as nothing at all. The catalogue is loaded only on the store path,
 * so the build's extracted packs never take this.
 */
static int add_catalogue_commands(const char *id)
{
	char cmds[16][64];
	int n;

	if (!cat_count() || !cat_find(id))
		return 0;
	n = cat_cmds(id, cmds, 16);
	for (int i = 0; i < n; i++) {
		Launcher *a = app_new();

		a->cmdonly = 1;
		kb_strlcpy(a->pack, id, sizeof(a->pack));
		kb_strlcpy(a->id, cmds[i], sizeof(a->id));
		kb_strlcpy(a->base, cmds[i], sizeof(a->base));
		kb_strlcpy(a->name, cmds[i], sizeof(a->name));
		kb_strlcpy(a->exec, cmds[i], sizeof(a->exec));
	}
	return n;
}

/*
 * A STORE BOX'S WRITTEN ENTRIES ARE ITS ROW'S OWN PACKAGES. With no usr/bin
 * copied out of the image, an ENTRIES row is taken when the catalogue row
 * names its package — `app.surf` installs `surf`, so the box has /usr/bin/surf
 * — and only the row's own list counts, never its parents': a runtime's
 * packages are what every application on it shares, not what it offers. An
 * entry the probe already wrote for this pack is not written twice.
 */
static int entry_named(const CatPack *p, int i)
{
	size_t pl = strlen(ENTRIES[i].pkg);

	for (const char *w = p->packages; *w; ) {
		size_t wl = strcspn(w, " \t");

		if (wl == pl && !strncmp(w, ENTRIES[i].pkg, pl))
			return 1;
		w += wl;
		w += strspn(w, " \t");
	}
	return 0;
}

int launcher_entry_rows(const char *id)
{
	const CatPack *p = cat_count() ? cat_find(id) : NULL;
	int n = 0;

	if (!p || !p->packages)
		return 0;
	for (int i = 0; ENTRIES[i].bin; i++)
		n += entry_named(p, i);
	return n;
}

static int add_catalogue_entries(const char *id, const char *root)
{
	const CatPack *p = cat_count() ? cat_find(id) : NULL;
	int n = 0;

	if (!p || !p->packages)
		return 0;
	for (int i = 0; ENTRIES[i].bin; i++) {
		int named = entry_named(p, i), have = 0;

		for (int k = 0; k < napps && named && !have; k++)
			have = !strcmp(apps[k].pack, id) &&
			       !strcmp(apps[k].id, ENTRIES[i].bin);
		if (named && !have) {
			add_entry(i, id, root);
			n++;
		}
	}
	return n;
}

/*
 * TWO TREES, AND WHICH ONE IS WHOSE DECISION.
 *
 * The ROOT tree — /etc/skel, /usr/share/kdos/alien-apps, /usr/local/bin — is
 * what the BUILD writes for the recommended set. It is a system decision and
 * it is root's.
 *
 * The USER tree — $XDG_DATA_HOME/applications and
 * $XDG_DATA_HOME/kdos/alien-apps (~/.local/share when the variable is unset),
 * and ~/.local/bin — is what `kdos app install` writes, AS THE USER, the
 * moment a pack is installed. Every reader already looks there first: the
 * Start menu reads the user's applications directory, the dispatcher reads the
 * user's
 * alien-apps table before the system one, and ~/.local/bin is on the PATH the
 * skel profile sets. So an installed application is in the menu before the
 * install command returns, with no root anywhere.
 *
 * Nothing regenerates the root tree at boot, at login or after an install, so
 * an install that wrote only there would end in an application missing from
 * the menu until somebody ran genlaunchers by hand as root.
 */
/*
 * THE BUILD'S SOURCE IS EXTRACTED PACKS, ONE DIRECTORY EACH. The ISO has to
 * ship launchers for the recommended set — a Start menu with nothing in it is
 * a distribution with no applications — and at image time there is no
 * kdos-packd and no mount: the build is a chroot in an unprivileged container.
 * `kdos-pack image` + `fsck.erofs --extract` put each pack's desktop entries
 * under <root>/<pack-id>/, and the directory NAME is what the table's third
 * field carries, so a launcher written here dispatches to the same box a
 * runtime regeneration would. A pack whose entries are absent contributes
 * nothing rather than failing the set.
 */
static int genlaunchers_dirs(const char *root)
{
	char **subs = kb_listdir(root, NULL);
	int packs = 0;

	for (char **s = subs; s && *s; s++) {
		/* <root>/<pack>/usr/share/applications — the pack's own layout,
		 * so the parser sees exactly what a mount would show it. */
		char *sub = kb_path_join(root, *s);
		char *dir = kb_path_join(sub, "usr/share/applications");
		int cmds = add_catalogue_commands(*s);

		if (kb_is_dir(dir)) {
			kb_strlcpy(cur_pack, *s, sizeof(cur_pack));
			parse_dir(dir);
			add_commands(dir);
			cur_pack[0] = 0;
		}
		cmds += add_catalogue_entries(*s, sub);
		mimepkg_collect(sub, *s);
		if (cmds || kb_is_dir(dir))
			packs++;
		free(dir);
		free(sub);
	}
	kb_strv_free(subs);
	return packs;
}

/*
 * THE LAUNCHERS A BOX HAS, read back: every entry in the user's applications
 * directory, then the skeleton's, that names the box in `X-KDOS-Box` — the
 * generated ones and `kdos-box export`'s alike. The in-box command is what
 * follows the verb in the Exec line, field codes dropped; a launcher id that
 * is already listed is not listed twice.
 */
static int read_box_entry(const char *path, const char *box, BoxLauncher *o)
{
	KxdgEntry e;
	char store[2048];
	const char *w[KB_MAX_ARGV];
	const char *b, *ex;
	int nw, at = -1, ok = 0;
	KbBuf cmd = {0};

	if (kxdg_load(&e, path, "Desktop Entry") != 0)
		return 0;
	b = kxdg_get(&e, "X-KDOS-Box", "");
	ex = kxdg_get(&e, "Exec", "");
	if (!b || strcmp(b, box) || !ex) {
		kxdg_free(&e);
		return 0;
	}
	memset(o, 0, sizeof(*o));
	{
		const char *leaf = kb_basename(path);
		size_t l = strlen(leaf);

		snprintf(o->id, sizeof(o->id), "%.*s", (int)(l > 8 ? l - 8 : l),
			 leaf);
	}
	kb_strlcpy(o->upstream, kxdg_get(&e, "X-KDOS-Upstream", ""),
		   sizeof(o->upstream));
	kb_strlcpy(o->mime, kxdg_get(&e, "MimeType", ""), sizeof(o->mime));
	nw = kxdg_exec_split(ex, NULL, -1, store, sizeof(store), w, KB_MAX_ARGV);
	/* `kdos-appbox [-b B] [-l L] run CMD…` or `kdos-box run [-l L] B CMD…` */
	for (int i = 0; i < nw && at < 0; i++) {
		if (strcmp(w[i], "run"))
			continue;
		at = i + 1;
		if (!strcmp(kb_basename(w[0]), "kdos-box")) {
			if (at + 1 < nw && !strcmp(w[at], "-l"))
				at += 2;
			at++;		/* the box */
		}
	}
	for (int i = at; at >= 0 && i < nw; i++) {
		char q[1024];

		if (w[i][0] == '%' && w[i][1] && !w[i][2])
			continue;
		if (kxdg_exec_quote(w[i], q, sizeof(q)) == 0)
			kb_buf_printf(&cmd, "%s%s", cmd.p ? " " : "", q);
	}
	if (cmd.p) {
		kb_strlcpy(o->exec, cmd.p, sizeof(o->exec));
		ok = 1;
	}
	kb_buf_free(&cmd);
	kxdg_free(&e);
	return ok;
}

/* The user's applications directory, and after it the skeleton's. */
#define SKEL_APPS "/etc/skel/.local/share/applications"

static void user_apps_dir(char *out, size_t n)
{
	const char *xdg = getenv("XDG_DATA_HOME");

	if (xdg && *xdg)
		snprintf(out, n, "%s/applications", xdg);
	else
		snprintf(out, n, "%s/.local/share/applications", kb_home_dir());
}

int launcher_face(const char *lid, char *name, size_t nn, char *icon, size_t in)
{
	char dir[1024], path[1400];

	if (strchr(lid, '/'))
		return -1;
	user_apps_dir(dir, sizeof(dir));
	for (int d = 0; d < 2; d++) {
		KxdgEntry e;
		int ok;

		snprintf(path, sizeof(path), "%s/%s.desktop",
			 d ? SKEL_APPS : dir, lid);
		if (kxdg_load(&e, path, "Desktop Entry") != 0)
			continue;
		kb_strlcpy(name, kxdg_get(&e, "Name", ""), nn);
		kb_strlcpy(icon, kxdg_get(&e, "Icon", ""), in);
		ok = name[0] != 0;
		kxdg_free(&e);
		if (ok)
			return 0;
	}
	return -1;
}

int box_launchers(const char *box, BoxLauncher *out, int max)
{
	char user[1024];
	const char *dirs[2];
	int n = 0;

	user_apps_dir(user, sizeof(user));
	dirs[0] = user;
	dirs[1] = SKEL_APPS;
	for (int d = 0; d < 2 && n < max; d++) {
		char **names = kb_listdir(dirs[d], NULL);

		for (char **f = names; f && *f && n < max; f++) {
			char *p;
			int dup = 0;

			if (!ends_with(*f, ".desktop"))
				continue;
			p = kb_path_join(dirs[d], *f);
			if (read_box_entry(p, box, &out[n])) {
				for (int k = 0; k < n && !dup; k++)
					dup = !strcmp(out[k].id, out[n].id);
				if (!dup)
					n++;
			}
			free(p);
		}
		kb_strv_free(names);
	}
	return n;
}

/*
 * A `kdos-box export` LAUNCHER WHOSE BOX IS GONE. Its box is neither a
 * container nor a profile any more — removed with `kdos-box remove` and its
 * profile deleted — so the entry and its `<command>@<box>` shim are a Start
 * menu row and a command that open nothing. They are the user's, written by
 * export and marked `X-KDOS-Export=true`, and they go here with the icons
 * export copied for them, where the rest of the menu is reconciled.
 */
static int sweep_stale_exports(const char *dir, const char *data)
{
	char **names = kb_listdir(dir, NULL);
	int n = 0;

	for (char **f = names; f && *f; f++) {
		KxdgEntry e;
		char *p, box[64] = "";
		int stale = 0;

		if (!ends_with(*f, ".desktop"))
			continue;
		p = kb_path_join(dir, *f);
		if (kxdg_load(&e, p, "Desktop Entry") == 0) {
			if (kxdg_bool(&e, "X-KDOS-Export", 0))
				kb_strlcpy(box, kxdg_get(&e, "X-KDOS-Box", ""),
					   sizeof(box));
			kxdg_free(&e);
		}
		if (box[0] && box_name_ok(box)) {
			char *pp = profile_path(box);

			stale = !kb_path_exists(pp) && !box_exists(box);
			free(pp);
		}
		if (stale && unlink(p) == 0) {
			char shim[1024], target[256], lid[256];
			char **bins;
			char *bin = kb_path_join(kb_home_dir(), ".local/bin");
			size_t bl = strlen(box);

			/* The entry's file name less `.desktop` is the
			 * launcher id its icons are named with. */
			kb_strlcpy(lid, *f, sizeof(lid));
			if (strlen(lid) > 8)
				lid[strlen(lid) - 8] = '\0';
			launcher_icons_remove(lid, data);

			bins = kb_listdir(bin, NULL);
			for (char **s = bins; s && *s; s++) {
				size_t l = strlen(*s);
				ssize_t r;

				if (l <= bl + 1 || (*s)[l - bl - 1] != '@' ||
				    strcmp(*s + l - bl, box))
					continue;
				snprintf(shim, sizeof(shim), "%s/%s", bin, *s);
				r = readlink(shim, target, sizeof(target) - 1);
				if (r > 0) {
					target[r] = '\0';
					if (!strcmp(target, "/usr/local/bin/kdos-appbox"))
						unlink(shim);
				}
			}
			kb_strv_free(bins);
			free(bin);
			n++;
		}
		free(p);
	}
	kb_strv_free(names);
	return n;
}

/*
 * DOLPHIN'S "OPEN IN A THROWAWAY BOX", offered only on the types a boxed
 * application opens: a KIO service menu whose MimeType is the union of every
 * boxed launcher's, written beside the launchers it follows and removed when
 * there are none. A service menu in a user's own data directory runs only
 * with its execute bit set — KIO's rule for menus anybody could have written
 * — so it is written 0755.
 */
static void write_throwaway_menu(const char *data)
{
	char dir[2048], path[2100];
	KbBuf mimes = {0}, b = {0};
	int n = 0;

	snprintf(dir, sizeof(dir), "%s/kio/servicemenus", data);
	snprintf(path, sizeof(path), "%s/kdos-disposable.desktop", dir);
	for (int i = 0; i < napps; i++) {
		char *copy, *save = NULL;

		if (apps[i].cmdonly || !apps[i].pack[0] || !apps[i].mime[0])
			continue;
		copy = kb_strdup(apps[i].mime);
		for (char *m = strtok_r(copy, ";", &save); m;
		     m = strtok_r(NULL, ";", &save)) {
			char probe[256];

			while (*m == ' ')
				m++;
			/* No scheme handlers: a throwaway box opens a file. */
			if (!*m || !strncmp(m, "x-scheme-handler/", 17))
				continue;
			snprintf(probe, sizeof(probe), ";%s;", m);
			if (mimes.p && strstr(mimes.p, probe))
				continue;
			kb_buf_printf(&mimes, "%s%s;", mimes.p ? "" : ";", m);
			n++;
		}
		free(copy);
	}
	if (!n) {
		unlink(path);
		kb_buf_free(&mimes);
		return;
	}
	kb_mkdir_p(dir);
	kb_buf_printf(&b,
		      "[Desktop Entry]\n"
		      "Type=Service\n"
		      "MimeType=%s\n"
		      "Actions=throwaway;\n"
		      "X-KDE-Priority=TopLevel\n"
		      "X-KDOS-Alien=true\n"
		      "\n"
		      "[Desktop Action throwaway]\n"
		      "Name=Open in a Throwaway Box\n"
		      "Icon=security-high\n"
		      "Exec=kdos-appbox throwaway %%f\n",
		      mimes.p + 1);
	if (kb_write_all(path, b.p, b.n) == 0)
		chmod(path, 0755);
	kb_buf_free(&b);
	kb_buf_free(&mimes);
}

/* KService's cache, rebuilt so the Start menu, KRunner and the Task Manager
 * see the launchers now rather than whenever kded next notices. Best effort:
 * a session without KDE's tools reads the directories itself. */
static void rebuild_sycoca(void)
{
	KbArgv a = {0};
	int v = kb_proc_verbose;

	if (!kb_have_prog("kbuildsycoca6"))
		return;
	kb_argv_add(&a, "kbuildsycoca6");
	kb_argv_end(&a);
	kb_proc_verbose = 0;
	kb_run(&a);
	kb_proc_verbose = v;
}

void launchers_reindex(const char *dir)
{
	write_mimeinfo(dir);
	rebuild_sycoca();
}

/* The skeleton's window rules: one per pack box the image ships, in the
 * neutral box scheme, because no box has a profile yet when the image is
 * made. A user's genlaunchers writes their own over them, accents and all. */
static void skel_rules(const char *fsroot)
{
	char path[1024];
	const char *boxes[256];
	int n = 0;

	for (int i = 0; i < napps && n < 256; i++) {
		int seen = 0;

		if (!apps[i].pack[0] || apps[i].cmdonly)
			continue;
		for (int k = 0; k < n && !seen; k++)
			seen = !strcmp(boxes[k], apps[i].pack);
		if (!seen)
			boxes[n++] = apps[i].pack;
	}
	snprintf(path, sizeof(path), "%s/etc/skel/.config/kwinrulesrc",
		 strcmp(fsroot, "/") ? fsroot : "");
	if (rules_write(path, boxes, NULL, n) < 0)
		kb_warn("cannot write %s", path);
}

int cmd_genlaunchers(const char *srcdir, const char *fsroot, int user, int packsdir,
		     int verbose)
{
	apps_clear();
	mimepkg_reset();
	if (srcdir && packsdir) {
		int n = genlaunchers_dirs(srcdir);
		if (verbose)
			fprintf(stderr, "%d extracted pack(s) read\n", n);
		/* The user tree is written whole, so a store regeneration that
		 * read only the store boxes would delete every installed
		 * pack's launchers; it reads both sources. */
		if (user) {
			n = genlaunchers_packs();
			if (n < 0) {
				kb_warn("the launchers are left as they were");
				return 1;
			}
			if (verbose)
				fprintf(stderr, "%d app pack(s) read\n", n);
		}
	} else if (srcdir) {
		parse_dir(srcdir);
		add_commands(srcdir);
	} else {
		/* A DAEMON THAT DOES NOT ANSWER IS NOT AN EMPTY STORE. The set
		 * is written whole, so reading nothing would sweep every pack's
		 * launcher out of the menu until the next install; it is left
		 * as it is instead. */
		int n = genlaunchers_packs();
		if (n < 0) {
			kb_warn("the launchers are left as they were");
			return 1;
		}
		if (verbose)
			fprintf(stderr, "%d app pack(s) read\n", n);
	}
	assign_ids();

	char *apps_dir, *share, *bindir, *data;
	if (user) {
		/* $XDG_DATA_HOME when it is set, as the Start menu, `kdos app`
		 * and the launch path read it: a table written under one
		 * directory and read under another is an install whose
		 * applications never launch. ~/.local/bin has no XDG variable
		 * and is the PATH the skel profile sets. */
		const char *home = kb_home_dir();
		const char *xdg = getenv("XDG_DATA_HOME");

		data = xdg && *xdg ? kb_strdup(xdg)
				   : kb_path_join(home, ".local/share");
		apps_dir = kb_path_join(data, "applications");
		share = kb_path_join(data, "kdos");
		bindir = kb_path_join(home, ".local/bin");
	} else {
		data = kb_path_join(fsroot, "etc/skel/.local/share");
		apps_dir = kb_path_join(fsroot, "etc/skel/.local/share/applications");
		share = kb_path_join(fsroot, "usr/share/kdos");
		bindir = kb_path_join(fsroot, "usr/local/bin");
	}
	write_launchers(apps_dir, data);
	write_throwaway_menu(data);
	/* Before the cache, which indexes what is left. */
	int stale = user ? sweep_stale_exports(apps_dir, data) : 0;
	int mimes = write_mimeinfo(apps_dir);
	/* Before KService's cache is rebuilt, which drops a launcher's claim on
	 * a type the host has not heard of. */
	if (user)
		mimepkg_commit(data);
	free(apps_dir);
	free(data);

	int shims = write_shims(share, bindir, user ? "/" : fsroot);
	free(share);
	free(bindir);
	int cmds = 0;
	for (int i = 0; i < napps; i++)
		cmds += apps[i].cmdonly;
	if (verbose)
		fprintf(stderr, "%d launchers, %d command-only, %d mime types, "
			"%d shims%s\n", napps - cmds, cmds, mimes, shims,
			stale ? ", stale exports removed" : "");
	if (user) {
		box_rules_refresh();
		rebuild_sycoca();
	} else {
		skel_rules(fsroot);
	}
	return 0;
}
